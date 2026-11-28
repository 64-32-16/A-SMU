#pragma once
#include "../SettingsPersistence.h"
#include <EEPROM.h>

// Core 0 only, outside acquisition mutexes. Arduino-Pico's commit parks Core 1
// while erasing/programming its reserved EEPROM flash sector.
class EepromSettingsStorage : public SettingsStorage {
public:
    bool Begin(size_t bytes) override {EEPROM.begin(bytes);return EEPROM.length()>=bytes;}
    bool Read(uint8_t* data,size_t bytes) override {
        if(EEPROM.length()<bytes) return false;
        for(size_t i=0;i<bytes;++i) data[i]=EEPROM.read(i);
        return true;
    }
    bool Write(const uint8_t* data,size_t bytes) override {
        if(EEPROM.length()<bytes) return false;
        for(size_t i=0;i<bytes;++i) EEPROM.write(i,data[i]);
        return EEPROM.commit();
    }
};
