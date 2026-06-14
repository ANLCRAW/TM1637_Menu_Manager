#ifndef TM1637_MENU_MANAGER_H
#define TM1637_MENU_MANAGER_H

#include <Arduino.h>
#include <TM1637.h>
#include <TM16xxDisplay.h>
#include <TM16xxButtons.h>
#include <stdint.h>
#include "tm1637menuObject.h"

#if defined(ESP32) || defined(ARDUINO_ARCH_ESP32)
#include <Preferences.h>
#else
#include <EEPROM.h>
#endif

#define TM1637_MENU_MANAGER_VERSION "2.1.2"
#define TM1637_MENU_MANAGER_VERSION_MAJOR 2
#define TM1637_MENU_MANAGER_VERSION_MINOR 1
#define TM1637_MENU_MANAGER_VERSION_PATCH 2

#ifndef TM1637_MENU_MAX_DEPTH
#define TM1637_MENU_MAX_DEPTH 8
#endif

#ifndef TM1637_MENU_ENABLE_DISPLAY_CACHE
#define TM1637_MENU_ENABLE_DISPLAY_CACHE 1
#endif

#ifndef TM1637_MENU_TEXT_CACHE_SIZE
#define TM1637_MENU_TEXT_CACHE_SIZE 12
#endif

#ifndef TM1637_MENU_EEPROM_SIZE
#define TM1637_MENU_EEPROM_SIZE 512
#endif

#ifndef TM1637_MENU_EEPROM_OFFSET
#define TM1637_MENU_EEPROM_OFFSET 0
#endif

#ifndef TM1637_MENU_DEBUG
#define TM1637_MENU_DEBUG 0
#endif

#ifndef TM1637_MENU_DEBUG_EXTRA
#define TM1637_MENU_DEBUG_EXTRA 0
#endif

#if TM1637_MENU_DEBUG
#define TM1637_MENU_D_BEGIN(...)   Serial.begin(__VA_ARGS__)
#define TM1637_MENU_D_PRINTF(...)  Serial.printf(__VA_ARGS__)
#define TM1637_MENU_D_PRINT(...)   Serial.print(__VA_ARGS__)
#define TM1637_MENU_D_PRINTLN(...) Serial.println(__VA_ARGS__)
#else
#define TM1637_MENU_D_BEGIN(...)
#define TM1637_MENU_D_PRINTF(...)
#define TM1637_MENU_D_PRINT(...)
#define TM1637_MENU_D_PRINTLN(...)
#endif

#if TM1637_MENU_DEBUG_EXTRA
#define TM1637_MENU_DX_PRINTF(...)  Serial.printf(__VA_ARGS__)
#define TM1637_MENU_DX_PRINTLN(...) Serial.println(__VA_ARGS__)
#else
#define TM1637_MENU_DX_PRINTF(...)
#define TM1637_MENU_DX_PRINTLN(...)
#endif

// Backwards-compatible debug macro names used by v1.x.
#ifndef D_begin
#define D_begin(...) TM1637_MENU_D_BEGIN(__VA_ARGS__)
#define D_printf(...) TM1637_MENU_D_PRINTF(__VA_ARGS__)
#define D_print(...) TM1637_MENU_D_PRINT(__VA_ARGS__)
#define D_println(...) TM1637_MENU_D_PRINTLN(__VA_ARGS__)
#endif

class MenuManager;

typedef void (*MenuEventCallback)(MenuManager& manager, MenuObject* item);
typedef void (*MenuValueCallback)(MenuManager& manager, MenuObject* item, int32_t value);

// Human-readable TM1637 dot/colon masks. These map to the raw dot mask used by
// TM16xx/TM1637, but sketches can use names instead of magic numbers.
enum MenuDotMask : uint8_t {
    MENU_DOT_NONE = 0x00,
    MENU_DOT_1    = 0x01,
    MENU_DOT_2    = 0x02,
    MENU_DOT_3    = 0x04,
    MENU_DOT_4    = 0x08,
    MENU_DOT_ALL  = 0x0F,

