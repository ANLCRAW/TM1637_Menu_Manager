#include "tm1637menuManager.h"
#include <string.h>
#include <stdio.h>

MenuManager::MenuManager(TM1637* display, MenuObject* rootMenu)
    : _display(display),
      _rootMenu(rootMenu),
      _currentMenu(rootMenu),
      _menuStackPointer(0),
      _currentIndex(0),
      _navigationWrap(true),
      _buttons(nullptr),
      _buttonInputEnabled(false),
      _buttonFirstRepeatMs(450),
      _buttonRepeatMs(120),
      _buttonDebounceMs(0),
      _buttonRejectMultiKey(false),
      _buttonRawMask(0),
      _buttonCandidateMask(0),
      _buttonStableMask(0),
      _buttonCandidateSinceMs(0),
      _onEnter(nullptr),
      _onLeave(nullptr),
      _onValueChange(nullptr),
      _lastActivityMs(0),
      _displayTimeoutMs(0),
      _wakeToRoot(false),
      _displaySleeping(false),
      _idleJumpMs(0),
      _idleAction(MENU_IDLE_NONE),
      _idleTarget(nullptr),
      _idleJumpDone(false),
      _blinkDot(0),
      _blinkIntervalMs(500),
      _lastBlinkMs(0),
      _blinkEnabled(false),
      _blinkState(false),
      _blinkActiveWhen(nullptr),
      _blinkWhenSleep(false),
      _scrollEnabled(false),
      _scrollIntervalMs(350),
      _lastScrollMs(0),
      _scrollText(nullptr),
      _scrollOffset(0),
      _scrollDot(0),
      _valueBlinkEnabled(false),
      _valueBlinkIntervalMs(350),
      _lastValueBlinkMs(0),
      _valueBlinkState(true),
      _temporaryMessageActive(false),
      _temporaryDot(0),
      _temporaryMessageUntilMs(0),
      _temporaryReturnToMenu(true),
      _useStorage(false),
      _storageReady(false),
      _eepromStartOffset(TM1637_MENU_EEPROM_OFFSET),
      _eepromSize(TM1637_MENU_EEPROM_SIZE),
      _showSaveMessage(false),
      _saveMessageDurationMs(700),
      _saveMessageDot(MENU_DOT_NONE) {
    for (uint8_t i = 0; i < TM1637_MENU_MAX_DEPTH; ++i) {
        _menuStack[i] = nullptr;
        _indexStack[i] = 0;
    }
    _indexStack[TM1637_MENU_MAX_DEPTH] = 0;
    for (uint8_t i = 0; i < 5; ++i) {
        _buttonMasks[i] = 0;
        _buttonHeld[i] = false;
        _buttonPressedAt[i] = 0;
        _buttonLastRepeatAt[i] = 0;
    }
    _temporaryMessage[0] = '\0';
    strncpy(_storageNamespace, "tm1637menu", sizeof(_storageNamespace) - 1);
    _storageNamespace[sizeof(_storageNamespace) - 1] = '\0';
    strncpy(_saveMessage, "SAVE", sizeof(_saveMessage) - 1);
    _saveMessage[sizeof(_saveMessage) - 1] = '\0';

#if TM1637_MENU_ENABLE_DISPLAY_CACHE
    _lastText[0] = '\0';
    _lastDot = 0xFF;
    _displayDirty = true;
#endif
}

MenuObject* MenuManager::getRootMenu() const {
    return _rootMenu;
}

MenuObject* MenuManager::getCurrentContainer() const {
    return _currentMenu;
}

MenuObject* MenuManager::getCurrentMenu() const {
    if (!_currentMenu) {
        return nullptr;
    }

    if (_currentMenu->hasSubMenus()) {
        MenuObject* selected = _currentMenu->getSubMenu(_currentIndex);
        return selected ? selected : _currentMenu;
    }

    return _currentMenu;
}

uint8_t MenuManager::getCurrentIndex() const {
    return _currentIndex;
}

uint8_t MenuManager::getDepth() const {
    return _menuStackPointer;
}

bool MenuManager::getCurrentMenuIsMain() const {
    return _menuStackPointer == 0;
}

bool MenuManager::getTargetMenuIsMain(MenuObject* targetMenu) const {
    if (!_rootMenu || !targetMenu) {
        return false;
    }

    for (uint8_t i = 0; i < _rootMenu->getSubMenuCount(); ++i) {
        if (_rootMenu->getSubMenu(i) == targetMenu) {
            return true;
        }
    }
    return false;
}

bool MenuManager::getCurrentMenuIsSub() const {
    return _menuStackPointer > 0;
}

bool MenuManager::getCurrentMenuIsSubSub() const {
    return _menuStackPointer > 1;
}

bool MenuManager::enterMenu() {
    if (wakeDisplayIfNeeded()) {
        return false;
    }
    markActivity();

    if (!_currentMenu || !_currentMenu->hasSubMenus()) {
        return false;
    }

    MenuObject* selected = _currentMenu->getSubMenu(_currentIndex);
    if (!selected) {
        return false;
    }

    // Leaf value items are editable without pushing another stack level.
    if (!selected->hasSubMenus()) {
        fireEnter(selected);
        showCurrentMenu();
        return selected->isValueItem();
    }

    if (_menuStackPointer >= TM1637_MENU_MAX_DEPTH) {
        TM1637_MENU_D_PRINTLN("TM1637 Menu: max depth reached");
        return false;
    }

    _indexStack[_menuStackPointer] = _currentIndex;
    _menuStack[_menuStackPointer] = _currentMenu;
    ++_menuStackPointer;

    _currentMenu = selected;
    _currentIndex = _indexStack[_menuStackPointer];

    uint8_t count = _currentMenu->getSubMenuCount();
    if (count == 0 || _currentIndex >= count) {
        _currentIndex = 0;
        _indexStack[_menuStackPointer] = 0;
    }

    printDebug();
    fireEnter(_currentMenu);
    showCurrentMenu();
    return true;
}

