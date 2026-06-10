#ifndef TM1637_MENU_OBJECT_H
#define TM1637_MENU_OBJECT_H

#include <Arduino.h>
#include <stdint.h>

typedef bool (*MenuValueLoadCallback)(const char* key, int32_t& valueOut);
typedef bool (*MenuValueSaveCallback)(const char* key, int32_t value);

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

    // v2.0.1 numeric value helper. It keeps the menu object readable while the
    // actual value stays owned by your project/settings struct.
    void bindValue(int32_t* value,
                   int32_t minValue,
                   int32_t maxValue,
                   int32_t step = 1,
                   const char* format = "%4ld",
                   bool valueWrap = true,
                   bool pauseBeforeWrapAtMin = true,
                   bool pauseBeforeWrapAtMax = true);
    void unbindValue();
    bool isValueItem() const;
    bool setValue(int32_t value);
    bool incrementValue(uint8_t steps = 1);
    bool decrementValue(uint8_t steps = 1);
    int32_t getValue() const;
    int32_t getMinValue() const;
    int32_t getMaxValue() const;
    int32_t getStep() const;
    const char* getValueFormat() const;
    void setValueFormat(const char* format);
    void formatValue(char* buffer, size_t bufferSize) const;

    // v2.0.2 value-end behavior helpers.
    void setValueWrap(bool enabled);
    bool getValueWrap() const;
    void configureValueStopBeforeWrap(bool stopAtMin, bool stopAtMax);
    bool getStopAtMinBeforeWrap() const;
    bool getStopAtMaxBeforeWrap() const;
    void clearValueWrapLock();

    // v2.1.0 lightweight storage binding. The callbacks can wrap Preferences,
    // EEPROM, NVS, SD, LittleFS, or any project-owned settings object.
    void bindStorage(const char* key,
                     MenuValueLoadCallback loadCallback,
                     MenuValueSaveCallback saveCallback,
                     bool loadNow = false);
    void unbindStorage();
    bool loadValueFromStorage();
    bool saveValueToStorage(bool clearDirty = true);
    const char* getStorageKey() const;
    bool hasStorageBinding() const;
    bool isValueDirty() const;
    void setValueDirty(bool dirty);
    void markValueClean();

private:
    const char* _name;
    String _ownedName;
    uint8_t _dot;
    uint8_t _subMenuCount;
    MenuObject* _subMenus[TM1637_MENU_MAX_SUBMENUS];

    int32_t* _value;
    int32_t _minValue;
    int32_t _maxValue;
    int32_t _step;
    const char* _valueFormat;
    bool _valueWrap;
    bool _stopAtMinBeforeWrap;
    bool _stopAtMaxBeforeWrap;
    bool _wrapLockedMin;
    bool _wrapLockedMax;
    bool _wrapReadyMin;
    bool _wrapReadyMax;

    const char* _storageKey;
    MenuValueLoadCallback _loadCallback;
    MenuValueSaveCallback _saveCallback;
    bool _valueDirty;

    int32_t clampValue(int32_t value) const;
};

#endif
