#pragma once
#include "Scpi.h"
#include <string.h>

// Feed one byte at a time from TCP or a future USB transport. Never allocates.
class ScpiLine {
public:
    explicit ScpiLine(Scpi& scpi): _scpi(scpi) {}
    // True when a complete query response is available in reply.
    bool Feed(char byte,char* reply,size_t capacity) {
        if(byte=='\n') {
            if(_overflow) {_overflow=false;_length=0;return false;}
            if(_length && _line[_length-1]=='\r') --_length;
            _line[_length]=0;_length=0;
            return _scpi.Execute(_line,reply,capacity);
        }
        if(_overflow) return false;
        if(_length+1>=sizeof(_line)) {_scpi.InputOverflow();_overflow=true;_length=0;return false;}
        _line[_length++]=byte;return false;
    }
    void Reset() {_length=0;_overflow=false;}
private:
    Scpi& _scpi;
    char _line[Scpi::LineCapacity]={};
    size_t _length=0;
    bool _overflow=false;
};