    // Common readable aliases. For many DMX fixtures the first dot is used as
    // the DMX-present indicator. The left/center/right aliases are display
    // layout names, not bit-order names.
    MENU_DOT_DMX    = MENU_DOT_1,
    MENU_DOT_RIGHT  = MENU_DOT_2,
    MENU_DOT_CENTER = MENU_DOT_3,
    MENU_DOT_LEFT   = MENU_DOT_4
};

enum MenuIdleAction : uint8_t {
    MENU_IDLE_NONE = 0,
    MENU_IDLE_DARK_SCREEN,
    MENU_IDLE_RESET_TO_ROOT,
    MENU_IDLE_JUMP_TO_MENU
};

enum MenuButtonAction : uint8_t {
    MENU_BUTTON_NONE = 0,
    MENU_BUTTON_ENTER,
    MENU_BUTTON_BACK,
    MENU_BUTTON_UP,
    MENU_BUTTON_DOWN
};

class MenuManager {
public:
    MenuManager(TM1637* display, MenuObject* rootMenu);
    ~MenuManager() = default;

    MenuObject* getRootMenu() const;
    MenuObject* getCurrentContainer() const;
    MenuObject* getCurrentMenu() const;
    uint8_t getCurrentIndex() const;
    uint8_t getDepth() const;

    bool enterMenu();
    bool exitMenu();
    bool nextItem();
    bool previousItem();
    bool jumpToMenu(MenuObject* targetMenu);
    void resetToRoot();

    bool incrementCurrentValue(uint8_t steps = 1);
    bool decrementCurrentValue(uint8_t steps = 1);
    bool setCurrentValue(int32_t value);
    bool showCurrentValue();
    void clearCurrentValueWrapLock();

    bool saveCurrentValueToStorage(bool clearDirty = true);
    bool loadCurrentValueFromStorage();
    uint8_t saveAllDirtyValues(bool clearDirty = true);
    uint8_t saveAllValuesToStorage(bool clearDirty = true);
    uint8_t loadAllValuesFromStorage();

    // v2.1.1: automatic internal storage backend. ESP32 uses NVS
    // Preferences; Arduino/AVR uses EEPROM records. When enabled, values are
    // loaded by configureUseStorage(..., loadNow=true) and dirty values are
    // saved automatically when the user leaves a value item.
    void configureUseStorage(bool enabled,
                             const char* storageNamespace = "tm1637menu",
                             bool loadNow = true,
                             uint16_t eepromStartOffset = TM1637_MENU_EEPROM_OFFSET,
                             uint16_t eepromSize = TM1637_MENU_EEPROM_SIZE);
    void configureStorageArea(uint16_t eepromStartOffset,
                              uint16_t eepromSize = TM1637_MENU_EEPROM_SIZE);
    bool getUseStorage() const;
    void configureShowTemporaryMessageOnSave(const char* text = "SAVE",
                                             uint16_t durationMs = 700,
                                             uint8_t dot = MENU_DOT_NONE);
    void clearShowTemporaryMessageOnSave();

    void setNavigationWrap(bool enabled);
    bool getNavigationWrap() const;

    void setCallbacks(MenuEventCallback onEnter,
                      MenuEventCallback onLeave = nullptr,
                      MenuValueCallback onValueChange = nullptr);
    void setOnEnterCallback(MenuEventCallback callback);
    void setOnLeaveCallback(MenuEventCallback callback);
    void setOnValueChangeCallback(MenuValueCallback callback);

    uint8_t getAccelerationSteps(uint32_t heldMs,
                                 uint16_t firstStepMs = 500,
                                 uint16_t fastStepMs = 150,
                                 uint8_t maxSteps = 10) const;

