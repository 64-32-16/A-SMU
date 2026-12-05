#include "SweepPage.h"
#include "MenuPageStyle.h"
#include "../Core/GDClass.h"
#include "../Core/Theme.h"
#include "../Core/DisplayFormat.h"
#include <stdio.h>
#include <math.h>
#include <float.h>
namespace {
void Text(int x,int y,const char* text,uint32_t color=Theme::ToolbarText,uint16_t options=0,int font=28) {
    GD.ColorRGB(color);GD.cmd_text(x,y,font,options,text);
}
}
SweepPage::SweepPage(int16_t x,int16_t y,int16_t w,int16_t h):Panel(x,y,w,h) {
    SetShowBackground(false);SetShowTitle(false);SetShowBorder(false);SetVisible(false);
    const char* labels[]={"MENU","HOME","Voltage","Current","","","","","","Start"};
    for(unsigned i=0;i<10;++i) {
        auto& b=_buttons[i];b.SetText(labels[i]);b.SetFont(28);
        b.SetBackgroundColor(Theme::MainButtonBackground);b.SetTextColor(Theme::MainButtonText);
        b.SetDisabledBackgroundColor(0x303030);b.SetDisabledTextColor(0x909090);AddChild(&b);
    }
    AddChild(&_editor);
}
void SweepPage::Open() {Panel::TouchEnd(-1,-1);_editor.Close();_invalid=false;SetVisible(true);Layout();}
void SweepPage::Layout() {
    for(auto& b:_buttons) b.SetVisible(!_editor.IsVisible());
    if(_editor.IsVisible()) return;
    MenuPageStyle::Navigation(_buttons[0],_buttons[1]);
    const auto& s=_system->GetSweepSettings();const bool running=_system->IsSweepRunning();
    _buttons[2].SetBounds(260,74,176,48);_buttons[3].SetBounds(448,74,176,48);
    for(unsigned i=2;i<=8;++i) _buttons[i].SetEnabled(!running);
    for(unsigned i=2;i<=3;++i) _buttons[i].SetBackgroundColor((i==2)==s.voltageMode?Theme::SourceBlue:Theme::MainButtonBackground);
    DisplayFormatState format;char value[24],unit[12];
    const auto sourceQuantity=s.voltageMode?DisplayQuantity::Voltage:DisplayQuantity::Current;
    DisplayFormat::FormatValue(sourceQuantity,s.start,format,true,value,sizeof(value),unit,sizeof(unit));
    snprintf(_captions[0],32,"%s%s",value,unit);
    format.Reset();
    DisplayFormat::FormatValue(sourceQuantity,s.end,format,true,value,sizeof(value),unit,sizeof(unit));
    snprintf(_captions[1],32,"%s%s",value,unit);
    snprintf(_captions[2],32,"%u",s.points);
    DisplayFormat::FormatDurationUs(s.settlingUs,_captions[3],sizeof(_captions[3]));
    format.Reset();
    DisplayFormat::FormatValue(s.voltageMode?DisplayQuantity::Current:DisplayQuantity::Voltage,
        s.voltageMode?_system->GetCurrentLimitValue():_system->GetVoltageLimitValue(),
        format,false,value,sizeof(value),unit,sizeof(unit));
    snprintf(_captions[4],32,"%s%s",value,unit);
    for(unsigned i=0;i<5;++i) _buttons[i+4].SetText(_captions[i]);
    _buttons[4].SetBounds(260,134,180,48);_buttons[5].SetBounds(570,134,214,48);
    for(unsigned i=6;i<=8;++i) _buttons[i].SetBounds(260,194+(i-6)*60,180,48);
    _buttons[9].SetBounds(594,402,190,54);_buttons[9].SetText(running?"Abort":"Start");
    _buttons[9].SetEnabled(running || _system->IsTriggerAvailable());
}
void SweepPage::Action(unsigned id) {
    if(id==9) {if(_system->IsSweepRunning()) _system->AbortSweep();else _invalid=!_system->StartSweep();}
    else if(id==2 || id==3) {
        auto s=_system->GetSweepSettings();const bool voltage=id==2;
        if(s.voltageMode!=voltage) {
            s.voltageMode=voltage;s.start=0;
            s.end=voltage?fminf(1,_system->GetVoltageSourceMax()):fminf(.01f,_system->GetCurrentSourceMax());
            _invalid=!_system->SetSweepSettings(s);
        }
    } else if(id==4 || id==5 || id==8) {
        if(_numberPad) _numberPad->Open(_system->GetSweepSettings().voltageMode?SourceMode::Voltage:SourceMode::Current,
            id==4?NumberPadTargetType::SweepStart:id==5?NumberPadTargetType::SweepEnd:NumberPadTargetType::SweepLimit);
    } else if(id==6 || id==7) {
        _field=id-4;const auto& s=_system->GetSweepSettings();char title[80];
        snprintf(title,sizeof(title),"SWEEP %s [%s]",_field==2?"POINTS":"SETTLING",_field==2?"count":"s");
        const double value=_field==2?s.points:s.settlingUs/1000000.0;
        _editor.Open(title,value,Accept,this);
    }
    Layout();
}
bool SweepPage::Accept(void* context,double value) {
    auto& page=*static_cast<SweepPage*>(context);if(!isfinite(value) || fabs(value)>FLT_MAX) return false;
    auto s=page._system->GetSweepSettings();
    if(page._field==2) {if(value<2 || value>BufferClass::Capacity || floor(value)!=value) return false;s.points=value;}
    else if(page._field==3) {if(value<0 || value>SweepSettings::MaxSettlingUs/1000000.0) return false;s.settlingUs=uint32_t(value*1000000.0+0.5);}
    else return false;
    const bool valid=page._system->SetSweepSettings(s);if(valid) page._invalid=false;return valid;
}
void SweepPage::TouchStart(int16_t x,int16_t y) {
    if(!IsVisible() || !IsEnabled()) return;
    if(_editor.IsVisible()) _editor.TouchStart(x,y);else Panel::TouchStart(x,y);
}
void SweepPage::TouchMove(int16_t x,int16_t y) {if(_editor.IsVisible()) _editor.TouchMove(x,y);else Panel::TouchMove(x,y);}
void SweepPage::TouchEnd(int16_t x,int16_t y) {
    if(!IsVisible() || !IsEnabled()) return;
    if(_editor.IsVisible()) {_editor.TouchEnd(x,y);Layout();return;}
    int id=-1;for(unsigned i=2;i<10;++i) if(_buttons[i].IsVisible() && _buttons[i].IsEnabled() && _buttons[i].IsPressed() && _buttons[i].Contains(x,y)) id=i;
    Panel::TouchEnd(x,y);if(id>=0) Action(id);
}
void SweepPage::Draw() {
    if(!IsVisible()) return;
    if(_editor.IsVisible()) {_editor.Draw();return;}
    Layout();MenuPageStyle::Header("SWEEP SETTINGS");
    const auto& s=_system->GetSweepSettings();const auto& p=_system->GetSweepProgress();
    const char* labels[]={"Source mode","Start","Points","Settling time",s.voltageMode?"Current limit":"Voltage limit"};
    for(unsigned i=0;i<5;++i) Text(240,84+i*60,labels[i],Theme::SourceBlue,OPT_RIGHTX);
    Text(554,144,"End",Theme::SourceBlue,OPT_RIGHTX);
    char text[128];snprintf(text,sizeof(text),"Step: %.5g %s",(s.end-s.start)/(s.points-1),s.voltageMode?"V":"A");Text(460,205,text,Theme::ToolbarText,0,26);
    snprintf(text,sizeof(text),"2..%u points, including endpoints",BufferClass::Capacity);Text(460,237,text,Theme::ToolbarText,0,26);
    snprintf(text,sizeof(text),"NPLC: %.3g",MeasurementTiming::Profiles[_system->GetNplcProfile()].nplc);Text(460,270,text,Theme::ToolbarText,0,26);
    Text(460,330,"Output OFF at end / abort",Theme::ToolbarText,0,26);
    const char* state=p.state==SweepState::Complete?"Complete":p.state==SweepState::Aborted?"Aborted":p.state==SweepState::Error?"Error":_system->GetAcquisitionStatusText();
    snprintf(text,sizeof(text),"%s | %u / %u | Set: %.5g %s",state,p.completed,s.points,p.setpoint,s.voltageMode?"V":"A");
    Text(20,380,_invalid?"Invalid settings / ranges or no backend":text,_invalid?Theme::ErrorRed:Theme::ToolbarText,0,26);
    const auto& m=_system->GetMeasurement();char u[24],i[24];
    if(m.HasValidVoltage()) snprintf(u,sizeof(u),"%.5g V",m.Voltage);else snprintf(u,sizeof(u),"---");
    if(m.HasValidCurrent()) snprintf(i,sizeof(i),"%.5g A",m.Current);else snprintf(i,sizeof(i),"---");
    snprintf(text,sizeof(text),"U: %s   I: %s",u,i);Text(20,424,text,Theme::ToolbarText,0,28);
    Panel::Draw();
}
