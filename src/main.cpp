#include <Arduino.h>
#include <W5500lwIP.h>
#include <hardware/watchdog.h>
#include <lwip/timeouts.h>

#include "Core/Beeper.h"
#include "Core/Hardware/EepromSettingsStorage.h"
#include "Core/Hardware/SharedSpiW5500.h"
#include "Core/Hardware/GpioInputPolicy.h"
#include "Core/System.h"
#include "Core/Scpi.h"
#include "Core/ScpiLine.h"
#include "Core/Hardware/SimulationAcquisition.h"
#include "UI/Core/Container.h"
#include "UI/Core/GDClass.h"
#include "UI/Core/Theme.h"
#include "UI/Pages/MainPage.h"
#include "UI/Pages/MenuPage.h"
#include "UI/Pages/TriggerPage.h"
#include "UI/Pages/SweepPage.h"
#include "UI/Pages/InfoPage.h"
#include "UI/Pages/CommunicationPage.h"
#include "UI/Pages/EventLogPage.h"
#include "UI/Pages/MeasureSettingsPage.h"
#include "UI/Pages/SourceSettingsPage.h"
#include "UI/Pages/SystemSettingsPage.h"
#include "UI/Core/WakeTouchGate.h"
#include "UI/Core/UiTiming.h"
#include "UI/Pages/SimulationPage.h"
#include "UI/Pages/GraphPage.h"
#include "UI/Pages/HistogramPage.h"
#include "UI/Pages/ReadingTablePage.h"
#include "UI/Panels/MeasureModePopup.h"
#include "UI/Panels/NumberPadPopup.h"
#include "UI/Panels/OutputOffStatePopup.h"
#include "UI/Panels/ResistanceRangePopup.h"
#include "UI/Panels/SourcePanel.h"
#include "UI/Panels/SourceModePopup.h"
#include "UI/Panels/SourceRangePopup.h"
#include "UI/Panels/XYGraphPopup.h"

constexpr uint32_t FRAME_TIME_MS = 33;
constexpr uint32_t TOUCH_TIME_MS = 10;
Hardware::SimulationAcquisition acquisition;
EepromSettingsStorage settingsStorage;
// Mainboard rev. 2026-11-30: W5500 CS GP22, shared SPI1.
// Use the core's packet polling until ETH_INT_N/GP8 is verified on this board.
LwipIntfDev<Hardware::SharedSpiW5500> ethernet(Hardware::EthernetCsPin, SPI1, -1);
// Set true only for the bounded register diagnostic without network startup.
constexpr bool W5500_DIAGNOSTIC_ONLY=false;
constexpr bool W5500_NETWORK_DIAGNOSTIC=false;
constexpr bool W5500_SERIAL_DIAGNOSTIC=false;
constexpr bool W5500_RUNTIME_WATCHDOG=true;
constexpr uint8_t W5500_RESET_PIN=Hardware::EthernetResetPin;
// GP28 -> RSTn wiring confirmed on the test board, 2026-12-01.
constexpr bool W5500_RESET_CONNECTED=true;
void ResetW5500IfConnected() {
    if(!W5500_RESET_CONNECTED) return;
    digitalWrite(W5500_RESET_PIN,LOW);
    pinMode(W5500_RESET_PIN,OUTPUT);
    Hardware::DisableOutputInputBuffer(W5500_RESET_PIN);
    delay(1); // RSTn active low, minimum pulse 500 us.
    digitalWrite(W5500_RESET_PIN,HIGH);
    delay(50); // Allow startup before any W5500 SPI access.
}
constexpr uint32_t W5500_BEGIN_WATCHDOG_MARKER=0x41534D55;
constexpr uint32_t W5500_RUNTIME_WATCHDOG_MARKER=0x41534D56;
constexpr uint8_t W5500_MAC_ADDRESS[6]={0x66,0x07,0xE3,0x4F,0x69,0x22};
bool ethernetDetected=false;
bool ethernetBeginTimedOut=false;
bool ethernetRuntimeTimedOut=false;
bool ethernetStaticConfigFailed=false;
bool ConfigureNetworkAddress() {
    const auto& settings=System.GetNetworkSettings();
    if(settings.dhcp) return ethernet.config(IPAddress(0,0,0,0));
    return ethernet.config(IPAddress(settings.ip),IPAddress(settings.gateway),
        IPAddress(settings.mask),IPAddress(settings.gateway),IPAddress(0,0,0,0));
}
bool ethernetAddressReported=false;
uint8_t ethernetVersion=0;
uint8_t ethernetSocketStatusBeforeReset=0;
uint8_t ethernetSocketStatusAfterReset=0;
uint8_t ethernetModeRegisterAfterReset=0;
uint8_t ethernetSocketMode=0;
uint8_t ethernetSocketStatus=0;
uint8_t ethernetSocketCommand=0xff;
bool ethernetSocketCommandComplete=false;
uint8_t ethernetHardwareMac[6]={};
uint8_t ethernetPhyStatus=0;
uint8_t ReadW5500CommonRegister(uint16_t address) {
    SPI1.beginTransaction(SPISettings(4000000, MSBFIRST, SPI_MODE0));
    digitalWrite(Hardware::EthernetCsPin, LOW);
    SPI1.transfer(address>>8);
    SPI1.transfer(address&0xff);
    SPI1.transfer(0x00); // Common register block, read, variable length
    const uint8_t value=SPI1.transfer(0);
    digitalWrite(Hardware::EthernetCsPin, HIGH);
    SPI1.endTransaction();
    return value;
}
void WriteW5500CommonRegister(uint16_t address, uint8_t value) {
    SPI1.beginTransaction(SPISettings(4000000, MSBFIRST, SPI_MODE0));
    digitalWrite(Hardware::EthernetCsPin, LOW);
    SPI1.transfer(address>>8);
    SPI1.transfer(address&0xff);
    SPI1.transfer(0x04); // Common register block, write, variable length
    SPI1.transfer(value);
    digitalWrite(Hardware::EthernetCsPin, HIGH);
    SPI1.endTransaction();
}
uint8_t ReadW5500SocketRegister(uint16_t address) {
    SPI1.beginTransaction(SPISettings(4000000, MSBFIRST, SPI_MODE0));
    digitalWrite(Hardware::EthernetCsPin, LOW);
    SPI1.transfer(address>>8);
    SPI1.transfer(address&0xff);
    SPI1.transfer(0x08); // Socket 0 register block, read, variable length
    const uint8_t value=SPI1.transfer(0);
    digitalWrite(Hardware::EthernetCsPin, HIGH);
    SPI1.endTransaction();
    return value;
}
void WriteW5500SocketRegister(uint16_t address, uint8_t value) {
    SPI1.beginTransaction(SPISettings(4000000, MSBFIRST, SPI_MODE0));
    digitalWrite(Hardware::EthernetCsPin, LOW);
    SPI1.transfer(address>>8);
    SPI1.transfer(address&0xff);
    SPI1.transfer(0x0c); // Socket 0 register block, write, variable length
    SPI1.transfer(value);
    digitalWrite(Hardware::EthernetCsPin, HIGH);
    SPI1.endTransaction();
}
WiFiServer scpiServer(SystemClass::ScpiTcpPort);
WiFiClient scpiClient;
Scpi scpi(System);
ScpiLine scpiLine(scpi);
char scpiReply[Scpi::ReplyCapacity]={};
size_t scpiReplyLength=0;

