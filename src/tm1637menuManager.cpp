#include "tm1637menuManager.h"
#include <string.h>

MenuManager::MenuManager(TM1637* display, MenuObject* rootMenu)
    : _display(display),
      _rootMenu(rootMenu),
      _currentMenu(rootMenu),
      _menuStackPointer(0),
      _currentIndex(0),
      _navigationWrap(true),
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
      _idleJumpDone(false) {
    for (uint8_t i = 0; i < TM1637_MENU_MAX_DEPTH; ++i) {
        _menuStack[i] = nullptr;
        _indexStack[i] = 0;
    }
    _indexStack[TM1637_MENU_MAX_DEPTH] = 0;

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
                darkScreen();
                _displaySleeping = true;
                break;
            case MENU_IDLE_NONE:
            default:
                break;
        }
        _idleJumpDone = true;
    }

    if (_displayTimeoutMs > 0 && !_displaySleeping && idleFor >= _displayTimeoutMs) {
        darkScreen();
        _displaySleeping = true;
    }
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
    showMenuObject(getCurrentMenu(), dmxDot);
}

void MenuManager::showCurrentScriptMenu(bool dmxDot) {
    showMenuObject(_currentMenu, dmxDot);
}

void MenuManager::darkScreen(bool dmxDot) {
    showText("    ", dmxDot ? 1 : 0);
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

    uint8_t dot = static_cast<uint8_t>(item->getDot() + (dmxDot ? 1 : 0));

    if (item->isValueItem()) {
        char buffer[TM1637_MENU_TEXT_CACHE_SIZE];
        item->formatValue(buffer, sizeof(buffer));
        showText(buffer, dot);
        return;
    }

    showText(item->getName(), dot);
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