bool MenuManager::exitMenu() {
    if (wakeDisplayIfNeeded()) {
        return false;
    }
    markActivity();

    if (!_currentMenu) {
        return false;
    }

    // If the currently selected leaf is a dirty value item, automatic storage
    // saves it silently when leaving that value item. If the backend already
    // contains the same value, v2.1.1 marks it clean without another flash write.
    MenuObject* selectedBeforeExit = getCurrentMenu();
    if (_useStorage && selectedBeforeExit && selectedBeforeExit->isValueItem() && selectedBeforeExit->isValueDirty()) {
        saveValueWithStorage(selectedBeforeExit, true, true);
    }

    _indexStack[_menuStackPointer] = _currentIndex;

    if (_menuStackPointer > 0) {
        fireLeave(_currentMenu);
        --_menuStackPointer;
        _currentMenu = _menuStack[_menuStackPointer];
        _currentIndex = _indexStack[_menuStackPointer];
        printDebug();
        showCurrentMenu();
        return true;
    }

    if (_currentIndex != 0) {
        _currentIndex = 0;
        _indexStack[0] = 0;
        printDebug();
        showCurrentMenu();
        return true;
    }

    showCurrentMenu();
    return false;
}

bool MenuManager::nextItem() {
    if (wakeDisplayIfNeeded()) {
        return false;
    }
    markActivity();

    if (!_currentMenu) {
        return false;
    }

    uint8_t count = _currentMenu->getSubMenuCount();
    if (count == 0) {
        return false;
    }

    if (_currentIndex + 1 >= count) {
        if (!_navigationWrap) {
            showCurrentMenu();
            return false;
        }
        _currentIndex = 0;
    } else {
        ++_currentIndex;
    }

    _indexStack[_menuStackPointer] = _currentIndex;

    printDebug();
    showCurrentMenu();
    return true;
}

bool MenuManager::previousItem() {
    if (wakeDisplayIfNeeded()) {
        return false;
    }
    markActivity();

    if (!_currentMenu) {
        return false;
    }

    uint8_t count = _currentMenu->getSubMenuCount();
    if (count == 0) {
        return false;
    }

    if (_currentIndex == 0) {
        if (!_navigationWrap) {
            showCurrentMenu();
            return false;
        }
        _currentIndex = static_cast<uint8_t>(count - 1);
    } else {
        --_currentIndex;
    }

    _indexStack[_menuStackPointer] = _currentIndex;

    printDebug();
    showCurrentMenu();
    return true;
}

bool MenuManager::jumpToMenu(MenuObject* targetMenu) {
    if (wakeDisplayIfNeeded()) {
        return false;
    }
    markActivity();

    if (!_rootMenu || !targetMenu) {
        return false;
    }

    if (targetMenu == _rootMenu) {
        resetToRoot();
        return true;
    }

    MenuObject* parents[TM1637_MENU_MAX_DEPTH];
    uint8_t indexes[TM1637_MENU_MAX_DEPTH + 1];
    for (uint8_t i = 0; i < TM1637_MENU_MAX_DEPTH; ++i) {
        parents[i] = nullptr;
        indexes[i] = 0;
    }
    indexes[TM1637_MENU_MAX_DEPTH] = 0;

    uint8_t targetDepth = 0;
    uint8_t targetIndex = 0;
    MenuObject* targetParent = nullptr;

    if (!findMenuPath(_rootMenu, targetMenu, 0, parents, indexes, targetDepth, targetIndex, targetParent)) {
        TM1637_MENU_D_PRINTLN("TM1637 Menu: target not found");
        return false;
    }

    for (uint8_t i = 0; i < TM1637_MENU_MAX_DEPTH; ++i) {
        _menuStack[i] = nullptr;
        _indexStack[i] = 0;
    }
    _indexStack[TM1637_MENU_MAX_DEPTH] = 0;

    for (uint8_t i = 0; i < targetDepth; ++i) {
        _menuStack[i] = parents[i];
        _indexStack[i] = indexes[i];
    }

    _menuStackPointer = targetDepth;
    _currentMenu = targetParent ? targetParent : _rootMenu;
    _currentIndex = targetIndex;
    _indexStack[_menuStackPointer] = targetIndex;

    printDebug();
    showCurrentMenu();
    return true;
}

void MenuManager::resetToRoot() {
    _currentMenu = _rootMenu;
    _currentIndex = 0;
    _menuStackPointer = 0;

    for (uint8_t i = 0; i < TM1637_MENU_MAX_DEPTH; ++i) {
        _menuStack[i] = nullptr;
        _indexStack[i] = 0;
    }
    _indexStack[TM1637_MENU_MAX_DEPTH] = 0;

    showCurrentMenu();
}

bool MenuManager::incrementCurrentValue(uint8_t steps) {
    if (wakeDisplayIfNeeded()) {
        return false;
    }
    markActivity();

    MenuObject* item = getCurrentMenu();
    if (!item || !item->incrementValue(steps)) {
        showCurrentMenu();
        return false;
    }

    fireValueChange(item);
    showCurrentMenu();
    return true;
}

bool MenuManager::decrementCurrentValue(uint8_t steps) {
    if (wakeDisplayIfNeeded()) {
        return false;
    }
    markActivity();

    MenuObject* item = getCurrentMenu();
    if (!item || !item->decrementValue(steps)) {
        showCurrentMenu();
        return false;
    }

    fireValueChange(item);
    showCurrentMenu();
    return true;
}

bool MenuManager::setCurrentValue(int32_t value) {
    if (wakeDisplayIfNeeded()) {
        return false;
    }
    markActivity();

    MenuObject* item = getCurrentMenu();
    if (!item || !item->setValue(value)) {
        showCurrentMenu();
        return false;
    }

    fireValueChange(item);
    showCurrentMenu();
    return true;
}

bool MenuManager::showCurrentValue() {
    MenuObject* item = getCurrentMenu();
    if (!item || !item->isValueItem()) {
        return false;
    }
    showMenuObject(item, false);
    return true;
}

void MenuManager::clearCurrentValueWrapLock() {
    MenuObject* item = getCurrentMenu();
    if (item && item->isValueItem()) {
        item->clearValueWrapLock();
    }
}



bool MenuManager::saveCurrentValueToStorage(bool clearDirty) {
    MenuObject* item = getCurrentMenu();
    return saveValueWithStorage(item, clearDirty, true);
}