void ServiceScpiTcp() {
    if(!ethernetDetected || W5500_NETWORK_DIAGNOSTIC) return;
    if(!scpiClient || (!scpiClient.connected() && !scpiClient.available())) {
        if(scpiClient) scpiClient.stop(0);
        scpiClient=WiFiClient();scpiLine.Reset();scpiReplyLength=0;
        if(scpiServer.hasClient()) scpiClient=scpiServer.accept();
    } else if(scpiServer.hasClient()) {
        auto extra=scpiServer.accept();
        extra.stop(0); // one controller at a time
    }
    if(!scpiClient) return;
    // Do not read ahead while a query response awaits socket buffer space.
    if(scpiReplyLength) {
        if(scpiClient.availableForWrite()>=static_cast<int>(scpiReplyLength)) {
            scpiClient.write(reinterpret_cast<const uint8_t*>(scpiReply),scpiReplyLength);
            scpiReplyLength=0;
        }
        return;
    }
    for(unsigned n=0;n<64 && scpiClient.available();++n) {
        const int byte=scpiClient.read();
        if(byte<0) break;
        if(scpiLine.Feed(static_cast<char>(byte),scpiReply,sizeof(scpiReply))) {
            scpiReplyLength=strlen(scpiReply);
            break;
        }
    }
}
// Preserve Core 0's 8 KiB stack; Arduino-Pico allocates another 8 KiB for Core 1.
bool core1_separate_stack = true;

void setup1() {acquisition.WorkerReady();}
void loop1() {
    acquisition.RunOnce();
    // No Arduino delay/USB/EVE on Core 1. Bound simulation polling latency.
    busy_wait_us_32(50);
}
constexpr uint32_t SERIAL_WAIT_TIMEOUT_MS = 1000;
constexpr uint8_t BEEPER_PIN = Hardware::BeeperPin;

Container root(0, 0, 800, 480);
MainPage mainPage(0, 0, 800, 480);
TriggerPage triggerPage(0,0,800,480);
SweepPage sweepPage(0,0,800,480);
MenuPage menuPage(0, 0, 800, 480);
InfoPage infoPage(0,0,800,480);
CommunicationPage communicationPage(0,0,800,480);
EventLogPage eventLogPage(0,0,800,480);
SourceSettingsPage sourceSettingsPage(0,0,800,480);
MeasureSettingsPage measureSettingsPage(0,0,800,480);
SystemSettingsPage systemSettingsPage(0,0,800,480);
WakeTouchGate wakeTouch;
SimulationPage simulationPage(0,0,800,480);
GraphPage graphPage(0, 0, 800, 480);
HistogramPage histogramPage(0,0,800,480);
ReadingTablePage readingTablePage(0,0,800,480);
SourceRangePopup sourceRangePopup(0, 0, 800, 480);
SourceModePopup sourceModePopup(0, 0, 800, 480);
ResistanceRangePopup resistanceRangePopup(0, 0, 800, 480);
NumberPadPopup numberPadPopup(0, 0, 800, 480);
MeasureModePopup measureModePopup(0, 0, 800, 480);
OutputOffStatePopup outputOffStatePopup(0, 0, 800, 480);
XYGraphPopup xyGraphPopup(0, 0, 800, 480);

uint32_t lastFrameMs = 0;
uint32_t lastTouchMs = 0;
bool lastTouching = false;
int16_t lastTouchX = 0;
int16_t lastTouchY = 0;

void ApplyLayout()
{
    mainPage.SetBounds(0, 0, 800, 480);
    mainPage.UpdateLayout();
}

void UpdateCaptionFromMode()
{
    mainPage.GetMeasurePanel().SetCaption(nullptr);
}

void ShowMainPage()
{
    eventLogPage.SetVisible(false);
    communicationPage.SetVisible(false);
    sweepPage.SetVisible(false);
    triggerPage.SetVisible(false);
    sourceSettingsPage.SetVisible(false);
    infoPage.SetVisible(false);
    systemSettingsPage.SetVisible(false);
    measureSettingsPage.SetVisible(false);
    simulationPage.SetVisible(false);
    readingTablePage.SetVisible(false);
    histogramPage.SetVisible(false);
    graphPage.SetVisible(false);
    menuPage.SetVisible(false);
    mainPage.SetVisible(true);
    mainPage.GetSourcePanel().ShowSource();
}

void OpenMainPage(Button* sender)
{
    (void)sender;
    ShowMainPage();
}

void OpenMenu(Button* sender)
{
    if (sender == &mainPage.GetHeaderPanel().GetMenuButton())
    {
        mainPage.SetVisible(false);
        menuPage.Open();
    }
}

void OpenGraphPage(Button* sender)
{
    sourceSettingsPage.SetVisible(false);
    infoPage.SetVisible(false);
    systemSettingsPage.SetVisible(false);
    measureSettingsPage.SetVisible(false);
    simulationPage.SetVisible(false);
    readingTablePage.SetVisible(false);
    (void)sender;
    histogramPage.SetVisible(false);mainPage.SetVisible(false);menuPage.SetVisible(false);graphPage.Open();
}

void OpenIVGraphPage(Button* sender)
{
    OpenGraphPage(sender);graphPage.Open(true);
}

void BackFromGraph(Button* sender)
{
    (void)sender;
    graphPage.SetVisible(false);menuPage.Open();
}

