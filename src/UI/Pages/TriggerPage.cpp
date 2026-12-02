#include "TriggerPage.h"
#include "MenuPageStyle.h"
#include "../Core/GDClass.h"
#include "../Core/DisplayFormat.h"
#include "../Core/Theme.h"
#include <stdio.h>
#include <math.h>
TriggerPage::TriggerPage(int16_t x,int16_t y,int16_t w,int16_t h):Panel(x,y,w,h) {
    SetShowBackground(false);SetShowTitle(false);SetShowBorder(false);SetVisible(false);
    const char* captions[]={"MENU","HOME","AUTO","MANUAL","TIMER","","Start","Trigger","SWEEP","Sweep settings"};
    for(unsigned i=0;i<10;++i) {
        auto& b=_buttons[i];b.SetText(captions[i]);b.SetFont(28);
        b.SetBackgroundColor(Theme::MainButtonBackground);b.SetTextColor(Theme::MainButtonText);
        b.SetDisabledBackgroundColor(0x303030);b.SetDisabledTextColor(0x909090);AddChild(&b);
    }
    AddChild(&_editor);
}
void TriggerPage::Open() {Panel::TouchEnd(-1,-1);_editor.Close();SetVisible(true);Layout();}
void TriggerPage::Layout() {
    for(auto& b:_buttons) b.SetVisible(!_editor.IsVisible());
    if(_editor.IsVisible()) return;
    MenuPageStyle::Navigation(_buttons[0],_buttons[1]);
    const auto& s=System.GetTriggerSettings();
    for(unsigned i=0;i<4;++i) {
        auto& b=_buttons[i<3?2+i:8];b.SetEnabled(true);b.SetBounds(260+i*132,74,124,54);
        b.SetBackgroundColor(static_cast<unsigned>(s.mode)==i?Theme::SourceBlue:Theme::MainButtonBackground);
    }
    _buttons[9].SetBounds(414,154,240,54);
    _buttons[9].SetVisible(s.mode==TriggerMode::Sweep);
    DisplayFormat::FormatDurationUs(s.intervalUs,_interval,sizeof(_interval));
    _buttons[5].SetText(_interval);_buttons[5].SetBounds(414,154,240,54);
    _buttons[5].SetVisible(s.mode==TriggerMode::Timer);
    _buttons[5].SetEnabled(s.mode==TriggerMode::Timer && !System.IsSweepRunning());
    _buttons[6].SetText("Start");
    _buttons[6].SetVisible(s.mode==TriggerMode::Timer);
    _buttons[6].SetBounds(414,234,240,54);
    _buttons[6].SetEnabled(s.mode==TriggerMode::Timer && !s.armed && System.IsTriggerAvailable() && !System.IsSweepRunning());
    _buttons[7].SetVisible(s.mode==TriggerMode::Manual);
    _buttons[7].SetBounds(414,154,240,54);
    _buttons[7].SetEnabled(s.mode==TriggerMode::Manual && System.IsTriggerAvailable() && !System.IsSweepRunning());
}
bool TriggerPage::AcceptInterval(void*,double value) {
    if(!isfinite(value) || value<0 || value>TriggerSettings::MaxIntervalUs/1000000.0) return false;
    return System.SetTriggerIntervalUs(static_cast<uint32_t>(value*1000000.0+0.5));
}
void TriggerPage::TouchStart(int16_t x,int16_t y) {
    if(!IsVisible() || !IsEnabled()) return;
    if(_editor.IsVisible()) _editor.TouchStart(x,y);else Panel::TouchStart(x,y);
}
void TriggerPage::TouchMove(int16_t x,int16_t y) {
    if(_editor.IsVisible()) _editor.TouchMove(x,y);else Panel::TouchMove(x,y);
}
void TriggerPage::TouchEnd(int16_t x,int16_t y) {
    if(!IsVisible() || !IsEnabled()) return;
    if(_editor.IsVisible()) {_editor.TouchEnd(x,y);Layout();return;}
    int id=-1;
    for(unsigned i=2;i<10;++i) if(_buttons[i].IsVisible() && _buttons[i].IsEnabled() && _buttons[i].IsPressed() && _buttons[i].Contains(x,y)) id=i;
    Panel::TouchEnd(x,y);
    if(id>=2 && id<=4) System.SetTriggerMode(static_cast<TriggerMode>(id-2));
    else if(id==8) System.SetTriggerMode(TriggerMode::Sweep);
    else if(id==5) _editor.Open("TIMER INTERVAL [s]",System.GetTriggerSettings().intervalUs/1000000.0,AcceptInterval,this);
    else if(id==6) System.StartTrigger();
    else if(id==7) System.TriggerMeasurement();
    Layout();
}
void TriggerPage::Draw() {
    if(!IsVisible()) return;
    if(_editor.IsVisible()) {_editor.Draw();return;}
    Layout();MenuPageStyle::Header("MEASURE TRIGGER");
    const auto& s=System.GetTriggerSettings();
    auto field=[](unsigned row,const char* label,const char* hint) {
        GD.ColorRGB(Theme::SourceBlue);
        GD.cmd_text(MenuPageStyle::LabelX,MenuPageStyle::RowY(row),28,OPT_RIGHTX,label);
        GD.ColorRGB(Theme::ToolbarText);
        GD.cmd_text(MenuPageStyle::LabelX,MenuPageStyle::RowY(row)+31,26,OPT_RIGHTX,hint);
    };
    GD.ColorRGB(Theme::SourceBlue);GD.cmd_text(240,MenuPageStyle::RowY(0),28,OPT_RIGHTX,"Trigger mode");
    char text[100];
    if(s.mode==TriggerMode::Timer) {
        field(1,"Timer interval","Start-to-start period");
        field(2,"Acquisition",s.armed?"Timer running":"First measurement immediately");
        snprintf(text,sizeof(text),"%s | Minimum: %.6g s | Maximum: %.0f s",
            s.armed?"RUNNING":"STOPPED",
            MeasurementTiming::PairTimeUs(System.GetNplcProfile())/1000000.0,
            TriggerSettings::MaxIntervalUs/1000000.0);
    } else if(s.mode==TriggerMode::Manual) {
        field(1,"Single measurement","One complete U/I pair");
        snprintf(text,sizeof(text),"%s",System.IsTriggerAvailable()?"Waiting for trigger":"No hardware");
    } else if(s.mode==TriggerMode::Sweep) {
        field(1,"Sweep","Start / Abort in settings");
        snprintf(text,sizeof(text),"%s | Select AUTO to resume continuous acquisition",System.GetAcquisitionStatusText());
    } else snprintf(text,sizeof(text),"Continuous acquisition");
    GD.ColorRGB(Theme::ToolbarText);GD.cmd_text(400,405,26,OPT_CENTERX,text);
    Panel::Draw();
}
