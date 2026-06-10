#ifndef TM1637_MENU_MANAGER_H
#define TM1637_MENU_MANAGER_H

#include <Arduino.h>
#include <TM1637.h>
#include <TM16xxDisplay.h>
#include <TM16xxButtons.h>
#include "tm1637menuObject.h"

#define TM1637_MENU_MANAGER_VERSION "2.0.0"
#define TM1637_MENU_MANAGER_VERSION_MAJOR 2
#define TM1637_MENU_MANAGER_VERSION_MINOR 0
#define TM1637_MENU_MANAGER_VERSION_PATCH 0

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

#if TM1637_MENU_ENABLE_DISPLAY_CACHE
    char _lastText[TM1637_MENU_TEXT_CACHE_SIZE];
    uint8_t _lastDot;
    bool _displayDirty;
#endif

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
