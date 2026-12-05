#include "SettingsPersistence.h"
#include "System.h"
#include <string.h>
#include <math.h>
namespace {
constexpr uint32_t Magic=0x554D5341; // ASMU, little endian
constexpr uint16_t Version=4;
void Put16(uint8_t* p,uint16_t v) {p[0]=v;p[1]=v>>8;}
void Put32(uint8_t* p,uint32_t v) {for(unsigned i=0;i<4;++i) p[i]=v>>(8*i);}
uint16_t Get16(const uint8_t* p) {return uint16_t(p[0])|uint16_t(p[1])<<8;}
uint32_t Get32(const uint8_t* p) {uint32_t v=0;for(unsigned i=0;i<4;++i) v|=uint32_t(p[i])<<(8*i);return v;}
void PutFloat(uint8_t* p,float f) {uint32_t v;static_assert(sizeof(f)==sizeof(v),"32-bit float required");memcpy(&v,&f,4);Put32(p,v);}
float GetFloat(const uint8_t* p) {uint32_t v=Get32(p);float f;memcpy(&f,&v,4);return f;}
uint32_t Crc(const uint8_t* p,size_t size) {
    uint32_t crc=0xffffffffu;
    for(size_t i=0;i<size;++i) {
        crc^=p[i];for(unsigned b=0;b<8;++b) crc=(crc>>1)^((crc&1)?0xedb88320u:0);
    }
    return ~crc;
}
}
// Explicit wire format: no pointers, padding, native enum widths or runtime flags.
class SettingsCodec {
public:
    static void Encode(const SystemClass& s,uint8_t* p) {
        memset(p,0,SettingsPersistence::RecordSize);
        Put32(p,Magic);Put16(p+4,Version);Put16(p+6,SettingsPersistence::RecordSize);
        p[8]=static_cast<uint8_t>(s._measureMode);
        p[9]=static_cast<uint8_t>(s._voltageRangeMode);
        // AUTO's resolved hardware range is transient and must not wear flash.
        p[10]=s._voltageRangeMode==RangeMode::Auto?0:static_cast<uint8_t>(s._voltageRange);
        p[11]=static_cast<uint8_t>(s._currentRangeMode);
        p[12]=s._currentRangeMode==RangeMode::Auto?0:static_cast<uint8_t>(s._currentRange);
        p[13]=static_cast<uint8_t>(s._resistanceRange);p[14]=static_cast<uint8_t>(s._sourceMode);
        p[15]=static_cast<uint8_t>(s._outputOffState);p[16]=s._nplcProfile;
        p[17]=s._uiSettings.keyClick?1:0;p[18]=s._uiSettings.backlightPercent;
        Put16(p+20,s._uiSettings.dimmerMinutes);
        PutFloat(p+24,s._voltageSetpoint);PutFloat(p+32,s._currentSetpoint);
        p[44]=s._networkSettings.dhcp?1:0;
        memcpy(p+45,s._networkSettings.ip,4);memcpy(p+49,s._networkSettings.mask,4);
        memcpy(p+53,s._networkSettings.gateway,4);
        Put32(p+60,Crc(p,60));
    }
    static bool Decode(SystemClass& s,const uint8_t* p) {
        const uint16_t version=Get16(p+4);
        const unsigned size=version<=2?48:SettingsPersistence::RecordSize;
        if(Get32(p)!=Magic || version<1 || version>Version || Get16(p+6)!=size ||
           Get32(p+size-4)!=Crc(p,size-4)) return false;
        NetworkSettings network;
        if(version>=3) {
            if(p[44]>1 || p[57] || p[58] || p[59]) return false;
            network.dhcp=p[44]!=0;memcpy(network.ip,p+45,4);
            memcpy(network.mask,p+49,4);memcpy(network.gateway,p+53,4);
            if(!network.IsValid()) return false;
        }
        if(p[8]>static_cast<uint8_t>(MeasureMode::Power) || p[9]>static_cast<uint8_t>(RangeMode::Manual) ||
           p[10]>=SystemClass::VoltageRangeCount || p[11]>static_cast<uint8_t>(RangeMode::Manual) ||
           p[12]>=SystemClass::CurrentRangeCount || p[13]>static_cast<uint8_t>(ResistanceRange::Range100kOhm) ||
           p[14]>static_cast<uint8_t>(SourceMode::Current) || p[15]>static_cast<uint8_t>(OutputOffState::Zero) ||
           p[16]>=MeasurementTiming::Count || p[17]>1 ||
           p[18]<UserInterfaceSettings::MinBacklight || p[18]>UserInterfaceSettings::MaxBacklight ||
           Get16(p+20)>UserInterfaceSettings::MaxDimmerMinutes || p[19] || Get16(p+22) || Get32(p+40)) return false;
        const float vs=GetFloat(p+24),vl=GetFloat(p+28),cs=GetFloat(p+32),cl=GetFloat(p+36);
        const auto vr=static_cast<VoltageRange>(p[10]);const auto ir=static_cast<CurrentRange>(p[12]);
        const auto vm=static_cast<RangeMode>(p[9]);const auto im=static_cast<RangeMode>(p[11]);
        // Older records may contain an I_SET beyond a manual current range.
        // Validate physical limits first, then normalize that legacy state.
        const float vmax=s.GetVoltageRangeMax(SystemClass::GetVoltageRangeAt(SystemClass::VoltageRangeCount-1));
        const float imax=s.GetCurrentRangeMax(SystemClass::GetCurrentRangeAt(SystemClass::CurrentRangeCount-1));
        if(!isfinite(vs) || !isfinite(vl) || !isfinite(cs) || !isfinite(cl) ||
           fabsf(vs)>vmax || vl<0 || vl>vmax || fabsf(cs)>imax || cl<0 || cl>imax ||
           (version>=2 && (Get32(p+28) || Get32(p+36)))) return false;
        // Validate everything before applying anything. Do not invoke preset/range
        // setters here: their interactive side effects would overwrite saved values.
        s._networkSettings=network;s._networkDraft=network;
        s._measureMode=static_cast<MeasureMode>(p[8]);s._voltageRangeMode=vm;s._voltageRange=vr;
        s._currentRangeMode=im;s._currentRange=ir;s._resistanceRange=static_cast<ResistanceRange>(p[13]);
        s._sourceMode=static_cast<SourceMode>(p[14]);s._outputOffState=version<4 && p[15]==1?OutputOffState::ZHigh:static_cast<OutputOffState>(p[15]);
        s._nplcProfile=p[16];s._uiSettings.keyClick=p[17]!=0;s._uiSettings.backlightPercent=p[18];
        s._uiSettings.dimmerMinutes=Get16(p+20);
        // V1: retain the pair that was active in the saved source mode.
        const bool legacy=Get16(p+4)==1;
        s._voltageSetpoint=legacy && s._sourceMode==SourceMode::Current?vl:vs;
        s._currentSetpoint=legacy && s._sourceMode==SourceMode::Voltage?cl:cs;
        if(im==RangeMode::Manual && fabsf(s._currentSetpoint)>s.GetCurrentSourceMax())
            s._currentSetpoint=0.0f;
        s.RecalculateAutoVoltageRange();s.RecalculateAutoCurrentRange();s._hardwareDirty=true;
        return true;
    }
};
bool SettingsPersistence::Begin(SystemClass& system,SettingsStorage& storage) {
    _storage=&storage;_pending=false;_hasSaved=false;_retry=false;_editDepth=0;
    // Startup only: defaults are already established by System.Reset().
    if(!storage.Begin(RecordSize) || !storage.Read(_saved,RecordSize)) {_status=Status::Error;_storage=nullptr;return false;}
    _hasSaved=SettingsCodec::Decode(system,_saved);
    _status=_hasSaved?Status::Loaded:Status::Defaults;
    SettingsCodec::Encode(system,_observed);
    if(_hasSaved && memcmp(_saved,_observed,RecordSize)!=0) _pending=true; // migrate on next service
    if(!_hasSaved) memcpy(_saved,_observed,RecordSize); // defaults are the comparison baseline
    return _hasSaved;
}
bool SettingsPersistence::Service(const SystemClass& system,uint32_t now) {
    if(!_storage) return false;
    uint8_t current[RecordSize];SettingsCodec::Encode(system,current);
    if(memcmp(current,_observed,RecordSize)!=0) {
        memcpy(_observed,current,RecordSize);
        _pending=memcmp(current,_saved,RecordSize)!=0;
        _status=_pending?Status::Pending:_hasSaved?Status::Loaded:Status::Defaults;
    }
    if(!_pending || _editDepth ||
       (_retry && uint32_t(now-_lastAttempt)<RetryDelayMs)) return false;
    _lastAttempt=now;
    if(!_storage->Write(current,RecordSize)) {_status=Status::Error;_retry=true;return false;}
    memcpy(_saved,current,RecordSize);_hasSaved=true;_pending=false;_retry=false;_status=Status::Saved;return true;
}