void OpenHistogramPage(Button* sender)
{
    sourceSettingsPage.SetVisible(false);
    infoPage.SetVisible(false);
    systemSettingsPage.SetVisible(false);
    measureSettingsPage.SetVisible(false);
    simulationPage.SetVisible(false);
    readingTablePage.SetVisible(false);
    (void)sender;mainPage.SetVisible(false);graphPage.SetVisible(false);menuPage.SetVisible(false);histogramPage.Open();
}
void BackFromHistogram(Button* sender)
{
    (void)sender;histogramPage.SetVisible(false);menuPage.Open();
}

void OpenReadingTablePage(Button* sender)
{
    sourceSettingsPage.SetVisible(false);
    infoPage.SetVisible(false);
    systemSettingsPage.SetVisible(false);
    measureSettingsPage.SetVisible(false);
    simulationPage.SetVisible(false);
    (void)sender;mainPage.SetVisible(false);graphPage.SetVisible(false);histogramPage.SetVisible(false);
    menuPage.SetVisible(false);readingTablePage.Open();
}
void BackFromReadingTable(Button* sender)
{
    (void)sender;readingTablePage.SetVisible(false);menuPage.Open();
}

void OpenSourceSettingsPage(Button*) {
    ShowMainPage();mainPage.SetVisible(false);sourceSettingsPage.Open();
}
void BackFromSourceSettings(Button*) {sourceSettingsPage.SetVisible(false);menuPage.Open();}
void EditSourceSetting(SourceSettingsPage::Setting setting) {
    switch(setting) {
        case SourceSettingsPage::Setting::Function: sourceModePopup.Open();break;
        case SourceSettingsPage::Setting::Range: sourceRangePopup.OpenForMode(System.GetSourceMode());break;
        case SourceSettingsPage::Setting::Limit: numberPadPopup.Open(System.GetSourceMode(),NumberPadTargetType::LimitValue);break;
        case SourceSettingsPage::Setting::OutputOff: outputOffStatePopup.Open();break;
    }
}
void OpenSweepPage(Button*) {ShowMainPage();mainPage.SetVisible(false);sweepPage.Open();}
void BackFromSweep(Button*) {sweepPage.SetVisible(false);menuPage.Open();}
void OpenTriggerPage(Button*) {ShowMainPage();mainPage.SetVisible(false);triggerPage.Open();}
void BackFromTrigger(Button*) {triggerPage.SetVisible(false);menuPage.Open();}
void OpenInfoPage(Button*) {
    ShowMainPage();mainPage.SetVisible(false);infoPage.Open();
}
void BackFromInfo(Button*) {infoPage.SetVisible(false);menuPage.Open();}
void OpenCommunicationPage(Button*) {
    ShowMainPage();mainPage.SetVisible(false);communicationPage.Open();
}
void BackFromCommunication(Button*) {communicationPage.SetVisible(false);menuPage.Open();}
void OpenEventLogPage(Button*) {ShowMainPage();mainPage.SetVisible(false);eventLogPage.Open();}
void BackFromEventLog(Button*) {eventLogPage.SetVisible(false);menuPage.Open();}
void OpenSystemSettingsPage(Button*) {
    sourceSettingsPage.SetVisible(false);
    infoPage.SetVisible(false);
    mainPage.SetVisible(false);menuPage.SetVisible(false);graphPage.SetVisible(false);
    histogramPage.SetVisible(false);readingTablePage.SetVisible(false);simulationPage.SetVisible(false);
    measureSettingsPage.SetVisible(false);systemSettingsPage.Open();
}
void BackFromSystemSettings(Button*) {systemSettingsPage.SetVisible(false);menuPage.Open();}
void OpenMeasureSettingsPage(Button*) {
    sourceSettingsPage.SetVisible(false);
    infoPage.SetVisible(false);
    systemSettingsPage.SetVisible(false);
    mainPage.SetVisible(false);menuPage.SetVisible(false);graphPage.SetVisible(false);
    histogramPage.SetVisible(false);readingTablePage.SetVisible(false);simulationPage.SetVisible(false);
    measureSettingsPage.Open();
}
void BackFromMeasureSettings(Button*) {measureSettingsPage.SetVisible(false);menuPage.Open();}
void OpenSimulationPage(Button* sender) {
    sourceSettingsPage.SetVisible(false);
    infoPage.SetVisible(false);
    systemSettingsPage.SetVisible(false);
    measureSettingsPage.SetVisible(false);
    (void)sender;mainPage.SetVisible(false);menuPage.SetVisible(false);graphPage.SetVisible(false);
    histogramPage.SetVisible(false);readingTablePage.SetVisible(false);simulationPage.Open();
}
void BackFromSimulation(Button* sender) {(void)sender;simulationPage.SetVisible(false);menuPage.Open();}

void OpenMeasureModePopup(Button* sender)
{
    if (sender != &mainPage.GetMeasurePanel().GetFunctionButton())
    {
        return;
    }

    measureModePopup.Open();
}

void OnMeasureModePopupClosed(MeasureModePopup* sender, bool accepted)
{
    if (sender != &measureModePopup)
    {
        return;
    }

    if (accepted)
    {
        UpdateCaptionFromMode();
    }
}

void OpenMeasureSettingsRange(SourceMode mode) {sourceRangePopup.OpenForMode(mode);}

void OpenSourceRangePopup(Button* sender)
{
    if (sender == &mainPage.GetMeasurePanel().GetRangeButton())
    {
        if (System.GetMeasureMode() == MeasureMode::Voltage)
        {
            sourceRangePopup.OpenForMode(SourceMode::Voltage);
        }
        else if (System.GetMeasureMode() == MeasureMode::Current)
        {
            sourceRangePopup.OpenForMode(SourceMode::Current);
        }
        else if (System.GetMeasureMode() == MeasureMode::Resistance)
        {
            resistanceRangePopup.Open();
        }
        return;
    }

    const SourceMode mode = System.GetSourceMode();
    SourcePanel& sourcePanel = mainPage.GetSourcePanel();
    const bool isVoltageSender = (sender == &sourcePanel.GetVoltagePanel().GetRangeButton());
    const bool isCurrentSender = (sender == &sourcePanel.GetCurrentPanel().GetRangeButton());

    if ((mode == SourceMode::Voltage && isVoltageSender) ||
        (mode == SourceMode::Current && isCurrentSender))
    {
        sourceRangePopup.OpenForMode(mode);
    }
}