    void configureButtonInput(TM16xxButtons* buttons,
                              uint32_t enterMask,
                              uint32_t backMask,
                              uint32_t upMask,
                              uint32_t downMask);
    void setButtonInputEnabled(bool enabled);
    bool getButtonInputEnabled() const;
    void configureButtonRepeat(uint16_t firstRepeatMs = 450,
                               uint16_t repeatMs = 120);
    /**
     * @brief Configure stable-mask debouncing for built-in TM16xx button polling.
     *
     * A TM1637 key scan can occasionally report a neighbouring key for one poll
     * while the contacts settle. Keeping the mask stable for a short time before
     * accepting a new press prevents UP/DOWN from being interpreted as BACK or
     * ENTER. Set debounceMs to 0 to restore the pre-2.1.2 immediate behavior.
     *
     * @param debounceMs Time that a non-zero mask must remain unchanged before
     *                   it is accepted as a button press.
     * @param rejectMultiKey When true, masks containing more than one pressed
     *                       key are ignored until a single key is stable.
     */
    void configureButtonDebounce(uint16_t debounceMs = 30,
                                 bool rejectMultiKey = true);
    MenuButtonAction updateButtonsNonBlocking(uint32_t nowMs = millis());
    MenuButtonAction updateButtonsNonBlocking(uint32_t pressedMask, uint32_t nowMs);
    bool repeatHeldButton(MenuButtonAction action, bool isHeld, uint32_t nowMs);

    void configureScrollingLabels(uint16_t intervalMs = 350, bool enabled = true);
    void setScrollingLabelsEnabled(bool enabled);
    bool getScrollingLabelsEnabled() const;

    void configureEditableValueBlink(uint16_t intervalMs = 350, bool enabled = true);
    void setEditableValueBlinkEnabled(bool enabled);
    bool getEditableValueBlinkEnabled() const;

    static uint8_t dotFromPosition(uint8_t position);
    static uint8_t dots(MenuDotMask dotMask);

    void showTemporaryMessage(const char* text,
                              uint16_t durationMs = 1000,
                              uint8_t dot = MENU_DOT_NONE,
                              bool returnToMenu = true);
    void clearTemporaryMessage(bool restoreMenu = true);

    void configureDisplayTimeout(uint32_t timeoutMs, bool wakeToRoot = false);
    void clearDisplayTimeout();
    void configureIdleJump(uint32_t idleMs,
                           MenuIdleAction action = MENU_IDLE_RESET_TO_ROOT,
                           MenuObject* targetMenu = nullptr);
    void clearIdleJump();
    void tick(uint32_t nowMs = millis());
    void configureBlinkingDot(uint8_t dot,
                              uint16_t intervalMs = 500,
                              bool startOn = true,
                              const bool* activeWhen = nullptr,
                              bool blinkWhenSleep = false);
    void clearBlinkingDot();
    void setBlinkingDotEnabled(bool enabled);
    bool getBlinkingDotEnabled() const;
    bool getBlinkingDotState() const;
    bool isDisplaySleeping() const;
    void notifyActivity();

    void showCurrentMenu(bool dmxDot = false);
    void showCurrentScriptMenu(bool dmxDot = false);
    void darkScreen(bool dmxDot = false);
    void showText(const char* text, uint8_t dot = 0);
    void forceRefresh();

    bool getCurrentMenuIsMain() const;
    bool getTargetMenuIsMain(MenuObject* targetMenu) const;
    bool getCurrentMenuIsSub() const;
    bool getCurrentMenuIsSubSub() const;

private:
    TM1637* _display;
    MenuObject* _rootMenu;
    MenuObject* _currentMenu;
    MenuObject* _menuStack[TM1637_MENU_MAX_DEPTH];
    uint8_t _indexStack[TM1637_MENU_MAX_DEPTH + 1];
    uint8_t _menuStackPointer;
    uint8_t _currentIndex;
    bool _navigationWrap;

    TM16xxButtons* _buttons;
    uint32_t _buttonMasks[5];
    bool _buttonInputEnabled;
    uint16_t _buttonFirstRepeatMs;
    uint16_t _buttonRepeatMs;
    uint16_t _buttonDebounceMs;
    bool _buttonRejectMultiKey;
    uint32_t _buttonRawMask;
    uint32_t _buttonCandidateMask;
    uint32_t _buttonStableMask;
    uint32_t _buttonCandidateSinceMs;
    bool _buttonHeld[5];
    uint32_t _buttonPressedAt[5];
    uint32_t _buttonLastRepeatAt[5];

    MenuEventCallback _onEnter;
    MenuEventCallback _onLeave;
    MenuValueCallback _onValueChange;