bool MenuManager::loadCurrentValueFromStorage() {
    MenuObject* item = getCurrentMenu();
    if (!item) {
        return false;
    }
    bool changed = loadValueWithStorage(item);
    if (changed) {
        fireValueChange(item);
    }
    showCurrentMenu();
    return changed;
}

uint8_t MenuManager::saveAllDirtyValues(bool clearDirty) {
    return saveDirtyValuesRecursive(_rootMenu, true, clearDirty);
}

uint8_t MenuManager::saveAllValuesToStorage(bool clearDirty) {
    return saveDirtyValuesRecursive(_rootMenu, false, clearDirty);
}

uint8_t MenuManager::loadAllValuesFromStorage() {
    uint8_t changed = loadValuesRecursive(_rootMenu);
    showCurrentMenu();
    return changed;
}

void MenuManager::configureUseStorage(bool enabled,
                                      const char* storageNamespace,
                                      bool loadNow,
                                      uint16_t eepromStartOffset,
                                      uint16_t eepromSize) {
    _useStorage = enabled;
    configureStorageArea(eepromStartOffset, eepromSize);

    if (storageNamespace && storageNamespace[0] != '\0') {
        strncpy(_storageNamespace, storageNamespace, sizeof(_storageNamespace) - 1);
        _storageNamespace[sizeof(_storageNamespace) - 1] = '\0';
    }

    // Re-open ESP32 Preferences if storage is configured again with another
    // namespace. EEPROM uses the bounded storage area configured above.
    _storageReady = false;

    if (!_useStorage) {
        return;
    }

    if (ensureStorageReady() && loadNow) {
        loadAllValuesFromStorage();
    }
}

void MenuManager::configureStorageArea(uint16_t eepromStartOffset, uint16_t eepromSize) {
    _eepromStartOffset = eepromStartOffset;
    _eepromSize = eepromSize;
}

bool MenuManager::getUseStorage() const {
    return _useStorage;
}

void MenuManager::configureShowTemporaryMessageOnSave(const char* text, uint16_t durationMs, uint8_t dot) {
    const char* safeText = text ? text : "";
    strncpy(_saveMessage, safeText, sizeof(_saveMessage) - 1);
    _saveMessage[sizeof(_saveMessage) - 1] = '\0';
    _saveMessageDurationMs = durationMs;
    _saveMessageDot = dot;
    _showSaveMessage = (_saveMessage[0] != '\0' && durationMs > 0);
}

void MenuManager::clearShowTemporaryMessageOnSave() {
    _showSaveMessage = false;
}

void MenuManager::setNavigationWrap(bool enabled) {
    _navigationWrap = enabled;
}

bool MenuManager::getNavigationWrap() const {
    return _navigationWrap;
}

void MenuManager::setCallbacks(MenuEventCallback onEnter,
                               MenuEventCallback onLeave,
                               MenuValueCallback onValueChange) {
    _onEnter = onEnter;
    _onLeave = onLeave;
    _onValueChange = onValueChange;
}

void MenuManager::setOnEnterCallback(MenuEventCallback callback) {
    _onEnter = callback;
}

void MenuManager::setOnLeaveCallback(MenuEventCallback callback) {
    _onLeave = callback;
}

void MenuManager::setOnValueChangeCallback(MenuValueCallback callback) {
    _onValueChange = callback;
}

uint8_t MenuManager::getAccelerationSteps(uint32_t heldMs,
                                           uint16_t firstStepMs,
                                           uint16_t fastStepMs,
                                           uint8_t maxSteps) const {
    if (maxSteps == 0 || heldMs < firstStepMs) {
        return 1;
    }

    if (fastStepMs == 0) {
        return maxSteps;
    }

    uint32_t steps = 1UL + ((heldMs - firstStepMs) / fastStepMs);
    if (steps > maxSteps) {
        steps = maxSteps;
    }
    return static_cast<uint8_t>(steps);
}

void MenuManager::configureButtonInput(TM16xxButtons* buttons,
                                       uint32_t enterMask,
                                       uint32_t backMask,
                                       uint32_t upMask,
                                       uint32_t downMask) {
    _buttons = buttons;
    _buttonMasks[MENU_BUTTON_ENTER] = enterMask;
    _buttonMasks[MENU_BUTTON_BACK] = backMask;
    _buttonMasks[MENU_BUTTON_UP] = upMask;
    _buttonMasks[MENU_BUTTON_DOWN] = downMask;
    _buttonInputEnabled = (_buttons != nullptr);
    _buttonRawMask = 0;
    _buttonCandidateMask = 0;
    _buttonStableMask = 0;
    _buttonCandidateSinceMs = millis();
    releaseButtonState();
}

void MenuManager::setButtonInputEnabled(bool enabled) {
    _buttonInputEnabled = enabled;
    if (!enabled) {
        _buttonRawMask = 0;
        _buttonCandidateMask = 0;
        _buttonStableMask = 0;
        _buttonCandidateSinceMs = millis();
        releaseButtonState();
    }
}

bool MenuManager::getButtonInputEnabled() const {
    return _buttonInputEnabled;
}

void MenuManager::configureButtonRepeat(uint16_t firstRepeatMs, uint16_t repeatMs) {
    _buttonFirstRepeatMs = firstRepeatMs;
    _buttonRepeatMs = (repeatMs == 0) ? 1 : repeatMs;
}

void MenuManager::configureButtonDebounce(uint16_t debounceMs, bool rejectMultiKey) {
    _buttonDebounceMs = debounceMs;
    _buttonRejectMultiKey = rejectMultiKey;
    _buttonRawMask = 0;
    _buttonCandidateMask = 0;
    _buttonStableMask = 0;
    _buttonCandidateSinceMs = millis();
    releaseButtonState();
}

MenuButtonAction MenuManager::updateButtonsNonBlocking(uint32_t nowMs) {
    if (!_buttonInputEnabled || !_buttons) {
        return MENU_BUTTON_NONE;
    }
    return updateButtonsNonBlocking(_buttons->tick(), nowMs);
}

