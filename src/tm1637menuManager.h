#ifndef TM1637_MENU_MANAGER_H
#define TM1637_MENU_MANAGER_H

#include <Arduino.h>
#include <TM1637.h>
#include <TM16xxDisplay.h>
#include <TM16xxButtons.h>
#include <stdint.h>
#include "tm1637menuObject.h"

#define TM1637_MENU_MANAGER_VERSION "2.0.1"
#define TM1637_MENU_MANAGER_VERSION_MAJOR 2
#define TM1637_MENU_MANAGER_VERSION_MINOR 0
#define TM1637_MENU_MANAGER_VERSION_PATCH 1

#ifndef TM1637_MENU_MAX_DEPTH
#define TM1637_MENU_MAX_DEPTH 8
#endif

#ifndef TM1637_MENU_ENABLE_DISPLAY_CACHE
#define TM1637_MENU_ENABLE_DISPLAY_CACHE 1
#endif

#ifndef TM1637_MENU_TEXT_CACHE_SIZE
#define TM1637_MENU_TEXT_CACHE_SIZE 12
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

enum MenuIdleAction : uint8_t {
    MENU_IDLE_NONE = 0,
    MENU_IDLE_DARK_SCREEN,
    MENU_IDLE_RESET_TO_ROOT,
    MENU_IDLE_JUMP_TO_MENU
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

    void configureDisplayTimeout(uint32_t timeoutMs, bool wakeToRoot = false);
    void clearDisplayTimeout();
    void configureIdleJump(uint32_t idleMs,
                           MenuIdleAction action = MENU_IDLE_RESET_TO_ROOT,
                           MenuObject* targetMenu = nullptr);
    void clearIdleJump();
    void tick(uint32_t nowMs = millis());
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
