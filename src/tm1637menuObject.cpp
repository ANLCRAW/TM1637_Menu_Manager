#include "tm1637menuObject.h"
#include <stdio.h>

MenuObject::MenuObject(const char* name, uint8_t dot)
    : _name(name ? name : ""),
      _ownedName(),
      _dot(dot),
      _subMenuCount(0),
      _value(nullptr),
      _minValue(0),
      _maxValue(0),
      _step(1),
      _valueFormat("%4ld"),
      _valueWrap(false),
      _stopAtMinBeforeWrap(false),
      _stopAtMaxBeforeWrap(false),
      _wrapLockedMin(false),
      _wrapLockedMax(false),
      _wrapReadyMin(false),
      _wrapReadyMax(false),
      _storageKey(nullptr),
      _loadCallback(nullptr),
      _saveCallback(nullptr),
      _valueDirty(false) {
    for (uint8_t i = 0; i < TM1637_MENU_MAX_SUBMENUS; ++i) {
        _subMenus[i] = nullptr;
    }
}

MenuObject::MenuObject(const String& name, uint8_t dot)
    : _name(nullptr),
      _ownedName(name),
      _dot(dot),
      _subMenuCount(0),
      _value(nullptr),
      _minValue(0),
      _maxValue(0),
      _step(1),
      _valueFormat("%4ld"),
      _valueWrap(false),
      _stopAtMinBeforeWrap(false),
      _stopAtMaxBeforeWrap(false),
      _wrapLockedMin(false),
      _wrapLockedMax(false),
      _wrapReadyMin(false),
      _wrapReadyMax(false),
      _storageKey(nullptr),
      _loadCallback(nullptr),
      _saveCallback(nullptr),
      _valueDirty(false) {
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

void MenuObject::bindValue(int32_t* value,
                           int32_t minValue,
                           int32_t maxValue,
                           int32_t step,
                           const char* format,
                           bool valueWrap,
                           bool pauseBeforeWrapAtMin,
                           bool pauseBeforeWrapAtMax) {
    _value = value;
    _minValue = minValue;
    _maxValue = maxValue;
    _step = (step == 0) ? 1 : step;
    if (_step < 0) {
        _step = -_step;
    }
    _valueFormat = format ? format : "%4ld";

    if (_minValue > _maxValue) {
        int32_t tmp = _minValue;
        _minValue = _maxValue;
        _maxValue = tmp;
    }

    // v2.0.2 patch: bindValue can now configure wrap and pause-before-wrap
    // in one line. The pause options are only meaningful when wrap is enabled.
    _valueWrap = valueWrap;
    _stopAtMinBeforeWrap = valueWrap && pauseBeforeWrapAtMin;
    _stopAtMaxBeforeWrap = valueWrap && pauseBeforeWrapAtMax;
    _wrapLockedMin = false;
    _wrapLockedMax = false;
    _wrapReadyMin = false;
    _wrapReadyMax = false;
    _valueDirty = false;

    if (_value) {
        *_value = clampValue(*_value);
    }
}

void MenuObject::unbindValue() {
    _value = nullptr;
}

bool MenuObject::isValueItem() const {
    return _value != nullptr;
}

bool MenuObject::setValue(int32_t value) {
    if (!_value) {
        return false;
    }

    int32_t clamped = clampValue(value);
    if (*_value == clamped) {
        return false;
    }

    *_value = clamped;
    _valueDirty = true;
    _wrapLockedMin = false;
    _wrapLockedMax = false;
    _wrapReadyMin = false;
    _wrapReadyMax = false;
    return true;
}

bool MenuObject::incrementValue(uint8_t steps) {
    if (!_value) {
        return false;
    }

    int32_t delta = _step * static_cast<int32_t>(steps == 0 ? 1 : steps);
    int32_t current = *_value;

    if (current >= _maxValue) {
        if (!_valueWrap) {
            return false;
        }
        if (_stopAtMaxBeforeWrap && !_wrapReadyMax) {
            _wrapLockedMax = true;
            return false;
        }
        *_value = _minValue;
        _valueDirty = true;
        _wrapLockedMin = false;
        _wrapLockedMax = false;
        _wrapReadyMin = false;
        _wrapReadyMax = false;
        return true;
    }

    int32_t next = current + delta;
    if (next > _maxValue) {
        next = _maxValue;
    }

    if (next == current) {
        return false;
    }

    *_value = next;
    _valueDirty = true;
    _wrapLockedMin = false;
    _wrapLockedMax = false;
    _wrapReadyMin = false;
    _wrapReadyMax = false;
    return true;
}

bool MenuObject::decrementValue(uint8_t steps) {
    if (!_value) {
        return false;
    }

    int32_t delta = _step * static_cast<int32_t>(steps == 0 ? 1 : steps);
    int32_t current = *_value;

    if (current <= _minValue) {
        if (!_valueWrap) {
            return false;
        }
        if (_stopAtMinBeforeWrap && !_wrapReadyMin) {
            _wrapLockedMin = true;
            return false;
        }
        *_value = _maxValue;
        _valueDirty = true;
        _wrapLockedMin = false;
        _wrapLockedMax = false;
        _wrapReadyMin = false;
        _wrapReadyMax = false;
        return true;
    }

    int32_t next = current - delta;
    if (next < _minValue) {
        next = _minValue;
    }

    if (next == current) {
        return false;
    }

    *_value = next;
    _valueDirty = true;
    _wrapLockedMin = false;
    _wrapLockedMax = false;
    _wrapReadyMin = false;
    _wrapReadyMax = false;
    return true;
}

int32_t MenuObject::getValue() const {
    return _value ? *_value : 0;
}

int32_t MenuObject::getMinValue() const {
    return _minValue;
}

int32_t MenuObject::getMaxValue() const {
    return _maxValue;
}

int32_t MenuObject::getStep() const {
    return _step;
}

const char* MenuObject::getValueFormat() const {
    return _valueFormat ? _valueFormat : "%4ld";
}

void MenuObject::setValueFormat(const char* format) {
    _valueFormat = format ? format : "%4ld";
}

void MenuObject::formatValue(char* buffer, size_t bufferSize) const {
    if (!buffer || bufferSize == 0) {
        return;
    }

    if (!_value) {
        buffer[0] = '\0';
        return;
    }

    snprintf(buffer, bufferSize, getValueFormat(), static_cast<long>(*_value));
}

void MenuObject::setValueWrap(bool enabled) {
    _valueWrap = enabled;
    _wrapLockedMin = false;
    _wrapLockedMax = false;
    _wrapReadyMin = false;
    _wrapReadyMax = false;
}

bool MenuObject::getValueWrap() const {
    return _valueWrap;
}

void MenuObject::configureValueStopBeforeWrap(bool stopAtMin, bool stopAtMax) {
    _stopAtMinBeforeWrap = stopAtMin;
    _stopAtMaxBeforeWrap = stopAtMax;
    _wrapLockedMin = false;
    _wrapLockedMax = false;
    _wrapReadyMin = false;
    _wrapReadyMax = false;
}

bool MenuObject::getStopAtMinBeforeWrap() const {
    return _stopAtMinBeforeWrap;
}

bool MenuObject::getStopAtMaxBeforeWrap() const {
    return _stopAtMaxBeforeWrap;
}

void MenuObject::clearValueWrapLock() {
    if (_wrapLockedMin) {
        _wrapReadyMin = true;
    }
    if (_wrapLockedMax) {
        _wrapReadyMax = true;
    }
    _wrapLockedMin = false;
    _wrapLockedMax = false;
}


void MenuObject::bindStorage(const char* key,
                             MenuValueLoadCallback loadCallback,
                             MenuValueSaveCallback saveCallback,
                             bool loadNow) {
    _storageKey = key;
    _loadCallback = loadCallback;
    _saveCallback = saveCallback;
    if (loadNow) {
        loadValueFromStorage();
    }
}

void MenuObject::unbindStorage() {
    _storageKey = nullptr;
    _loadCallback = nullptr;
    _saveCallback = nullptr;
}

bool MenuObject::loadValueFromStorage() {
    if (!_value || !_storageKey || !_loadCallback) {
        return false;
    }

    int32_t loaded = *_value;
    if (!_loadCallback(_storageKey, loaded)) {
        return false;
    }

    int32_t clamped = clampValue(loaded);
    bool changed = (*_value != clamped);
    *_value = clamped;
    _valueDirty = false;
    _wrapLockedMin = false;
    _wrapLockedMax = false;
    _wrapReadyMin = false;
    _wrapReadyMax = false;
    return changed;
}

bool MenuObject::saveValueToStorage(bool clearDirty) {
    if (!_value || !_storageKey || !_saveCallback) {
        return false;
    }

    // If the user supplied a load callback, check the stored value first. When
    // it already equals the current clamped value, skip the physical write to
    // extend EEPROM/NVS/flash lifetime and simply mark the value clean.
    if (_loadCallback) {
        int32_t stored = *_value;
        if (_loadCallback(_storageKey, stored) && clampValue(stored) == *_value) {
            if (clearDirty) {
                _valueDirty = false;
            }
            return false;
        }
    }

    if (!_saveCallback(_storageKey, *_value)) {
        return false;
    }

    if (clearDirty) {
        _valueDirty = false;
    }
    return true;
}

const char* MenuObject::getStorageKey() const {
    return _storageKey ? _storageKey : "";
}

bool MenuObject::hasStorageBinding() const {
    return _value != nullptr && _storageKey != nullptr && _saveCallback != nullptr;
}

bool MenuObject::isValueDirty() const {
    return _valueDirty;
}

void MenuObject::setValueDirty(bool dirty) {
    _valueDirty = dirty;
}

void MenuObject::markValueClean() {
    _valueDirty = false;
}

int32_t MenuObject::clampValue(int32_t value) const {
    if (value < _minValue) {
        return _minValue;
    }
    if (value > _maxValue) {
        return _maxValue;
    }
    return value;
}