    uint32_t _lastActivityMs;
    uint32_t _displayTimeoutMs;
    bool _wakeToRoot;
    bool _displaySleeping;

    uint32_t _idleJumpMs;
    MenuIdleAction _idleAction;
    MenuObject* _idleTarget;
    bool _idleJumpDone;

    uint8_t _blinkDot;
    uint16_t _blinkIntervalMs;
    uint32_t _lastBlinkMs;
    bool _blinkEnabled;
    bool _blinkState;
    const bool* _blinkActiveWhen;
    bool _blinkWhenSleep;

    bool _scrollEnabled;
    uint16_t _scrollIntervalMs;
    uint32_t _lastScrollMs;
    const char* _scrollText;
    uint8_t _scrollOffset;
    uint8_t _scrollDot;

    bool _valueBlinkEnabled;
    uint16_t _valueBlinkIntervalMs;
    uint32_t _lastValueBlinkMs;
    bool _valueBlinkState;

    bool _temporaryMessageActive;
    char _temporaryMessage[TM1637_MENU_TEXT_CACHE_SIZE];
    uint8_t _temporaryDot;
    uint32_t _temporaryMessageUntilMs;
    bool _temporaryReturnToMenu;

    bool _useStorage;
    bool _storageReady;
    char _storageNamespace[16];
    uint16_t _eepromStartOffset;
    uint16_t _eepromSize;
    bool _showSaveMessage;
    char _saveMessage[TM1637_MENU_TEXT_CACHE_SIZE];
    uint16_t _saveMessageDurationMs;
    uint8_t _saveMessageDot;

#if defined(ESP32) || defined(ARDUINO_ARCH_ESP32)
    Preferences _preferences;
#endif

#if TM1637_MENU_ENABLE_DISPLAY_CACHE
    char _lastText[TM1637_MENU_TEXT_CACHE_SIZE];
    uint8_t _lastDot;
    bool _displayDirty;
#endif

    bool wakeDisplayIfNeeded();
    void markActivity();
    void fireEnter(MenuObject* item);
    void fireLeave(MenuObject* item);
    void fireValueChange(MenuObject* item);
    MenuButtonAction actionFromMask(uint32_t pressedMask) const;
    uint32_t sanitizeButtonMask(uint32_t pressedMask) const;
    uint32_t debounceButtonMask(uint32_t pressedMask, uint32_t nowMs);
    bool applyButtonAction(MenuButtonAction action, uint32_t nowMs);
    void releaseButtonState();
    bool blinkConditionActive() const;
    uint8_t activeBlinkDot() const;
    void resetScrollState();
    void showScrolledText(const char* text, uint8_t dot, bool restart);
    void updateScroll(uint32_t nowMs);
    bool valueBlinkVisible() const;
    uint8_t saveDirtyValuesRecursive(MenuObject* item, bool onlyDirty, bool clearDirty);
    uint8_t loadValuesRecursive(MenuObject* item);
    bool saveValueWithStorage(MenuObject* item, bool clearDirty, bool showMessage);
    bool loadValueWithStorage(MenuObject* item);
    bool ensureStorageReady();
    bool writeDefaultStorage(uint32_t hash, int32_t value);
    bool readDefaultStorage(uint32_t hash, int32_t& valueOut);
    bool storedDefaultValueMatches(uint32_t hash, int32_t value);
    uint32_t storageHashForItem(MenuObject* target) const;
    bool storageHashForItemRecursive(MenuObject* parent, MenuObject* target, uint32_t hash, uint32_t& hashOut) const;
    static uint32_t storageHashUpdate(uint32_t hash, const char* text);
    static uint32_t storageHashUpdateByte(uint32_t hash, uint8_t value);
    void showSaveMessageIfConfigured();

    bool findMenuPath(MenuObject* root,
                      MenuObject* target,
                      uint8_t depth,
                      MenuObject** parents,
                      uint8_t* indexes,
                      uint8_t& targetDepth,
                      uint8_t& targetIndex,
                      MenuObject*& targetParent) const;

    void showMenuObject(MenuObject* item, bool dmxDot);
    void printDebug() const;
};

#endif