MenuButtonAction MenuManager::updateButtonsNonBlocking(uint32_t pressedMask, uint32_t nowMs) {
    if (!_buttonInputEnabled) {
        return MENU_BUTTON_NONE;
    }

    pressedMask = debounceButtonMask(pressedMask, nowMs);

    MenuButtonAction action = actionFromMask(pressedMask);
    if (action == MENU_BUTTON_NONE) {
        releaseButtonState();
        clearCurrentValueWrapLock();
        return MENU_BUTTON_NONE;
    }

    bool trigger = repeatHeldButton(action, true, nowMs);
    if (!trigger) {
        return MENU_BUTTON_NONE;
    }

    return applyButtonAction(action, nowMs) ? action : MENU_BUTTON_NONE;
}

bool MenuManager::repeatHeldButton(MenuButtonAction action, bool isHeld, uint32_t nowMs) {
    uint8_t index = static_cast<uint8_t>(action);
    if (index == 0 || index > MENU_BUTTON_DOWN) {
        return false;
    }

    if (!isHeld) {
        _buttonHeld[index] = false;
        _buttonPressedAt[index] = 0;
        _buttonLastRepeatAt[index] = 0;
        return false;
    }

    if (!_buttonHeld[index]) {
        _buttonHeld[index] = true;
        _buttonPressedAt[index] = nowMs;
        _buttonLastRepeatAt[index] = nowMs;
        return true;
    }

    // ENTER and BACK are edge-triggered by design. This prevents enter/exit
    // bouncing while a button is held.
    if (action == MENU_BUTTON_ENTER || action == MENU_BUTTON_BACK) {
        return false;
    }

    uint32_t heldFor = nowMs - _buttonPressedAt[index];
    uint32_t sinceRepeat = nowMs - _buttonLastRepeatAt[index];
    if (heldFor < _buttonFirstRepeatMs || sinceRepeat < _buttonRepeatMs) {
        return false;
    }

    _buttonLastRepeatAt[index] = nowMs;
    return true;
}



void MenuManager::configureScrollingLabels(uint16_t intervalMs, bool enabled) {
    _scrollIntervalMs = (intervalMs == 0) ? 1 : intervalMs;
    _scrollEnabled = enabled;
    resetScrollState();
    forceRefresh();
    showCurrentMenu();
}

void MenuManager::setScrollingLabelsEnabled(bool enabled) {
    if (_scrollEnabled == enabled) {
        return;
    }
    _scrollEnabled = enabled;
    resetScrollState();
    forceRefresh();
    showCurrentMenu();
}

bool MenuManager::getScrollingLabelsEnabled() const {
    return _scrollEnabled;
}

void MenuManager::configureEditableValueBlink(uint16_t intervalMs, bool enabled) {
    _valueBlinkIntervalMs = (intervalMs == 0) ? 1 : intervalMs;
    _valueBlinkEnabled = enabled;
    _valueBlinkState = true;
    _lastValueBlinkMs = millis();
    forceRefresh();
    showCurrentMenu();
}

void MenuManager::setEditableValueBlinkEnabled(bool enabled) {
    if (_valueBlinkEnabled == enabled) {
        return;
    }
    _valueBlinkEnabled = enabled;
    _valueBlinkState = true;
    _lastValueBlinkMs = millis();
    forceRefresh();
    showCurrentMenu();
}

bool MenuManager::getEditableValueBlinkEnabled() const {
    return _valueBlinkEnabled;
}

uint8_t MenuManager::dotFromPosition(uint8_t position) {
    if (position == 0 || position > 4) {
        return MENU_DOT_NONE;
    }
    return static_cast<uint8_t>(1U << (position - 1));
}

uint8_t MenuManager::dots(MenuDotMask dotMask) {
    return static_cast<uint8_t>(dotMask);
}

void MenuManager::showTemporaryMessage(const char* text,
                                       uint16_t durationMs,
                                       uint8_t dot,
                                       bool returnToMenu) {
    const char* safeText = text ? text : "";
    strncpy(_temporaryMessage, safeText, TM1637_MENU_TEXT_CACHE_SIZE - 1);
    _temporaryMessage[TM1637_MENU_TEXT_CACHE_SIZE - 1] = '\0';
    _temporaryDot = dot;
    _temporaryReturnToMenu = returnToMenu;
    _temporaryMessageUntilMs = millis() + durationMs;
    _temporaryMessageActive = true;
    resetScrollState();
    showText(_temporaryMessage, static_cast<uint8_t>(_temporaryDot | activeBlinkDot()));
}

void MenuManager::clearTemporaryMessage(bool restoreMenu) {
    if (!_temporaryMessageActive) {
        return;
    }
    _temporaryMessageActive = false;
    _temporaryMessage[0] = '\0';
    forceRefresh();
    if (restoreMenu) {
        showCurrentMenu();
    }
}

void MenuManager::configureDisplayTimeout(uint32_t timeoutMs, bool wakeToRoot) {
    _displayTimeoutMs = timeoutMs;
    _wakeToRoot = wakeToRoot;
    _displaySleeping = false;
    markActivity();
}

void MenuManager::clearDisplayTimeout() {
    _displayTimeoutMs = 0;
    _displaySleeping = false;
}

void MenuManager::configureIdleJump(uint32_t idleMs, MenuIdleAction action, MenuObject* targetMenu) {
    _idleJumpMs = idleMs;
    _idleAction = action;
    _idleTarget = targetMenu;
    _idleJumpDone = false;
    markActivity();
}

void MenuManager::clearIdleJump() {
    _idleJumpMs = 0;
    _idleAction = MENU_IDLE_NONE;
    _idleTarget = nullptr;
    _idleJumpDone = false;
}

