#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "Core/System.h"
using Status=SettingsPersistence::Status;
constexpr auto Delay=SettingsPersistence::RetryDelayMs;
struct MemoryStorage : SettingsStorage {
    uint8_t bytes[SettingsPersistence::RecordSize];
    unsigned writes=0;bool fail=false,available=true;
    MemoryStorage() {memset(bytes,0xff,sizeof(bytes));}
    bool Begin(size_t size) override {assert(size==sizeof(bytes));return available;}
    bool Read(uint8_t* p,size_t size) override {memcpy(p,bytes,size);return available;}
    bool Write(const uint8_t* p,size_t size) override {++writes;if(fail) return false;memcpy(bytes,p,size);return true;}
};
void UpdateCrc(MemoryStorage& memory) {
    auto* p=memory.bytes;uint32_t crc=0xffffffffu;
    const unsigned size=unsigned(p[6])|(unsigned(p[7])<<8);
    for(unsigned i=0;i<size-4;++i) {
        crc^=p[i];for(unsigned j=0;j<8;++j) crc=(crc>>1)^((crc&1)?0xedb88320u:0);
    }
    crc=~crc;for(unsigned i=0;i<4;++i) p[size-4+i]=crc>>(8*i);
}
int main() {
    MemoryStorage memory;SystemClass system;
    assert(!system.BeginPersistentSettings(memory));assert(system.GetSettingsStorageStatus()==Status::Defaults);
    system.ServicePersistentSettings(0);system.ServicePersistentSettings(Delay*2);
    assert(memory.writes==0); // untouched defaults never write on every boot
    system.BeginSettingsEdit();
    system.SetKeyClick(false);system.ServicePersistentSettings(0);
    system.SetKeyClick(true);system.ServicePersistentSettings(1);
    system.EndSettingsEdit();
    system.ServicePersistentSettings(Delay+1);assert(memory.writes==0 && !system.HasPendingSettings());
    system.SetVoltageRange(VoltageRange::Range30V);system.SetVoltageSourceValue(-12.5f);
    system.SetVoltageLimitValue(25);system.SetCurrentRange(CurrentRange::Range1A);
    system.SetCurrentSourceValue(-.5f);system.SetCurrentLimitValue(.75f);
    system.SetMeasureMode(MeasureMode::Power);system.SetSourceMode(SourceMode::Current);
    system.SetNplcProfile(5);system.SetOutputOffState(OutputOffState::ZHigh);
    system.SetKeyClick(false);system.SetBacklightPercent(70);system.SetDimmerMinutes(120);
    system.BeginSettingsEdit(); // live slider changes across many frames
    system.ServicePersistentSettings(100);assert(system.HasPendingSettings());
    system.ServicePersistentSettings(100+Delay*2);assert(memory.writes==0);
    system.SetBacklightPercent(80);system.ServicePersistentSettings(100+Delay*3);
    assert(memory.writes==0);
    system.EndSettingsEdit();assert(system.ServicePersistentSettings(100+Delay*3));
    assert(memory.writes==1 && !system.HasPendingSettings());
    assert(system.GetSettingsStorageStatus()==Status::Saved);
    SystemClass reboot;assert(reboot.BeginPersistentSettings(memory));
    assert(reboot.GetMeasureMode()==MeasureMode::Power && reboot.GetSourceMode()==SourceMode::Current);
    assert(reboot.GetVoltageRange()==VoltageRange::Range30V && reboot.GetCurrentRange()==CurrentRange::Range1A);
    assert(reboot.GetVoltageRangeMode()==RangeMode::Manual && reboot.GetCurrentRangeMode()==RangeMode::Manual);
    assert(reboot.GetVoltageSourceValue()==-25 && reboot.GetVoltageLimitValue()==25);
    assert(reboot.GetCurrentSourceValue()==-.75f && reboot.GetCurrentLimitValue()==.75f);
    assert(reboot.GetNplcProfile()==5 && reboot.GetOutputOffState()==OutputOffState::ZHigh);
    assert(!reboot.GetUserInterfaceSettings().keyClick && reboot.GetUserInterfaceSettings().backlightPercent==80);
    assert(reboot.GetUserInterfaceSettings().dimmerMinutes==120 && !reboot.GetOutputOn());
    reboot.ServicePersistentSettings(0);reboot.ServicePersistentSettings(Delay*5);assert(memory.writes==1);
    // Identical / rejected values, measurements, UI activity, buffer changes and
    // excluded runtime settings never trigger a write.
    reboot.SetVoltageSourceValue(-25);reboot.SetVoltageSourceValue(NAN);
    assert(!reboot.SetBacklightPercent(0));assert(!reboot.SetNplcProfile(255));
    reboot.SetKeyClick(false);reboot.SetSimulationEnabled(true);reboot.SetOutputOn(false);
    reboot.SetTriggerMode(TriggerMode::Manual);reboot.SetGraphStyle(GraphStyle::Points);
    reboot.LogEvent(EventCode::UndefinedHeader);reboot.SetErrorBeepEnabled(false);reboot.ClearEventLog();
    reboot.Buffer.AddSample(1,2,.1f);reboot.ClearMeasurementBuffer();reboot.RegisterUserActivity(10);
    reboot.ServicePersistentSettings(Delay*6);reboot.ServicePersistentSettings(Delay*8);assert(memory.writes==1);
    // Reverting before commit cancels the pending write.
    reboot.BeginSettingsEdit();
    reboot.SetKeyClick(true);reboot.ServicePersistentSettings(10);
    reboot.SetKeyClick(false);reboot.ServicePersistentSettings(20);
    reboot.EndSettingsEdit();assert(!reboot.HasPendingSettings());reboot.ServicePersistentSettings(Delay+20);assert(memory.writes==1);
    // Failed commit stays pending, retries are rate-limited, and reload gets the last good record.
    memory.fail=true;reboot.SetDimmerMinutes(0);reboot.ServicePersistentSettings(100+Delay);
    assert(memory.writes==2 && reboot.HasPendingSettings() && reboot.GetSettingsStorageStatus()==Status::Error);
    reboot.ServicePersistentSettings(101+Delay);assert(memory.writes==2);
    SystemClass beforeRetry;assert(beforeRetry.BeginPersistentSettings(memory));assert(beforeRetry.GetUserInterfaceSettings().dimmerMinutes==120);
    memory.fail=false;reboot.ServicePersistentSettings(100+2*Delay);assert(memory.writes==3 && !reboot.HasPendingSettings());
    // Accepted values commit on the very next service, without delay.
    reboot.SetKeyClick(true);const uint32_t start=0xfffffff0u;
    assert(reboot.ServicePersistentSettings(start));assert(memory.writes==4);
    reboot.ServicePersistentSettings(0x10);assert(memory.writes==4);
    // AUTO range selection is configuration; its resolved range is not.
    reboot.SetVoltageRangeMode(RangeMode::Auto);reboot.SetCurrentRangeMode(RangeMode::Auto);
    reboot.ServicePersistentSettings(0);reboot.ServicePersistentSettings(Delay);assert(memory.writes==5);
    reboot.SetVoltageRange(VoltageRange::Range5V);reboot.SetCurrentRange(CurrentRange::Range10uA);
    reboot.ServicePersistentSettings(Delay*2);reboot.ServicePersistentSettings(Delay*3);assert(memory.writes==5);
    SystemClass automatic;assert(automatic.BeginPersistentSettings(memory));
    assert(automatic.GetVoltageRangeMode()==RangeMode::Auto && automatic.GetCurrentRangeMode()==RangeMode::Auto);
    assert(automatic.GetVoltageRange()==VoltageRange::Range30V && automatic.GetCurrentRange()==CurrentRange::Range1A);
    // Resistance presets have coupled settings; restore the exact saved combination.
    reboot.SetResistanceRange(ResistanceRange::Range1kOhm);reboot.SetMeasureMode(MeasureMode::Resistance);
    reboot.ServicePersistentSettings(0);reboot.ServicePersistentSettings(Delay);
    SystemClass resistance;assert(resistance.BeginPersistentSettings(memory));
    assert(resistance.GetResistanceRange()==ResistanceRange::Range1kOhm && resistance.GetMeasureMode()==MeasureMode::Resistance);
    assert(resistance.GetVoltageSourceValue()==reboot.GetVoltageSourceValue());
    assert(resistance.GetCurrentLimitValue()==reboot.GetCurrentLimitValue());
    // Corrupt/unsupported records and semantically invalid values reject atomically.
    const MemoryStorage valid=memory;
    for(unsigned scenario=0;scenario<6;++scenario) {
        memory=valid;
        if(scenario==0) memory.bytes[24]^=1; // CRC mismatch
        if(scenario==1) {memory.bytes[4]=99;UpdateCrc(memory);} // version
        if(scenario==2) {memory.bytes[8]=255;UpdateCrc(memory);} // enum
        if(scenario==3) {memory.bytes[18]=0;UpdateCrc(memory);} // brightness
        if(scenario==4) {memory.bytes[24]=0;memory.bytes[25]=0;memory.bytes[26]=0xc0;memory.bytes[27]=0x7f;UpdateCrc(memory);} // NaN
        if(scenario==5) {memory.bytes[24]=0;memory.bytes[25]=0;memory.bytes[26]=0xfa;memory.bytes[27]=0x43;UpdateCrc(memory);} // 500 V
        SystemClass invalid;assert(!invalid.BeginPersistentSettings(memory));
        assert(invalid.GetSettingsStorageStatus()==Status::Defaults);
        assert(invalid.GetVoltageSourceValue()==0 && invalid.GetMeasureMode()==MeasureMode::Voltage);
        assert(invalid.GetUserInterfaceSettings().backlightPercent==UserInterfaceSettings().backlightPercent);
        unsigned writes=memory.writes;invalid.ServicePersistentSettings(Delay*10);assert(memory.writes==writes);
    }
    // Migrate distinct V1 source/limit slots using only the formerly active pair.
    for(unsigned mode=0;mode<2;++mode) {
        MemoryStorage legacy=valid;legacy.bytes[4]=1;legacy.bytes[6]=48;legacy.bytes[14]=mode;
        legacy.bytes[12]=static_cast<uint8_t>(CurrentRange::Range1A);
        const float oldValues[]={-4,12,-.02f,.03f};
        memcpy(legacy.bytes+24,oldValues,sizeof(oldValues));UpdateCrc(legacy);
        SystemClass migrated;assert(migrated.BeginPersistentSettings(legacy));
        assert(migrated.GetVoltageSetpoint()==(mode?12:-4));
        assert(migrated.GetCurrentSetpoint()==(mode?-.02f:.03f));
        const float v=migrated.GetVoltageSetpoint(),i=migrated.GetCurrentSetpoint();
        migrated.SetSourceMode(mode?SourceMode::Voltage:SourceMode::Current);
        const float switchedV=mode?copysignf(fabsf(v),i):v;
        const float switchedI=mode?i:copysignf(fabsf(i),v);
        assert(migrated.GetVoltageSetpoint()==switchedV && migrated.GetCurrentSetpoint()==switchedI);
        assert(migrated.ServicePersistentSettings(0));assert(legacy.bytes[4]==4);
        SystemClass loaded;assert(loaded.BeginPersistentSettings(legacy));
        assert(loaded.GetVoltageSetpoint()==switchedV && loaded.GetCurrentSetpoint()==switchedI);
        assert(!loaded.ServicePersistentSettings(1));
    }
    // Older saved limits beyond a manual current range become zero on load.
    MemoryStorage oversizedLimit=valid;
    oversizedLimit.bytes[11]=static_cast<uint8_t>(RangeMode::Manual);
    oversizedLimit.bytes[12]=static_cast<uint8_t>(CurrentRange::Range1mA);
    const float oldCurrent=0.1f;
    memcpy(oversizedLimit.bytes+32,&oldCurrent,sizeof(oldCurrent));UpdateCrc(oversizedLimit);
    SystemClass normalized;assert(normalized.BeginPersistentSettings(oversizedLimit));
    assert(normalized.GetCurrentRange()==CurrentRange::Range1mA);
    assert(normalized.GetCurrentLimitValue()==0);
    assert(normalized.HasPendingSettings());
    // Nested edits release only after the final end; retries survive millis wrap.
    MemoryStorage nestedStorage;SystemClass nested;nested.BeginPersistentSettings(nestedStorage);
    nested.BeginSettingsEdit();nested.BeginSettingsEdit();nested.SetKeyClick(false);
    nested.ServicePersistentSettings(0);nested.EndSettingsEdit();nested.ServicePersistentSettings(Delay*2);
    assert(nestedStorage.writes==0);nested.EndSettingsEdit();
    const uint32_t retryStart=0xfffffff0u;nestedStorage.fail=true;nested.ServicePersistentSettings(retryStart);
    assert(nestedStorage.writes==1);nestedStorage.fail=false;
    nested.ServicePersistentSettings(retryStart+Delay-1);assert(nestedStorage.writes==1);
    nested.ServicePersistentSettings(retryStart+Delay);assert(nestedStorage.writes==2 && !nested.HasPendingSettings());
    MemoryStorage unavailable;unavailable.available=false;SystemClass noStorage;
    assert(!noStorage.BeginPersistentSettings(unavailable));assert(noStorage.GetSettingsStorageStatus()==Status::Error);
    noStorage.SetKeyClick(false);noStorage.ServicePersistentSettings(Delay);assert(unavailable.writes==0);
    // V2 settings migrate without losing values; network defaults to DHCP.
    MemoryStorage v2=valid;v2.bytes[4]=2;v2.bytes[6]=48;UpdateCrc(v2);
    SystemClass migratedV2;assert(migratedV2.BeginPersistentSettings(v2));
    assert(migratedV2.GetNetworkSettings().dhcp);
    assert(migratedV2.GetVoltageSetpoint()==reboot.GetVoltageSetpoint());
    assert(migratedV2.ServicePersistentSettings(0) && v2.bytes[4]==4);
    // Legacy Standard had no relay semantics; migrate it to the new Z_HIGH default.
    MemoryStorage v3=valid;v3.bytes[4]=3;v3.bytes[15]=1;UpdateCrc(v3);
    SystemClass migratedV3;assert(migratedV3.BeginPersistentSettings(v3));
    assert(migratedV3.GetOutputOffState()==OutputOffState::ZHigh);
    assert(migratedV3.ServicePersistentSettings(0) && v3.bytes[4]==4);
    migratedV3.SetOutputOffState(OutputOffState::RelayOff);assert(migratedV3.ServicePersistentSettings(1));
    SystemClass relayReload;assert(relayReload.BeginPersistentSettings(v3));
    assert(relayReload.GetOutputOffState()==OutputOffState::RelayOff);
    MemoryStorage networkStorage;SystemClass network;network.BeginPersistentSettings(networkStorage);
    assert(network.GetNetworkSettings().dhcp);
    network.BeginNetworkEdit();network.SetNetworkDraftDhcp(false);
    assert(!network.ApplyNetworkSettings()); // missing IP
    assert(!network.SetNetworkDraftAddress(0,"256.1.1.1"));
    assert(!network.SetNetworkDraftAddress(0,"1.2.3"));
    assert(network.SetNetworkDraftAddress(0,"192.168.178.24"));
    assert(network.SetNetworkDraftAddress(1,"255.0.255.0"));assert(!network.ApplyNetworkSettings());
    assert(network.SetNetworkDraftAddress(1,"255.255.255.0"));
    assert(network.SetNetworkDraftAddress(2,"192.168.1.1"));assert(!network.ApplyNetworkSettings());
    assert(network.SetNetworkDraftAddress(2,"192.168.178.1"));
    network.ServicePersistentSettings(0);assert(networkStorage.writes==0); // draft never saved
    assert(network.ApplyNetworkSettings() && network.GetNetworkGeneration()==1);
    assert(network.ServicePersistentSettings(1));
    SystemClass networkBoot;assert(networkBoot.BeginPersistentSettings(networkStorage));
    assert(!networkBoot.GetNetworkSettings().dhcp && networkBoot.GetNetworkSettings().ip[3]==24);
    networkBoot.BeginNetworkEdit();networkBoot.SetNetworkDraftDhcp(true);
    assert(networkBoot.ApplyNetworkSettings() && networkBoot.ServicePersistentSettings(2));
    SystemClass dhcpBoot;assert(dhcpBoot.BeginPersistentSettings(networkStorage));
    assert(dhcpBoot.GetNetworkSettings().dhcp && dhcpBoot.GetNetworkSettings().ip[3]==24);
    puts("PASS: settings round trip, immediate commit, live edit deferral, no-op/rejected/transient changes, AUTO ranges, resistance presets, revert, retry, wrap, CRC/version/value validation, defaults");
}
