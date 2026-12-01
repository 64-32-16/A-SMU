#include "CommunicationPage.h"
#include "MenuPageStyle.h"
#include <stdio.h>

CommunicationPage::CommunicationPage(int16_t x,int16_t y,int16_t w,int16_t h)
    : Panel(x,y,w,h) {
    SetShowBackground(false);SetShowBorder(false);SetShowTitle(false);SetVisible(false);
    _back.SetText("MENU");_home.SetText("HOME");
    Button* buttons[]={&_back,&_home};
    for(auto* button:buttons) {
        button->SetFont(MenuPageStyle::TextFont);
        button->SetBackgroundColor(Theme::MainButtonBackground);
        button->SetTextColor(Theme::MainButtonText);AddChild(button);
    }
    MenuPageStyle::Navigation(_back,_home,x,y);
    _configure.SetText("Configure");_apply.SetText("Apply");
    Button* edits[]={&_configure,&_apply,&_fields[0],&_fields[1],&_fields[2],&_fields[3]};
    for(auto* button:edits) {
        button->SetFont(MenuPageStyle::TextFont);button->SetBackgroundColor(Theme::MainButtonBackground);
        button->SetTextColor(Theme::MainButtonText);AddChild(button);
    }
    AddChild(&_number);Layout();
}
void CommunicationPage::Layout() {
    const int x=GetX(),y=GetY();const bool modal=_number.IsVisible();
    _back.SetVisible(!modal);_home.SetVisible(!modal);
    _configure.SetVisible(!modal);_configure.SetText(_setup?"Cancel":"Configure");
    _configure.SetBounds(x+20,y+402,180,44);
    _apply.SetBounds(x+414,y+402,240,44);_apply.SetVisible(_setup && !modal);
    const auto& draft=_system->GetNetworkDraft();
    NetworkSettings::Format(draft.ip,_addresses[0],sizeof(_addresses[0]));
    NetworkSettings::Format(draft.mask,_addresses[1],sizeof(_addresses[1]));
    NetworkSettings::Format(draft.gateway,_addresses[2],sizeof(_addresses[2]));
    for(unsigned i=0;i<4;++i) {
        _fields[i].SetVisible(_setup && !modal);
        _fields[i].SetBounds(x+MenuPageStyle::ValueX,y+MenuPageStyle::RowY(i),MenuPageStyle::ValueWidth,MenuPageStyle::ValueHeight);
        _fields[i].SetText(i==0?(draft.dhcp?"DHCP":"Static IP"):_addresses[i-1]);
        _fields[i].SetEnabled(i==0 || !draft.dhcp);
    }
}
bool CommunicationPage::AcceptAddress(void* context,const char* text) {
    auto* page=static_cast<CommunicationPage*>(context);
    return page->_system->SetNetworkDraftAddress(page->_editingField,text);
}
void CommunicationPage::TouchStart(int16_t x,int16_t y) {
    if(!IsVisible() || !IsEnabled()) return;
    if(_number.IsVisible()) _number.TouchStart(x,y);else Panel::TouchStart(x,y);
}
void CommunicationPage::TouchMove(int16_t x,int16_t y) {
    if(!IsVisible() || !IsEnabled()) return;
    if(_number.IsVisible()) _number.TouchMove(x,y);else Panel::TouchMove(x,y);
}
void CommunicationPage::TouchEnd(int16_t x,int16_t y) {
    if(!IsVisible() || !IsEnabled()) return;
    if(_number.IsVisible()) {_number.TouchEnd(x,y);Layout();return;}
    const bool configure=_configure.IsPressed() && _configure.Contains(x,y);
    const bool apply=_apply.IsVisible() && _apply.IsPressed() && _apply.Contains(x,y);
    int field=-1;
    for(unsigned i=0;i<4;++i) if(_fields[i].IsVisible() && _fields[i].IsEnabled() && _fields[i].IsPressed() && _fields[i].Contains(x,y)) field=i;
    Panel::TouchEnd(x,y);
    if(configure) {
        _setup=!_setup;_invalid=false;
        if(_setup) _system->BeginNetworkEdit();
    } else if(apply) {
        _invalid=!_system->ApplyNetworkSettings();if(!_invalid) _setup=false;
    } else if(field==0) {_system->SetNetworkDraftDhcp(!_system->GetNetworkDraft().dhcp);_invalid=false;}
    else if(field>0) {
        _editingField=unsigned(field-1);
        const char* titles[]={"STATIC IP ADDRESS","SUBNET MASK","GATEWAY (0.0.0.0 = NONE)"};
        _number.OpenAddress(titles[_editingField],_addresses[_editingField],AcceptAddress,this);
    }
    Layout();
}
void CommunicationPage::Draw() {
    if(!IsVisible() || !_system) return;
    Layout();if(_number.IsVisible()) {_number.Draw();return;}
    const int x=GetX(),y=GetY();
    const auto& status=_system->GetCommunicationStatus();
    MenuPageStyle::Header("COMMUNICATION",x,y);
    MenuPageStyle::Navigation(_back,_home,x,y);
    if(_setup) {
        const char* labels[]={"Address mode","Static IP address","Subnet mask","Gateway"};
        for(unsigned i=0;i<4;++i) {
            GD.ColorRGB(Theme::SourceBlue);
            GD.cmd_text(x+MenuPageStyle::LabelX,y+MenuPageStyle::RowY(i),MenuPageStyle::TextFont,OPT_RIGHTX,labels[i]);
        }
        GD.ColorRGB(_invalid?0xff6060:Theme::ToolbarText);
        GD.cmd_text(x+20,y+455,MenuPageStyle::HintFont,0,_invalid?"Invalid IP / mask / gateway":"Apply saves and restarts LAN; SCPI disconnects.");
        Panel::Draw();return;
    }
    const char* labels[]={"Control","Ethernet","IP address","MAC address"};
    char port[32];snprintf(port,sizeof(port),"SCPI TCP port %u",unsigned(SystemClass::ScpiTcpPort));
    const char* values[]={_system->GetControlStatusText(),
        !status.initialized?"Not initialized":status.linkOn?"Link ON":"Link OFF",
        status.ip[0]?status.ip:"Not assigned",status.mac[0]?status.mac:"Not available"};
    const char* hints[]={"GUI remains available",_system->GetNetworkSettings().dhcp?"W5500 / DHCP":"W5500 / Static IP",port,"Ethernet interface"};
    for(unsigned i=0;i<4;++i) {
        GD.ColorRGB(Theme::SourceBlue);
        GD.cmd_text(x+MenuPageStyle::LabelX,y+MenuPageStyle::RowY(i),MenuPageStyle::TextFont,OPT_RIGHTX,labels[i]);
        GD.ColorRGB(Theme::ToolbarText);
        GD.cmd_text(x+MenuPageStyle::LabelX,y+MenuPageStyle::RowY(i)+31,MenuPageStyle::HintFont,OPT_RIGHTX,hints[i]);
        GD.cmd_text(x+MenuPageStyle::ValueX,y+MenuPageStyle::RowY(i),MenuPageStyle::TextFont,0,values[i]);
    }
    GD.ColorRGB(Theme::ToolbarText);
    GD.cmd_text(x+220,y+410,MenuPageStyle::HintFont,0,
        _system->GetSettingsStorageStatus()==SettingsPersistence::Status::Error?"Save failed; retry pending":
        status.clientConnected?"SCPI client connected":status.listening?"SCPI server listening":"SCPI server inactive");
    Panel::Draw();
}
