#pragma once
#include <stddef.h>
#include "System.h"

// Transport-independent, bounded SCPI V1 interpreter. One line per call.
class Scpi {
public:
    explicit Scpi(SystemClass& system): _system(system) {}
    static constexpr size_t LineCapacity=80;
    static constexpr size_t ReplyCapacity=96;
    // Returns true only for a query; reply always contains its terminating LF.
    bool Execute(const char* line,char* reply,size_t capacity);
    void InputOverflow() {Error(EventCode::DataOutOfRange);}
private:
    void Error(EventCode code);
    SystemClass& _system;
    EventCode _error=EventCode::None;
};