void OpenNumberPadPopup(Button* sender)
{
    const SourceMode mode = System.GetSourceMode();
    SourcePanel& sourcePanel = mainPage.GetSourcePanel();

    if (mode == SourceMode::Voltage)
    {
        if (sender == &sourcePanel.GetVoltagePanel().GetSourceButton())
        {
            numberPadPopup.Open(mode, NumberPadTargetType::SourceValue);
        }
        else if (sender == &sourcePanel.GetVoltagePanel().GetLimitButton())
        {
            numberPadPopup.Open(mode, NumberPadTargetType::LimitValue);
        }
        return;
    }

    if (sender == &sourcePanel.GetCurrentPanel().GetSourceButton())
    {
        numberPadPopup.Open(mode, NumberPadTargetType::SourceValue);
    }
    else if (sender == &sourcePanel.GetCurrentPanel().GetLimitButton())
    {
        numberPadPopup.Open(mode, NumberPadTargetType::LimitValue);
    }
}

void OpenSourceModePopup(Button* sender)
{
    SourcePanel& sourcePanel = mainPage.GetSourcePanel();
    if (sender != &sourcePanel.GetVoltagePanel().GetSourceModeButton() &&
        sender != &sourcePanel.GetCurrentPanel().GetSourceModeButton())
    {
        return;
    }

    sourceModePopup.Open();
}

void OpenOutputOffStatePopup(Button* sender)
{
    SourcePanel& sourcePanel = mainPage.GetSourcePanel();
    if (sender != &sourcePanel.GetMenuPanel().GetOutputOffStateButton())
    {
        return;
    }

    outputOffStatePopup.Open();
}

void OpenXYGraphPopup(Button* sender)
{
    SourcePanel& sourcePanel = mainPage.GetSourcePanel();
    if (sender != &sourcePanel.GetMenuPanel().GetGraphButton())
    {
        return;
    }

    xyGraphPopup.Open();
}

// Startup frames share GD and SPI arbitration with the normal UI.
void DrawBootFrame() {
    if(GD.EveStatus!=0) return;
    Hardware::EthernetBackgroundGuard networkGuard(ethernetDetected);
    GDClass::SpiAccess access;
    if(!GD.BeginFrame()) return;
    GD.ClearColorRGB(Theme::MainScreenBackground);GD.Clear();
    System.GetBootManager().Draw();GD.swap();
}

// Keep each completed result readable before moving to the next boot row.
// Short yields and SPI guards keep USB, Core 1 and the network watchdog alive.
void ShowBootResult(BootManager::Component item,BootManager::Result result) {
    System.ReportBootCheck(item,result);
    const uint32_t start=millis();
    uint32_t lastDraw=start;
    DrawBootFrame();
    do {
        if(ethernetDetected && W5500_RUNTIME_WATCHDOG) watchdog_update();
        {
            Hardware::EthernetBackgroundGuard networkGuard(ethernetDetected);
            if(ethernetDetected) ethernet.handlePackets();
        }
        System.Execute();
        const uint32_t now=millis();
        if(uint32_t(now-lastDraw)>=FRAME_TIME_MS) {DrawBootFrame();lastDraw=now;}
        delay(1);
    } while(uint32_t(millis()-start)<BootManager::CheckDisplayMs);
}

