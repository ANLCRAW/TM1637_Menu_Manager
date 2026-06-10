#include "tm1637menuObject.h"

MenuObject::MenuObject(const char* name, uint8_t dot)
    : _name(name ? name : ""), _ownedName(), _dot(dot), _subMenuCount(0) {
    for (uint8_t i = 0; i < TM1637_MENU_MAX_SUBMENUS; ++i) {
        _subMenus[i] = nullptr;
    }
}

MenuObject::MenuObject(const String& name, uint8_t dot)
    : _name(nullptr), _ownedName(name), _dot(dot), _subMenuCount(0) {
    _name = _ownedName.c_str();
    for (uint8_t i = 0; i < TM1637_MENU_MAX_SUBMENUS; ++i) {
        _subMenus[i] = nullptr;
    }
}

bool MenuObject::addSubMenu(MenuObject* submenu) {
    if (!submenu || _subMenuCount >= TM1637_MENU_MAX_SUBMENUS) {
        return false;
    }

    _subMenus[_subMenuCount++] = submenu;
    return true;
}

bool MenuObject::setSubMenu(uint8_t index, MenuObject* submenu) {
    if (index >= _subMenuCount || !submenu) {
        return false;
    }

    _subMenus[index] = submenu;
    return true;
}

void MenuObject::clearSubMenus() {
    for (uint8_t i = 0; i < _subMenuCount; ++i) {
        _subMenus[i] = nullptr;
    }
    _subMenuCount = 0;
}

const char* MenuObject::getName() const {
    return _name ? _name : "";
}

String MenuObject::getNameString() const {
    return String(getName());
}

uint8_t MenuObject::getDot() const {
    return _dot;
}

MenuObject* MenuObject::getSubMenu(uint8_t index) const {
    if (index < _subMenuCount) {
        return _subMenus[index];
    }
    return nullptr;
}

uint8_t MenuObject::getSubMenuCount() const {
    return _subMenuCount;
}

bool MenuObject::hasSubMenus() const {
    return _subMenuCount > 0;
}

void MenuObject::setName(const char* name) {
    _ownedName = "";
    _name = name ? name : "";
}

void MenuObject::setName(const String& name) {
    _ownedName = name;
    _name = _ownedName.c_str();
}

void MenuObject::setDot(uint8_t dot) {
    _dot = dot;
}
