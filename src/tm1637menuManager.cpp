#include "tm1637menuManager.h"
#include <string.h>

MenuManager::MenuManager(TM1637* display, MenuObject* rootMenu)
    : _display(display),
      _rootMenu(rootMenu),
      _currentMenu(rootMenu),
      _menuStackPointer(0),
      _currentIndex(0) {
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
    if (!_currentMenu || !_currentMenu->hasSubMenus()) {
        return false;
    }

    MenuObject* selected = _currentMenu->getSubMenu(_currentIndex);
    if (!selected || !selected->hasSubMenus()) {
        showCurrentMenu();
        return false;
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
    showCurrentMenu();
    return true;
}

bool MenuManager::exitMenu() {
    if (!_currentMenu) {
        return false;
    }

    _indexStack[_menuStackPointer] = _currentIndex;

    if (_menuStackPointer > 0) {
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
    if (!_currentMenu) {
        return false;
    }

    uint8_t count = _currentMenu->getSubMenuCount();
    if (count == 0) {
        return false;
    }

    _currentIndex = static_cast<uint8_t>((_currentIndex + 1) % count);
    _indexStack[_menuStackPointer] = _currentIndex;

    printDebug();
    showCurrentMenu();
    return true;
}

bool MenuManager::previousItem() {
    if (!_currentMenu) {
        return false;
    }

    uint8_t count = _currentMenu->getSubMenuCount();
    if (count == 0) {
        return false;
    }

    _currentIndex = (_currentIndex == 0) ? static_cast<uint8_t>(count - 1) : static_cast<uint8_t>(_currentIndex - 1);
    _indexStack[_menuStackPointer] = _currentIndex;

    printDebug();
    showCurrentMenu();
    return true;
}

bool MenuManager::jumpToMenu(MenuObject* targetMenu) {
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