void MenuManager::tick(uint32_t nowMs) {
    if (_temporaryMessageActive && nowMs >= _temporaryMessageUntilMs) {
        bool restore = _temporaryReturnToMenu;
        _temporaryMessageActive = false;
        _temporaryMessage[0] = '\0';
        if (restore && !_displaySleeping) {
            forceRefresh();
            showCurrentMenu();
        }
    }

    updateScroll(nowMs);

    MenuObject* visibleItem = getCurrentMenu();
    if (_valueBlinkEnabled && visibleItem && visibleItem->isValueItem() &&
        _valueBlinkIntervalMs > 0 && nowMs - _lastValueBlinkMs >= _valueBlinkIntervalMs) {
        _lastValueBlinkMs = nowMs;
        _valueBlinkState = !_valueBlinkState;
        if (!_displaySleeping && !_temporaryMessageActive) {
            forceRefresh();
            showCurrentMenu();
        }
    }

    const bool blinkActive = blinkConditionActive();
    if (_blinkEnabled && !blinkActive && _blinkState) {
        _blinkState = false;
        forceRefresh();
        if (_displaySleeping) {
            if (_blinkWhenSleep) {
                darkScreen();
            }
        } else {
            showCurrentMenu();
        }
    }

    if (_blinkEnabled && blinkActive && _blinkIntervalMs > 0 && nowMs - _lastBlinkMs >= _blinkIntervalMs) {
        _lastBlinkMs = nowMs;
        _blinkState = !_blinkState;
        forceRefresh();
        if (_displaySleeping) {
            if (_blinkWhenSleep) {
                darkScreen();
            }
        } else {
            showCurrentMenu();
        }
    }

    if (_lastActivityMs == 0) {
        _lastActivityMs = nowMs;
    }

    uint32_t idleFor = nowMs - _lastActivityMs;

    if (_idleJumpMs > 0 && !_idleJumpDone && idleFor >= _idleJumpMs) {
        switch (_idleAction) {
            case MENU_IDLE_RESET_TO_ROOT:
                if (_displaySleeping) {
                    _currentMenu = _rootMenu;
                    _currentIndex = 0;
                    _menuStackPointer = 0;
                    for (uint8_t i = 0; i < TM1637_MENU_MAX_DEPTH; ++i) {
                        _menuStack[i] = nullptr;
                        _indexStack[i] = 0;
                    }
                    _indexStack[TM1637_MENU_MAX_DEPTH] = 0;
                } else {
                    resetToRoot();
                }
                break;
            case MENU_IDLE_JUMP_TO_MENU:
                if (_idleTarget) {
                    // Internal idle jump should not be blocked by display wake logic.
                    bool wasSleeping = _displaySleeping;
                    _displaySleeping = false;
                    jumpToMenu(_idleTarget);
                    if (wasSleeping) {
                        darkScreen();
                    }
                    _displaySleeping = wasSleeping;
                }
                break;
            case MENU_IDLE_DARK_SCREEN:
                _displaySleeping = true;
                darkScreen();
                break;
            case MENU_IDLE_NONE:
            default:
                break;
        }
        _idleJumpDone = true;
    }

    if (_displayTimeoutMs > 0 && !_displaySleeping && idleFor >= _displayTimeoutMs) {
        _displaySleeping = true;
        darkScreen();
    }
}

void MenuManager::configureBlinkingDot(uint8_t dot,
                                      uint16_t intervalMs,
                                      bool startOn,
                                      const bool* activeWhen,
                                      bool blinkWhenSleep) {
    _blinkDot = dot;
    _blinkIntervalMs = (intervalMs == 0) ? 1 : intervalMs;
    _blinkActiveWhen = activeWhen;
    _blinkWhenSleep = blinkWhenSleep;
    _blinkState = startOn && (activeWhen == nullptr || *activeWhen);
    _blinkEnabled = true;
    _lastBlinkMs = millis();
    forceRefresh();
    if (_displaySleeping) {
        if (_blinkWhenSleep) {
            darkScreen();
        }
    } else {
        showCurrentMenu();
    }
}

void MenuManager::clearBlinkingDot() {
    _blinkEnabled = false;
    _blinkState = false;
    _blinkActiveWhen = nullptr;
    _blinkWhenSleep = false;
    forceRefresh();
    if (_displaySleeping) {
        darkScreen();
    } else {
        showCurrentMenu();
    }
}

void MenuManager::setBlinkingDotEnabled(bool enabled) {
    // Safe to call every loop with a live state such as dmxPresent.
    // The blink timer is only reset when the enabled state actually changes.
    if (_blinkEnabled == enabled) {
        return;
    }

    _blinkEnabled = enabled;
    if (!enabled) {
        _blinkState = false;
    }
    _lastBlinkMs = millis();
    forceRefresh();
    if (_displaySleeping) {
        if (_blinkWhenSleep) {
            darkScreen();
        }
    } else {
        showCurrentMenu();
    }
}

bool MenuManager::getBlinkingDotEnabled() const {
    return _blinkEnabled;
}

bool MenuManager::getBlinkingDotState() const {
    return _blinkState;
}

bool MenuManager::isDisplaySleeping() const {
    return _displaySleeping;
}

void MenuManager::notifyActivity() {
    if (wakeDisplayIfNeeded()) {
        return;
    }
    markActivity();
}

void MenuManager::showCurrentMenu(bool dmxDot) {
    if (_temporaryMessageActive) {
        showText(_temporaryMessage, static_cast<uint8_t>(_temporaryDot | activeBlinkDot()));
        return;
    }
    showMenuObject(getCurrentMenu(), dmxDot);
}

void MenuManager::showCurrentScriptMenu(bool dmxDot) {
    if (_temporaryMessageActive) {
        showText(_temporaryMessage, static_cast<uint8_t>(_temporaryDot | activeBlinkDot()));
        return;
    }
    showMenuObject(_currentMenu, dmxDot);
}

void MenuManager::darkScreen(bool dmxDot) {
    uint8_t dot = dmxDot ? 1 : 0;
    if (_blinkWhenSleep && _displaySleeping) {
        dot = static_cast<uint8_t>(dot | activeBlinkDot());
    }
    showText("    ", dot);
}

void MenuManager::showText(const char* text, uint8_t dot) {
    if (!_display) {
        return;
    }

    const char* safeText = text ? text : "";

#if TM1637_MENU_ENABLE_DISPLAY_CACHE
    if (!_displayDirty && _lastDot == dot && strncmp(_lastText, safeText, TM1637_MENU_TEXT_CACHE_SIZE - 1) == 0) {
        return;
    }

    strncpy(_lastText, safeText, TM1637_MENU_TEXT_CACHE_SIZE - 1);
    _lastText[TM1637_MENU_TEXT_CACHE_SIZE - 1] = '\0';
    _lastDot = dot;
    _displayDirty = false;
#endif

    _display->setDisplayToString(safeText, dot);
}

void MenuManager::forceRefresh() {
#if TM1637_MENU_ENABLE_DISPLAY_CACHE
    _displayDirty = true;
#endif
}

