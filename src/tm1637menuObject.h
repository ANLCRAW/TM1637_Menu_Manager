#ifndef TM1637_MENU_OBJECT_H
#define TM1637_MENU_OBJECT_H

#include <Arduino.h>

#ifndef TM1637_MENU_MAX_SUBMENUS
#define TM1637_MENU_MAX_SUBMENUS 16
#endif

// Backwards-compatible alias used by v1.x sketches.
#ifndef MAX_SUBMENUS
#define MAX_SUBMENUS TM1637_MENU_MAX_SUBMENUS
#endif

class MenuObject {
public:
    MenuObject(const char* name, uint8_t dot = 0);
    MenuObject(const String& name, uint8_t dot = 0);

    bool addSubMenu(MenuObject* submenu);
    bool setSubMenu(uint8_t index, MenuObject* submenu);
    void clearSubMenus();

    const char* getName() const;
    String getNameString() const;
    uint8_t getDot() const;
    MenuObject* getSubMenu(uint8_t index) const;
    uint8_t getSubMenuCount() const;
    bool hasSubMenus() const;

    void setName(const char* name);
    void setName(const String& name);
    void setDot(uint8_t dot);

private:
    const char* _name;
    String _ownedName;
    uint8_t _dot;
    uint8_t _subMenuCount;
    MenuObject* _subMenus[TM1637_MENU_MAX_SUBMENUS];
};

#endif
