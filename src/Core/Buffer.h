#ifndef _BUFFER_H_INCLUDED
#define _BUFFER_H_INCLUDED

#include <Arduino.h>

#include "Hardware/HardwareBackend.h"
using BufferSample = Hardware::Measurement;

// Non-owning chronological view. Valid only until the source buffer is modified.
// The worker writes only a transport queue. Main-loop publication and rendering
// remain sequential, so no history mutation occurs while a view is consumed.
class BufferView {
public:
    BufferView() = default;
    BufferView(const BufferSample* samples, uint16_t count)
        : _first(samples), _firstCount(samples?count:0), _count(samples?count:0) {}
    template<size_t N> BufferView(const BufferSample (&samples)[N])
        : BufferView(samples,static_cast<uint16_t>(N)) {}
    uint16_t Count() const {return _count;}
    bool SameStorage(const BufferView& other) const {
        return _first==other._first && _second==other._second &&
            _firstCount==other._firstCount && _count==other._count;
    }
    // Caller must keep index below Count(). No sample is copied.
    const BufferSample& operator[](uint16_t index) const {
        return index<_firstCount?_first[index]:_second[index-_firstCount];
    }
private:
    friend class BufferClass;
    const BufferSample* _first=nullptr;
    const BufferSample* _second=nullptr;
    uint16_t _firstCount=0, _count=0;
};

enum class BufferQuantity : uint8_t { Voltage, Current, Power, Resistance };

struct BufferStatistics
{
    uint16_t Count = 0;
    float Minimum = 0;
    float Maximum = 0;
    float Average = 0;
    float PeakToPeak = 0;
    // Population standard deviation of the valid samples currently retained.
    float StandardDeviation = 0;
};

class BufferClass
{
public:
    static const uint16_t Capacity = 1024;

    BufferClass();

    // A new sweep replaces points while retaining elapsed time; explicit CLEAR resets both.
    void Reset(bool preserveTimeOrigin=false);
    void AddSample(uint32_t timeMs, float voltage, float current);
    void AddSample(const BufferSample& sample);

    BufferStatistics GetStatistics(BufferQuantity quantity) const;
#ifdef ASMU_CACHE_TEST
    mutable unsigned statisticsScans=0;
#endif

    bool IsEmpty() const;
    uint16_t GetCount() const;
    uint16_t GetCapacity() const;
    // Stable reading indices and elapsed-time origin, retained across ring overwrite.
    uint64_t GetTotalSamples() const { return _totalSamples; }
    uint32_t GetStartTimeMs() const { return _startTimeMs; }
    uint32_t GetResetGeneration() const { return _resetGeneration; }

    BufferView View(uint16_t maxCount=Capacity) const;
    const BufferSample* GetLatest() const;
    uint16_t CopyLatest(BufferSample* dest, uint16_t maxCount) const;

    float GetVoltage() const;
    float GetCurrent() const;
    float GetPower() const;
    float GetResistance() const;
    bool HasValidResistance() const;
    float GetVoltageMin() const;
    float GetVoltageMax() const;
    float GetVoltageAverage() const;
    float GetVoltagePeakToPeak() const;
    float GetCurrentMin() const;
    float GetCurrentMax() const;
    float GetCurrentAverage() const;
    float GetCurrentPeakToPeak() const;

private:
#ifdef ASMU_CACHE_TEST
    friend struct CacheTestAccess;
#endif
    // Derived values only; every publication invalidates all quantities.
    mutable BufferStatistics _statistics[4] = {};
    mutable uint8_t _statisticsValid = 0;
    BufferSample _samples[Capacity];
    uint16_t _head;
    uint16_t _count;
    uint64_t _totalSamples=0;
    uint32_t _startTimeMs=0;
    bool _hasTimeOrigin=false;
    uint32_t _resetGeneration=0;
};

#endif