bool MenuManager::wakeDisplayIfNeeded() {
    if (!_displaySleeping) {
        return false;
    }

    _displaySleeping = false;
    markActivity();

    if (_wakeToRoot) {
        resetToRoot();
    } else {
        forceRefresh();
        showCurrentMenu();
    }

    return true;
}

void MenuManager::markActivity() {
    _lastActivityMs = millis();
    _idleJumpDone = false;
}

void MenuManager::fireEnter(MenuObject* item) {
    if (_onEnter) {
        _onEnter(*this, item);
    }
}

void MenuManager::fireLeave(MenuObject* item) {
    if (_onLeave) {
        _onLeave(*this, item);
    }
}

void MenuManager::fireValueChange(MenuObject* item) {
    if (_onValueChange && item) {
        _onValueChange(*this, item, item->getValue());
    }
}

uint32_t MenuManager::sanitizeButtonMask(uint32_t pressedMask) const {
    const uint32_t knownMask = _buttonMasks[MENU_BUTTON_ENTER] |
                               _buttonMasks[MENU_BUTTON_BACK] |
                               _buttonMasks[MENU_BUTTON_UP] |
                               _buttonMasks[MENU_BUTTON_DOWN];
    pressedMask &= knownMask;

    if (!_buttonRejectMultiKey || pressedMask == 0) {
        return pressedMask;
    }

    // TM1637 key scan is effectively single-key for this menu. When two bits
    // are visible at the same time it is usually contact bounce/noise during
    // a transition, so do not allow priority order to turn UP into BACK.
    if ((pressedMask & (pressedMask - 1U)) != 0) {
        return 0;
    }

    return pressedMask;
}

uint32_t MenuManager::debounceButtonMask(uint32_t pressedMask, uint32_t nowMs) {
    pressedMask = sanitizeButtonMask(pressedMask);

    if (_buttonDebounceMs == 0) {
        _buttonRawMask = pressedMask;
        _buttonCandidateMask = pressedMask;
        _buttonStableMask = pressedMask;
        _buttonCandidateSinceMs = nowMs;
        return pressedMask;
    }

    if (pressedMask == 0) {
        _buttonRawMask = 0;
        _buttonCandidateMask = 0;
        _buttonStableMask = 0;
        _buttonCandidateSinceMs = nowMs;
        return 0;
    }

    if (pressedMask != _buttonCandidateMask) {
        _buttonRawMask = pressedMask;
        _buttonCandidateMask = pressedMask;
        _buttonCandidateSinceMs = nowMs;
        return _buttonStableMask;
    }

    _buttonRawMask = pressedMask;
    if (_buttonStableMask != _buttonCandidateMask &&
        static_cast<uint32_t>(nowMs - _buttonCandidateSinceMs) >= _buttonDebounceMs) {
        _buttonStableMask = _buttonCandidateMask;
    }

    return _buttonStableMask;
}

MenuButtonAction MenuManager::actionFromMask(uint32_t pressedMask) const {
    if ((_buttonMasks[MENU_BUTTON_ENTER] != 0) && ((pressedMask & _buttonMasks[MENU_BUTTON_ENTER]) != 0)) {
        return MENU_BUTTON_ENTER;
    }
    if ((_buttonMasks[MENU_BUTTON_BACK] != 0) && ((pressedMask & _buttonMasks[MENU_BUTTON_BACK]) != 0)) {
        return MENU_BUTTON_BACK;
    }
    if ((_buttonMasks[MENU_BUTTON_UP] != 0) && ((pressedMask & _buttonMasks[MENU_BUTTON_UP]) != 0)) {
        return MENU_BUTTON_UP;
    }
    if ((_buttonMasks[MENU_BUTTON_DOWN] != 0) && ((pressedMask & _buttonMasks[MENU_BUTTON_DOWN]) != 0)) {
        return MENU_BUTTON_DOWN;
    }
    return MENU_BUTTON_NONE;
}

bool MenuManager::applyButtonAction(MenuButtonAction action, uint32_t nowMs) {
    MenuObject* current = getCurrentMenu();
    if (current && current->isValueItem()) {
        uint32_t heldMs = 0;
        uint8_t index = static_cast<uint8_t>(action);
        if (index <= MENU_BUTTON_DOWN && _buttonHeld[index]) {
            heldMs = nowMs - _buttonPressedAt[index];
        }
        uint8_t steps = getAccelerationSteps(heldMs);

        switch (action) {
            case MENU_BUTTON_UP:
                return incrementCurrentValue(steps);
            case MENU_BUTTON_DOWN:
                return decrementCurrentValue(steps);
            case MENU_BUTTON_ENTER:
            case MENU_BUTTON_BACK:
                if (_useStorage && current->isValueDirty()) {
                    saveValueWithStorage(current, true, true);
                }
                fireLeave(current);
                return exitMenu();
            case MENU_BUTTON_NONE:
            default:
                return false;
        }
    }

    switch (action) {
        case MENU_BUTTON_ENTER:
            return enterMenu();
        case MENU_BUTTON_BACK:
            return exitMenu();
        case MENU_BUTTON_UP:
            return nextItem();
        case MENU_BUTTON_DOWN:
            return previousItem();
        case MENU_BUTTON_NONE:
        default:
            return false;
    }
}

void MenuManager::releaseButtonState() {
    for (uint8_t i = 0; i < 5; ++i) {
        _buttonHeld[i] = false;
        _buttonPressedAt[i] = 0;
        _buttonLastRepeatAt[i] = 0;
    }
}

bool MenuManager::blinkConditionActive() const {
    return _blinkActiveWhen == nullptr || *_blinkActiveWhen;
}

uint8_t MenuManager::activeBlinkDot() const {
    return (_blinkEnabled && blinkConditionActive() && _blinkState) ? _blinkDot : 0;
}


void MenuManager::resetScrollState() {
    _scrollText = nullptr;
    _scrollOffset = 0;
    _lastScrollMs = millis();
}