void setup()
{
    System.BeginBoot();
    System.Reset();
    Hardware::ConfigureUnusedInputBuffers();
    ethernetBeginTimedOut=watchdog_caused_reboot() &&
        watchdog_hw->scratch[0]==W5500_BEGIN_WATCHDOG_MARKER;
    ethernetRuntimeTimedOut=watchdog_caused_reboot() &&
        watchdog_hw->scratch[0]==W5500_RUNTIME_WATCHDOG_MARKER;
    watchdog_disable();
    watchdog_hw->scratch[0]=0;
    // Both SPI1 targets must be deselected before either peripheral initializes.
    // Set the output latch before changing direction to avoid an active-low pulse.
    digitalWrite(EVE_CS, HIGH);
    pinMode(EVE_CS, OUTPUT);
    Hardware::DisableOutputInputBuffer(EVE_CS);
    digitalWrite(Hardware::EthernetCsPin, HIGH);
    pinMode(Hardware::EthernetCsPin, OUTPUT);
    Hardware::DisableOutputInputBuffer(Hardware::EthernetCsPin);
    Serial.begin(115200);
    const uint32_t serialWaitStartMs = millis();
    while (!Serial && (millis() - serialWaitStartMs) < SERIAL_WAIT_TIMEOUT_MS) {}
    delay(200);

    Serial.println("A-SMU Arduino-Pico / UI Core 0 / simulation Core 1");
    ResetW5500IfConnected();
    if(W5500_SERIAL_DIAGNOSTIC) Serial.println(W5500_RESET_CONNECTED?
        "W5500 hardware reset on GP28 complete":
        "W5500 hardware reset disabled: GP28 wiring not confirmed");

    System.ReportBootCheck(BootManager::Component::Display,BootManager::Result::Running);
    GD.begin(0);
    GD.SetBacklightPercent(System.GetEffectiveBacklightPercent());
    ShowBootResult(BootManager::Component::Display,GD.EveStatus==0?BootManager::Result::Ok:BootManager::Result::Error);
    // These checks are not implemented yet; show that honestly, one row at a time.
    ShowBootResult(BootManager::Component::Interfaces,BootManager::Result::NotChecked);
    ShowBootResult(BootManager::Component::Temperature,BootManager::Result::NotChecked);
    ShowBootResult(BootManager::Component::Fan,BootManager::Result::NotChecked);

    Beeper.Begin(BEEPER_PIN, true);
    Beeper.SetClickAllowed([](){return System.GetUserInterfaceSettings().keyClick;});

    System.LogEvent(EventCode::Started);
    if(ethernetBeginTimedOut) System.LogEvent(EventCode::NetworkStartTimeout);
    if(ethernetRuntimeTimedOut) System.LogEvent(EventCode::NetworkRuntimeTimeout);
    System.ReportBootCheck(BootManager::Component::Storage,BootManager::Result::Running);
    DrawBootFrame();
    System.BeginPersistentSettings(settingsStorage);
    ShowBootResult(BootManager::Component::Storage,
        System.GetSettingsStorageStatus()==SettingsPersistence::Status::Error?BootManager::Result::Warning:BootManager::Result::Ok);
    if(System.GetSettingsStorageStatus()==SettingsPersistence::Status::Error) System.LogEvent(EventCode::SettingsFailed);
    Serial.println(System.GetSettingsStorageStatus()==SettingsPersistence::Status::Loaded?
        "Settings loaded from EEPROM":System.GetSettingsStorageStatus()==SettingsPersistence::Status::Error?
        "ERROR: settings storage unavailable":"Settings defaults (empty/invalid EEPROM)");
    GD.SetBacklightPercent(System.GetEffectiveBacklightPercent());
    System.SetSimulationEnabled(true);
    // Boot never energizes the output automatically, including simulation.
    System.SetOutputOn(false);
    mainPage.SetSystem(&System);
    sourceRangePopup.SetSystem(&System);
    sourceModePopup.SetSystem(&System);
    resistanceRangePopup.SetSystem(&System);
    numberPadPopup.SetSystem(&System);
    sweepPage.SetNumberPad(&numberPadPopup);
    measureModePopup.SetSystem(&System);
    graphPage.SetMeasureModePopup(&measureModePopup);
    outputOffStatePopup.SetSystem(&System);
    xyGraphPopup.SetSystem(&System);
    measureModePopup.SetOnClose(OnMeasureModePopupClosed);
    SourcePanel& sourcePanel = mainPage.GetSourcePanel();
    mainPage.GetHeaderPanel().GetMenuButton().SetOnClick(OpenMenu);
    menuPage.SetOnHome(OpenMainPage);
    menuPage.SetOnSourceSettings(OpenSourceSettingsPage);
    sourceSettingsPage.SetSystem(&System);
    sourceSettingsPage.SetOnBack(BackFromSourceSettings);
    sourceSettingsPage.SetOnHome(OpenMainPage);
    sourceSettingsPage.SetOnSetting(EditSourceSetting);
    menuPage.SetOnInfo(OpenInfoPage);
    menuPage.SetOnCommunication(OpenCommunicationPage);
    menuPage.SetOnEventLog(OpenEventLogPage);
    eventLogPage.SetSystem(&System);
    eventLogPage.SetOnBack(BackFromEventLog);
    eventLogPage.SetOnHome(OpenMainPage);
    communicationPage.SetSystem(&System);
    communicationPage.SetOnBack(BackFromCommunication);
    communicationPage.SetOnHome(OpenMainPage);
    infoPage.SetOnBack(BackFromInfo);
    infoPage.SetOnHome(OpenMainPage);
    menuPage.SetOnSimulation(OpenSimulationPage);
    menuPage.SetOnSystemSettings(OpenSystemSettingsPage);
    systemSettingsPage.SetSystem(&System);
    systemSettingsPage.SetOnBack(BackFromSystemSettings);
    systemSettingsPage.SetOnHome(OpenMainPage);
    menuPage.SetOnSweep(OpenSweepPage);sweepPage.SetOnBack(BackFromSweep);sweepPage.SetOnHome(OpenMainPage);
    menuPage.SetOnTrigger(OpenTriggerPage);
    triggerPage.SetOnSweep(OpenSweepPage);
    triggerPage.SetOnBack(BackFromTrigger);triggerPage.SetOnHome(OpenMainPage);
    menuPage.SetOnMeasureSettings(OpenMeasureSettingsPage);
    measureSettingsPage.SetSystem(&System);
    measureSettingsPage.SetOnRange(OpenMeasureSettingsRange);
    measureSettingsPage.SetOnBack(BackFromMeasureSettings);
    measureSettingsPage.SetOnHome(OpenMainPage);
    simulationPage.SetSystem(&System);
    simulationPage.SetOnBack(BackFromSimulation);
    simulationPage.SetOnHome(OpenMainPage);
    menuPage.SetOnGraph(OpenGraphPage);
    menuPage.SetOnIVGraph(OpenIVGraphPage);
    menuPage.SetOnHistogram(OpenHistogramPage);
    menuPage.SetOnReadingTable(OpenReadingTablePage);
    readingTablePage.SetSystem(&System);
    readingTablePage.SetOnBack(BackFromReadingTable);
    readingTablePage.SetOnHome(OpenMainPage);
    histogramPage.SetSystem(&System);
    histogramPage.SetOnBack(BackFromHistogram);
    histogramPage.SetOnHome(OpenMainPage);
    graphPage.SetSystem(&System);
    graphPage.SetOnBack(BackFromGraph);
    graphPage.SetOnHome(OpenMainPage);
    mainPage.GetMeasurePanel().GetRangeButton().SetOnClick(OpenSourceRangePopup);
    mainPage.GetMeasurePanel().GetFunctionButton().SetOnClick(OpenMeasureModePopup);
    sourcePanel.GetVoltagePanel().GetRangeButton().SetOnClick(OpenSourceRangePopup);
    sourcePanel.GetCurrentPanel().GetRangeButton().SetOnClick(OpenSourceRangePopup);
    sourcePanel.GetVoltagePanel().GetSourceModeButton().SetOnClick(OpenSourceModePopup);
    sourcePanel.GetCurrentPanel().GetSourceModeButton().SetOnClick(OpenSourceModePopup);
    sourcePanel.GetVoltagePanel().GetSourceButton().SetOnClick(OpenNumberPadPopup);
    sourcePanel.GetVoltagePanel().GetLimitButton().SetOnClick(OpenNumberPadPopup);
    sourcePanel.GetCurrentPanel().GetSourceButton().SetOnClick(OpenNumberPadPopup);
    sourcePanel.GetCurrentPanel().GetLimitButton().SetOnClick(OpenNumberPadPopup);
    sourcePanel.GetMenuPanel().GetOutputOffStateButton().SetOnClick(OpenOutputOffStatePopup);
    sourcePanel.GetMenuPanel().GetGraphButton().SetOnClick(OpenXYGraphPopup);
    UpdateCaptionFromMode();
    ShowMainPage();
    ApplyLayout();

    root.AddChild(&mainPage);
    root.AddChild(&menuPage);
    root.AddChild(&triggerPage);
    root.AddChild(&sweepPage);
    root.AddChild(&infoPage);
    root.AddChild(&communicationPage);
    root.AddChild(&eventLogPage);
    root.AddChild(&sourceSettingsPage);
    root.AddChild(&measureSettingsPage);
    root.AddChild(&systemSettingsPage);
    root.AddChild(&graphPage);
    root.AddChild(&histogramPage);
    root.AddChild(&readingTablePage);
    root.AddChild(&simulationPage);

    root.AddChild(&sourceRangePopup);
    root.AddChild(&sourceModePopup);
    root.AddChild(&numberPadPopup);
    root.AddChild(&outputOffStatePopup);
    root.AddChild(&xyGraphPopup);

    root.AddChild(&resistanceRangePopup);
    root.AddChild(&measureModePopup);

    System.ReportBootCheck(BootManager::Component::Acquisition,BootManager::Result::Running);
    DrawBootFrame();
    const uint32_t workerWaitStart=millis();
    bool workerStarted=false;
    do {
        workerStarted=acquisition.Start();
        if(!workerStarted) delay(1);
    } while(!workerStarted && millis()-workerWaitStart<500);
    if(workerStarted) {
        System.SetAcquisition(&acquisition);
        Serial.println("Core 1 acquisition ready");
    } else {
        Serial.println("ERROR: Core 1 not ready; synchronous simulation fallback");
        System.LogEvent(EventCode::AcquisitionFailed);
    }
    ShowBootResult(BootManager::Component::Acquisition,workerStarted?BootManager::Result::Ok:BootManager::Result::Error);
    System.ReportBootCheck(BootManager::Component::Network,BootManager::Result::Running);
    DrawBootFrame();
    // The display and W5500 have separate CS lines; both run on Core 0.
    ethernetVersion=ReadW5500CommonRegister(0x0039);
    if(W5500_SERIAL_DIAGNOSTIC) {
        Serial.print("W5500 VERSIONR: 0x");
        Serial.println(ethernetVersion, HEX); // expected 0x04
    }
    if(W5500_DIAGNOSTIC_ONLY) {
        // Mirror the driver's reset and socket OPEN sequence with a time limit.
        if(ethernetVersion==0x04) {
            ethernetSocketStatusBeforeReset=ReadW5500SocketRegister(3);
            WriteW5500CommonRegister(0,0x80); // MR_RST
            delay(2);
            ethernetModeRegisterAfterReset=ReadW5500CommonRegister(0);
            ethernetSocketStatusAfterReset=ReadW5500SocketRegister(3);
            WriteW5500SocketRegister(0,0x04); // Sn_MR_MACRAW
            WriteW5500SocketRegister(1,0x01); // Sn_CR_OPEN
            const uint32_t commandStart=millis();
            do {
                ethernetSocketCommand=ReadW5500SocketRegister(1);
                if(ethernetSocketCommand==0) {
                    ethernetSocketCommandComplete=true;
                    break;
                }
                delay(1);
            } while(millis()-commandStart<20);
            ethernetSocketMode=ReadW5500SocketRegister(0);
            ethernetSocketStatus=ReadW5500SocketRegister(3);
        }
        Serial.println("W5500 diagnostic only: lwIP init skipped; MAC/IP not assigned");
    } else {
        ethernet.setHostname("A-SMU");
        if(ethernetBeginTimedOut || ethernetRuntimeTimedOut) {
            Serial.println(ethernetBeginTimedOut?
                "W5500 lwIP begin timed out on previous boot; network skipped":
                "W5500 runtime timed out on previous boot; network skipped");
        } else {
            ethernetStaticConfigFailed=!ConfigureNetworkAddress();
            if(ethernetStaticConfigFailed) {
                Serial.println("W5500 static IP configuration failed; network skipped");
            } else {
                if(W5500_SERIAL_DIAGNOSTIC) {
                    Serial.println("W5500 lwIP begin");
                    Serial.flush();
                }
                watchdog_hw->scratch[0]=W5500_BEGIN_WATCHDOG_MARKER;
                watchdog_enable(2500,true);
                ethernetDetected=ethernet.begin(W5500_MAC_ADDRESS);
                watchdog_disable();
                watchdog_hw->scratch[0]=0;
                if(W5500_SERIAL_DIAGNOSTIC || !ethernetDetected)
                    Serial.println(ethernetDetected?"W5500 lwIP initialized":"W5500 lwIP initialization failed");
                if(ethernetDetected && W5500_RUNTIME_WATCHDOG) {
                    watchdog_hw->scratch[0]=W5500_RUNTIME_WATCHDOG_MARKER;
                    watchdog_enable(2500,true);
                }
            }
        }
        Hardware::EthernetBackgroundGuard networkGuard(ethernetDetected);
        if(ethernetVersion==0x04) {
            for(unsigned i=0;i<sizeof(ethernetHardwareMac);++i)
                ethernetHardwareMac[i]=ReadW5500CommonRegister(0x0009+i); // SHAR
            ethernetPhyStatus=ReadW5500CommonRegister(0x002e); // PHYCFGR
        }
        if(!ethernetDetected) {
            ethernetSocketMode=ReadW5500SocketRegister(0);
            ethernetSocketStatus=ReadW5500SocketRegister(3);
            if(W5500_SERIAL_DIAGNOSTIC) {
                Serial.print("W5500 Sn_MR: 0x");Serial.println(ethernetSocketMode,HEX);
                Serial.print("W5500 Sn_SR: 0x");Serial.println(ethernetSocketStatus,HEX);
            }
        }
        if(ethernetDetected) {
            if(!W5500_NETWORK_DIAGNOSTIC) {
                ethernet.setDefault();
                scpiServer.begin();
                if(W5500_SERIAL_DIAGNOSTIC) Serial.println("SCPI TCP listening on port 5025");
                System.LogEvent(EventCode::NetworkReady);
            }
        }
    }
    ShowBootResult(BootManager::Component::Network,ethernetDetected?BootManager::Result::Ok:BootManager::Result::Warning);
    // Every row has now been displayed for its minimum result duration.
    System.CompleteBoot(millis());
    DrawBootFrame();
    Serial.println("Setup done");
    if(!ethernetDetected && !W5500_DIAGNOSTIC_ONLY && !ethernetBeginTimedOut && !ethernetRuntimeTimedOut)
        System.LogEvent(EventCode::NetworkFailed);
}