void MenuManager::showScrolledText(const char* text, uint8_t dot, bool restart) {
    if (!text) {
        showText("", dot);
        return;
    }

    size_t len = strlen(text);
    if (!_scrollEnabled || len <= 4) {
        if (_scrollText != text) {
            resetScrollState();
        }
        showText(text, dot);
        return;
    }

    if (restart || _scrollText != text || _scrollDot != dot) {
        _scrollText = text;
        _scrollOffset = 0;
        _scrollDot = dot;
        _lastScrollMs = millis();
    }

    char window[5];
    const uint8_t gap = 4;
    uint8_t total = static_cast<uint8_t>(len + gap);
    for (uint8_t i = 0; i < 4; ++i) {
        uint8_t pos = static_cast<uint8_t>((_scrollOffset + i) % total);
        window[i] = (pos < len) ? text[pos] : ' ';
    }
    window[4] = '\0';
    showText(window, dot);
}

void MenuManager::updateScroll(uint32_t nowMs) {
    if (!_scrollEnabled || !_scrollText || _temporaryMessageActive || _displaySleeping) {
        return;
    }

    size_t len = strlen(_scrollText);
    if (len <= 4 || nowMs - _lastScrollMs < _scrollIntervalMs) {
        return;
    }

    _lastScrollMs = nowMs;
    uint8_t total = static_cast<uint8_t>(len + 4);
    _scrollOffset = static_cast<uint8_t>((_scrollOffset + 1) % total);
    forceRefresh();
    showScrolledText(_scrollText, _scrollDot, false);
}

bool MenuManager::valueBlinkVisible() const {
    return !_valueBlinkEnabled || _valueBlinkState;
}

uint8_t MenuManager::saveDirtyValuesRecursive(MenuObject* item, bool onlyDirty, bool clearDirty) {
    if (!item) {
        return 0;
    }

    uint8_t saved = 0;
    if (item->isValueItem() && (!onlyDirty || item->isValueDirty())) {
        if (saveValueWithStorage(item, clearDirty, false)) {
            ++saved;
        }
    }

    for (uint8_t i = 0; i < item->getSubMenuCount(); ++i) {
        saved += saveDirtyValuesRecursive(item->getSubMenu(i), onlyDirty, clearDirty);
    }
    return saved;
}

uint8_t MenuManager::loadValuesRecursive(MenuObject* item) {
    if (!item) {
        return 0;
    }

    uint8_t changed = 0;
    if (item->isValueItem() && loadValueWithStorage(item)) {
        ++changed;
        fireValueChange(item);
    }

    for (uint8_t i = 0; i < item->getSubMenuCount(); ++i) {
        changed += loadValuesRecursive(item->getSubMenu(i));
    }
    return changed;
}

bool MenuManager::saveValueWithStorage(MenuObject* item, bool clearDirty, bool showMessage) {
    if (!item || !item->isValueItem()) {
        return false;
    }

    bool saved = false;
    bool unchanged = false;

    if (item->hasStorageBinding()) {
        saved = item->saveValueToStorage(clearDirty);
        // MenuObject::saveValueToStorage() returns false when a load callback
        // proves the stored value is already identical. In that case it still
        // marks the value clean when requested.
        unchanged = !item->isValueDirty();
    } else if (_useStorage && ensureStorageReady()) {
        uint32_t hash = storageHashForItem(item);
        unchanged = storedDefaultValueMatches(hash, item->getValue());
        if (unchanged) {
            if (clearDirty) {
                item->markValueClean();
            }
        } else {
            saved = writeDefaultStorage(hash, item->getValue());
            if (saved && clearDirty) {
                item->markValueClean();
            }
        }
    }

    if (saved && showMessage) {
        showSaveMessageIfConfigured();
    }
    return saved;
}

bool MenuManager::loadValueWithStorage(MenuObject* item) {
    if (!item || !item->isValueItem()) {
        return false;
    }

    if (item->hasStorageBinding()) {
        return item->loadValueFromStorage();
    }

    if (!_useStorage || !ensureStorageReady()) {
        return false;
    }

    int32_t storedValue = 0;
    if (!readDefaultStorage(storageHashForItem(item), storedValue)) {
        return false;
    }

    bool changed = item->setValue(storedValue);
    item->markValueClean();
    return changed;
}

bool MenuManager::ensureStorageReady() {
    if (_storageReady) {
        return true;
    }

#if defined(ESP32) || defined(ARDUINO_ARCH_ESP32)
    _storageReady = _preferences.begin(_storageNamespace, false);
#else
    #if defined(ESP8266)
    EEPROM.begin(static_cast<int>(_eepromStartOffset) + static_cast<int>(_eepromSize));
    #endif
    _storageReady = true;
#endif
    return _storageReady;
}

bool MenuManager::writeDefaultStorage(uint32_t hash, int32_t value) {
#if defined(ESP32) || defined(ARDUINO_ARCH_ESP32)
    char key[12];
    snprintf(key, sizeof(key), "m%08lX", static_cast<unsigned long>(hash));
    if (_preferences.isKey(key) && _preferences.getInt(key, value) == value) {
        return false; // unchanged: skip physical flash write
    }
    return _preferences.putInt(key, value) > 0;
#else
    struct Record {
        uint32_t magic;
        uint32_t namespaceHash;
        uint32_t hash;
        int32_t value;
    };
    const uint32_t magic = 0x544D5632UL; // TMV2: namespaced EEPROM record
    const uint32_t namespaceHash = storageHashUpdate(2166136261UL, _storageNamespace);
    const int recordSize = static_cast<int>(sizeof(Record));
    const int start = static_cast<int>(_eepromStartOffset);
    const int end = start + static_cast<int>(_eepromSize);
    int freeOffset = -1;

    if (_eepromSize < recordSize) {
        return false;
    }

    for (int offset = start; offset + recordSize <= end; offset += recordSize) {
        Record record;
        EEPROM.get(offset, record);
        if (record.magic == magic && record.namespaceHash == namespaceHash && record.hash == hash) {
            if (record.value == value) {
                return false; // unchanged: skip physical EEPROM write
            }
            record.value = value;
            EEPROM.put(offset, record);
            #if defined(ESP8266)
            EEPROM.commit();
            #endif
            return true;
        }
        if (freeOffset < 0 && record.magic != magic) {
            freeOffset = offset;
        }
    }

    if (freeOffset < 0) {
        return false;
    }

    Record record = { magic, namespaceHash, hash, value };
    EEPROM.put(freeOffset, record);
    #if defined(ESP8266)
    EEPROM.commit();
    #endif
    return true;
#endif
}