void loop()
{
    if(ethernetDetected && W5500_RUNTIME_WATCHDOG) watchdog_update();
    Hardware::EthernetBackgroundGuard networkGuard(ethernetDetected);
    // Frequent async-context releases can postpone the core's timed poll.
    // Explicitly drain RX on Core 0; handlePackets limits each call to 9 frames.
    static uint32_t lastEthernetPoll=0;
    if(ethernetDetected && millis()-lastEthernetPoll>=20) {
        lastEthernetPoll=millis();
        ethernet.handlePackets();
        // Service DHCP retries and TCP timers even if the async timer is delayed.
        sys_check_timeouts();
    }
    if(!System.GetBootManager().IsScreenVisible(millis())) ServiceScpiTcp();
    const bool clientConnected=scpiClient && scpiClient.connected();
    if(clientConnected!=System.IsRemoteConnected())
        System.LogEvent(clientConnected?EventCode::ClientConnected:EventCode::ClientDisconnected);
    System.SetScpiClientConnected(clientConnected);
    if(System.ConsumeErrorBeep(millis())) Beeper.Error();
    static uint32_t lastCommunicationUpdate=0;
    if(millis()-lastCommunicationUpdate>=250) {
        lastCommunicationUpdate=millis();
        CommunicationStatus status=System.GetCommunicationStatus();
        status.initialized=ethernetDetected;
        status.linkOn=ethernetDetected && ethernet.linkStatus()==LinkON;
        if(status.linkOn!=System.GetCommunicationStatus().linkOn)
            System.LogEvent(status.linkOn?EventCode::LinkOn:EventCode::LinkOff);
        status.listening=ethernetDetected && !W5500_NETWORK_DIAGNOSTIC;
        const IPAddress ip=ethernetDetected?ethernet.localIP():IPAddress(0,0,0,0);
        if(ip!=IPAddress(0,0,0,0))
            snprintf(status.ip,sizeof(status.ip),"%u.%u.%u.%u",ip[0],ip[1],ip[2],ip[3]);
        else status.ip[0]=0;
        if(ethernetVersion==0x04)
            snprintf(status.mac,sizeof(status.mac),"%02X:%02X:%02X:%02X:%02X:%02X",
                ethernetHardwareMac[0],ethernetHardwareMac[1],ethernetHardwareMac[2],
                ethernetHardwareMac[3],ethernetHardwareMac[4],ethernetHardwareMac[5]);
        System.SetCommunicationStatus(status);
    }
    static uint32_t lastEthernetReport=0;
    if(W5500_SERIAL_DIAGNOSTIC && millis()-lastEthernetReport>=5000) {
        lastEthernetReport=millis();
        Serial.print("W5500 status: ");
        Serial.print(W5500_DIAGNOSTIC_ONLY?"DIAG":ethernetBeginTimedOut?"INIT TIMEOUT":ethernetRuntimeTimedOut?"RUNTIME TIMEOUT":ethernetStaticConfigFailed?"CONFIG FAIL":ethernetDetected?"INIT OK":"INIT FAIL");
        Serial.print(", control ");Serial.print(System.GetControlStatusText());
        Serial.print(", VERSIONR 0x");
        Serial.print(ethernetVersion, HEX);
        Serial.print(", IP ");
        Serial.print(ethernetDetected?ethernet.localIP():IPAddress(0,0,0,0));
        if(!ethernetDetected) {
            if(W5500_DIAGNOSTIC_ONLY) {
                Serial.print(", pre-reset SR 0x");
                Serial.print(ethernetSocketStatusBeforeReset,HEX);
                Serial.print(", post-reset MR 0x");
                Serial.print(ethernetModeRegisterAfterReset,HEX);
                Serial.print(", post-reset SR 0x");
                Serial.print(ethernetSocketStatusAfterReset,HEX);
                Serial.print(", Sn_CR 0x");
                Serial.print(ethernetSocketCommand,HEX);
            }
            Serial.print(", Sn_MR 0x");
            Serial.print(ethernetSocketMode,HEX);
            Serial.print(", Sn_SR 0x");
            Serial.print(ethernetSocketStatus,HEX);
            if(W5500_DIAGNOSTIC_ONLY) {
                Serial.print(", OPEN ");
                Serial.print(ethernetSocketCommandComplete && ethernetSocketMode==0x04 && ethernetSocketStatus==0x42?"OK":"FAIL");
                Serial.print(", MAC/IP unassigned");
            }
        }
        if(ethernetDetected) {
            char address[18];
            snprintf(address,sizeof(address),"%02X:%02X:%02X:%02X:%02X:%02X",
                ethernetHardwareMac[0],ethernetHardwareMac[1],ethernetHardwareMac[2],
                ethernetHardwareMac[3],ethernetHardwareMac[4],ethernetHardwareMac[5]);
            Serial.print(", chip MAC ");Serial.print(address);
            Serial.print(", link ");
            Serial.print(ethernet.linkStatus()==LinkON?"ON":"OFF");
            Serial.print(", polls ");Serial.print(ethernet.receivePolls);
            Serial.print(", RX ");Serial.print(ethernet.packetsReceived());
            Serial.print(", TX ");Serial.print(ethernet.packetsSent());
            const uint8_t rxHigh=ReadW5500SocketRegister(0x26);
            const uint8_t rxLow=ReadW5500SocketRegister(0x27);
            Serial.print(", queued RX bytes ");Serial.print((uint16_t(rxHigh)<<8)|rxLow);
            Serial.print(", Sn_IR 0x");Serial.print(ReadW5500SocketRegister(2),HEX);
        } else if(!W5500_DIAGNOSTIC_ONLY) {
            char address[18];
            snprintf(address,sizeof(address),"%02X:%02X:%02X:%02X:%02X:%02X",
                ethernetHardwareMac[0],ethernetHardwareMac[1],ethernetHardwareMac[2],
                ethernetHardwareMac[3],ethernetHardwareMac[4],ethernetHardwareMac[5]);
            Serial.print(", chip MAC ");Serial.print(address);
            Serial.print(", PHYCFGR 0x");Serial.print(ethernetPhyStatus,HEX);
        }
        Serial.println();
    }
    if(ethernetDetected && !ethernetAddressReported && ethernet.connected()) {
        if(W5500_SERIAL_DIAGNOSTIC) {
            Serial.print("W5500 IP: ");
            Serial.println(ethernet.localIP());
        }
        ethernetAddressReported=true;
        System.LogEvent(EventCode::IpAssigned);
    }
    UI_TIMING_REPORT();
    UI_TIMED(System, System.Execute());
    UpdateCaptionFromMode();

    const uint32_t now = millis();
    System.UpdateUserInterface(now);

    if (!System.GetBootManager().IsScreenVisible(now) && (now - lastTouchMs) >= TOUCH_TIME_MS)
    {
        lastTouchMs = now;
        UI_TOUCH_POLL();
        GDClass::SpiAccess displayAccess;
        UI_TIMED(Input, GD.get_inputs());
        UI_TIMED(Dispatch, {
        const bool anyTouch=GD.inputs.touching || GD.touches.count;
        const bool consumeWake=wakeTouch.Consume(anyTouch,System.IsBacklightDimmed());
        if(anyTouch) System.RegisterUserActivity(now);
        if(consumeWake) {
            if(lastTouching) root.TouchEnd(-1,-1);
            lastTouching=false;
        } else {

            // Only the topmost visible surface receives new gestures (never behind a modal).
            Control* touchSurface=nullptr;
            for(int i=root.GetChildCount()-1;i>=0;--i)
            {
                Control* child=root.GetChild(i);
                if(child->IsVisible() && child->IsEnabled()) {touchSurface=child;break;}
            }
            if(readingTablePage.HandleMultiTouch(GD.touches,touchSurface==&readingTablePage) ||
               histogramPage.HandleMultiTouch(GD.touches,touchSurface==&histogramPage) ||
               graphPage.HandleMultiTouch(GD.touches,touchSurface==&graphPage) ||
               mainPage.GetSourcePanel().HandleMultiTouch(GD.touches,touchSurface==&mainPage))
            {
                if(lastTouching) root.TouchEnd(-1,-1);
                lastTouching=false;
            }
            else
            {
                const bool touching = GD.inputs.touching;

                if (touching)
                {
                    lastTouchX = GD.inputs.x;
                    lastTouchY = GD.inputs.y;
                }

                if (touching && !lastTouching)
                {
                    root.TouchStart(lastTouchX, lastTouchY);
                }

                if (touching)
                {
                    root.TouchMove(lastTouchX, lastTouchY);
                }

                if (!touching && lastTouching)
                {
                    root.TouchEnd(lastTouchX, lastTouchY);
                }

                lastTouching = touching;

            }

        } // wake gestures never reach buttons or multi-touch handlers
        });
    } // independent touch cadence, also while waiting for a new measurement

    // Publish control changes before drawing; keep the history stable for the frame.
    UI_TIMED(System, System.Execute());
    // Persist after input dispatch and before drawing. Slider edits defer until release.
    // No acquisition mutex is held while EEPROM parks Core 1.
    // Flash commit disables interrupts, including the beeper timeout. Let the
    // current tone finish first; retry next loop without blocking or a save delay.
    bool settingsServiced=false;
    if(!Beeper.IsActive()) {
        settingsServiced=true;
        const auto previousStorageStatus=System.GetSettingsStorageStatus();
        if(System.ServicePersistentSettings(millis())) Serial.println("Settings saved to EEPROM");
        else if(System.GetSettingsStorageStatus()==SettingsPersistence::Status::Error &&
                previousStorageStatus!=SettingsPersistence::Status::Error) {
            Serial.println("ERROR: settings save failed; retry pending");
            System.LogEvent(EventCode::SettingsFailed);
        }
    }
    GD.SetBacklightPercent(System.GetEffectiveBacklightPercent());
    static uint32_t appliedNetworkGeneration=0;
    if(settingsServiced && appliedNetworkGeneration!=System.GetNetworkGeneration() && !System.HasPendingSettings() &&
       System.GetSettingsStorageStatus()!=SettingsPersistence::Status::Error &&
       System.GetSettingsStorageStatus()!=SettingsPersistence::Status::NotStarted) {
        // Settings are durable before disconnecting the active controller.
        appliedNetworkGeneration=System.GetNetworkGeneration();
        watchdog_hw->scratch[0]=W5500_BEGIN_WATCHDOG_MARKER;
        watchdog_enable(2500,true);
        scpiClient.stop(0);scpiClient=WiFiClient();scpiServer.end();
        scpiLine.Reset();scpiReplyLength=0;
        if(System.IsRemoteConnected()) System.LogEvent(EventCode::ClientDisconnected);
        System.SetScpiClientConnected(false);
        if(ethernetDetected) ethernet.end();
        ethernetDetected=false;ethernetAddressReported=false;
        ResetW5500IfConnected();
        ethernetStaticConfigFailed=!ConfigureNetworkAddress();
        if(!ethernetStaticConfigFailed) ethernetDetected=ethernet.begin(W5500_MAC_ADDRESS);
        if(ethernetDetected && !W5500_NETWORK_DIAGNOSTIC) {ethernet.setDefault();scpiServer.begin();}
        watchdog_disable();watchdog_hw->scratch[0]=0;
        if(ethernetDetected && W5500_RUNTIME_WATCHDOG) {
            watchdog_hw->scratch[0]=W5500_RUNTIME_WATCHDOG_MARKER;watchdog_enable(2500,true);
        }
        Serial.println(ethernetDetected?"Network settings applied":"Network restart failed");
        System.LogEvent(ethernetDetected?EventCode::NetworkApplied:EventCode::NetworkFailed);
        return; // Re-enter with a guard matching the new interface state.
    }
    if ((now - lastFrameMs) < FRAME_TIME_MS) return;
    bool frameReady;
    GDClass::SpiAccess displayAccess;
    UI_TIMED(Begin, frameReady = GD.BeginFrame());
    if (!frameReady) return;
    lastFrameMs=now;
    GD.cmd_romfont(1, 34);
    GD.cmd_romfont(2, 33);
    GD.ClearColorRGB(Theme::MainScreenBackground);
    GD.Clear();
    GD.VertexFormat(0);

    GD.ColorRGB(Theme::ScreenFrame);
    GD.LineWidth(16);
    GD.Begin(LINE_STRIP);
    GD.Vertex2f(1, 1);
    GD.Vertex2f(799, 1);
    GD.Vertex2f(799, 479);
    GD.Vertex2f(1, 479);
    GD.Vertex2f(1, 1);

    if(System.GetBootManager().IsScreenVisible(now)) System.GetBootManager().Draw();
    else UI_TIMED(Draw, root.Draw());

    UI_TIMED(Swap, GD.swap());

}