bool MenuManager::readDefaultStorage(uint32_t hash, int32_t& valueOut) {
#if defined(ESP32) || defined(ARDUINO_ARCH_ESP32)
    char key[12];
    snprintf(key, sizeof(key), "m%08lX", static_cast<unsigned long>(hash));
    if (!_preferences.isKey(key)) {
        return false;
    }
    valueOut = _preferences.getInt(key, valueOut);
    return true;
#else
    struct Record {
        uint32_t magic;
        uint32_t namespaceHash;
        uint32_t hash;
        int32_t value;
    };
    const uint32_t magic = 0x544D5632UL; // TMV2
    const uint32_t namespaceHash = storageHashUpdate(2166136261UL, _storageNamespace);
    const int recordSize = static_cast<int>(sizeof(Record));
    const int start = static_cast<int>(_eepromStartOffset);
    const int end = start + static_cast<int>(_eepromSize);

    if (_eepromSize < recordSize) {
        return false;
    }

    for (int offset = start; offset + recordSize <= end; offset += recordSize) {
        Record record;
        EEPROM.get(offset, record);
        if (record.magic == magic && record.namespaceHash == namespaceHash && record.hash == hash) {
            valueOut = record.value;
            return true;
        }
    }
    return false;
#endif
}

bool MenuManager::storedDefaultValueMatches(uint32_t hash, int32_t value) {
    int32_t storedValue = 0;
    return readDefaultStorage(hash, storedValue) && storedValue == value;
}

uint32_t MenuManager::storageHashForItem(MenuObject* target) const {
    if (!target) {
        return 0;
    }
    if (target->getStorageKey() && target->getStorageKey()[0] != '\0') {
        return storageHashUpdate(2166136261UL, target->getStorageKey());
    }

    uint32_t hashOut = 0;
    if (storageHashForItemRecursive(_rootMenu, target, storageHashUpdate(2166136261UL, _rootMenu ? _rootMenu->getName() : "root"), hashOut)) {
        return hashOut;
    }
    // Last-resort fallback. Normally the item should be reachable from root.
    return storageHashUpdate(2166136261UL, target->getName());
}

bool MenuManager::storageHashForItemRecursive(MenuObject* parent, MenuObject* target, uint32_t hash, uint32_t& hashOut) const {
    if (!parent) {
        return false;
    }

    if (parent == target) {
        hashOut = hash;
        return true;
    }

    for (uint8_t i = 0; i < parent->getSubMenuCount(); ++i) {
        MenuObject* child = parent->getSubMenu(i);
        if (!child) {
            continue;
        }
        uint32_t childHash = hash;
        childHash = storageHashUpdateByte(childHash, '/');
        childHash = storageHashUpdate(childHash, child->getName());
        childHash = storageHashUpdateByte(childHash, '#');
        childHash = storageHashUpdateByte(childHash, i);
        if (storageHashForItemRecursive(child, target, childHash, hashOut)) {
            return true;
        }
    }
    return false;
}

uint32_t MenuManager::storageHashUpdate(uint32_t hash, const char* text) {
    const char* p = text ? text : "";
    while (*p) {
        hash = storageHashUpdateByte(hash, static_cast<uint8_t>(*p++));
    }
    return hash;
}

uint32_t MenuManager::storageHashUpdateByte(uint32_t hash, uint8_t value) {
    hash ^= value;
    hash *= 16777619UL;
    return hash;
}

void MenuManager::showSaveMessageIfConfigured() {
    if (_showSaveMessage) {
        showTemporaryMessage(_saveMessage, _saveMessageDurationMs, _saveMessageDot, true);
    }
}

bool MenuManager::findMenuPath(MenuObject* root,
                               MenuObject* target,
                               uint8_t depth,
                               MenuObject** parents,
                               uint8_t* indexes,
                               uint8_t& targetDepth,
                               uint8_t& targetIndex,
                               MenuObject*& targetParent) const {
    if (!root || !target || depth >= TM1637_MENU_MAX_DEPTH) {
        return false;
    }

    uint8_t count = root->getSubMenuCount();
    for (uint8_t i = 0; i < count; ++i) {
        MenuObject* child = root->getSubMenu(i);
        if (!child) {
            continue;
        }

        TM1637_MENU_DX_PRINTF("TM1637 Menu: check %s\n", child->getName());

        if (child == target) {
            targetDepth = depth;
            targetIndex = i;
            targetParent = root;
            return true;
        }

        if (child->hasSubMenus() && depth + 1 < TM1637_MENU_MAX_DEPTH) {
            parents[depth] = root;
            indexes[depth] = i;
            if (findMenuPath(child, target, static_cast<uint8_t>(depth + 1), parents, indexes,
                             targetDepth, targetIndex, targetParent)) {
                return true;
            }
        }
    }

    return false;
}

void MenuManager::showMenuObject(MenuObject* item, bool dmxDot) {
    if (!item) {
        return;
    }

    uint8_t dot = static_cast<uint8_t>(item->getDot() | (dmxDot ? 1 : 0) | activeBlinkDot());

    if (item->isValueItem()) {
        resetScrollState();
        char buffer[TM1637_MENU_TEXT_CACHE_SIZE];
        if (valueBlinkVisible()) {
            item->formatValue(buffer, sizeof(buffer));
        } else {
            strncpy(buffer, "    ", sizeof(buffer));
            buffer[sizeof(buffer) - 1] = '\0';
        }
        showText(buffer, dot);
        return;
    }

    showScrolledText(item->getName(), dot, false);
}

void MenuManager::printDebug() const {
#if TM1637_MENU_DEBUG_EXTRA
    TM1637_MENU_DX_PRINTF("TM1637 Menu: depth=%u index=%u count=%u container=%s selected=%s\n",
                           _menuStackPointer,
                           _currentIndex,
                           _currentMenu ? _currentMenu->getSubMenuCount() : 0,
                           _currentMenu ? _currentMenu->getName() : "NULL",
                           getCurrentMenu() ? getCurrentMenu()->getName() : "NULL");
#endif
}
