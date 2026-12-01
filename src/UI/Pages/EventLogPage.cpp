#include "EventLogPage.h"
#include "MenuPageStyle.h"
#include <stdio.h>

namespace {
constexpr int TableX=12,TableY=112,RowHeight=Theme::TableRowHeight;
constexpr uint8_t TableFont=Theme::FontTable;
const int16_t Columns[]={0,148,220,322,768};
}

EventLogPage::EventLogPage(int16_t x,int16_t y,int16_t w,int16_t h):Panel(x,y,w,h) {
    SetShowBackground(false);SetShowBorder(false);SetShowTitle(false);SetVisible(false);
    const char* labels[]={"MENU","HOME","Clear","Newer","Older","Error beep ON"};
    for(unsigned i=0;i<6;++i) {
        auto& button=_buttons[i];button.SetText(labels[i]);button.SetFont(MenuPageStyle::TextFont);
        button.SetBackgroundColor(Theme::MainButtonBackground);button.SetTextColor(Theme::MainButtonText);
        button.SetDisabledBackgroundColor(0x303030);button.SetDisabledTextColor(0x808080);AddChild(&button);
    }
    Layout();
}
void EventLogPage::Layout() {
    const int x=GetX(),y=GetY();
    const unsigned count=_system->GetEventLog().Count(),last=count?(count-1)/Rows:0;
    if(_page>last) _page=last;
    MenuPageStyle::Navigation(_buttons[0],_buttons[1],x,y);
    _buttons[2].SetBounds(x+452,y+8,120,40);_buttons[2].SetEnabled(count!=0);
    _buttons[3].SetBounds(x+20,y+420,120,44);_buttons[3].SetEnabled(_page>0);
    _buttons[4].SetBounds(x+152,y+420,120,44);_buttons[4].SetEnabled(_page<last);
    _buttons[5].SetBounds(x+530,y+420,250,44);
    _buttons[5].SetText(_system->IsErrorBeepEnabled()?"Error beep ON":"Error beep OFF");
}
void EventLogPage::TouchEnd(int16_t x,int16_t y) {
    if(!IsVisible() || !IsEnabled()) return;
    int action=-1;
    for(unsigned i=2;i<6;++i) if(_buttons[i].IsEnabled() && _buttons[i].IsPressed() && _buttons[i].Contains(x,y)) action=i;
    Panel::TouchEnd(x,y);
    if(action==2) {_system->ClearEventLog();_page=0;}
    else if(action==3 && _page) --_page;
    else if(action==4) ++_page;
    else if(action==5) _system->SetErrorBeepEnabled(!_system->IsErrorBeepEnabled());
    Layout();
}
void EventLogPage::Draw() {
    if(!IsVisible()) return;
    Layout();const int x=GetX(),y=GetY();const auto& log=_system->GetEventLog();
    MenuPageStyle::Header("EVENT LOG",x,y);
    const char* headers[]={"Uptime","Code","Type","Message (newest first)"};
    GD.ColorRGB(Theme::ListHeaderText);
    for(unsigned i=0;i<4;++i)
        GD.cmd_text(x+TableX+Columns[i]+6,y+76,TableFont,0,headers[i]);
    GD.DrawTableGrid(x+TableX,y+TableY,RowHeight,Rows,Columns,4,0x505050);
    for(unsigned row=0;row<Rows;++row) {
        const auto* entry=log.Newest(_page*Rows+row);if(!entry) break;
        const auto definition=GetEventDefinition(entry->code);char text[24];
        const unsigned long seconds=entry->seconds;
        GD.ColorRGB(Theme::ToolbarText);
        snprintf(text,sizeof(text),"%02lu:%02lu:%02lu",seconds/3600,(seconds/60)%60,seconds%60);
        const int centerY=y+TableY+row*RowHeight+RowHeight/2;
        GD.cmd_text(x+TableX+Columns[1]-6,centerY,TableFont,OPT_RIGHTX|OPT_CENTERY,text);
        snprintf(text,sizeof(text),"%d",int(entry->code));
        GD.cmd_text(x+TableX+Columns[2]-6,centerY,TableFont,OPT_RIGHTX|OPT_CENTERY,text);
        GD.ColorRGB(definition.severity==EventSeverity::Error?0xff6060:
            definition.severity==EventSeverity::Warning?Theme::FocusYellow:Theme::ToolbarText);
        GD.cmd_text(x+TableX+Columns[2]+6,centerY,TableFont,OPT_CENTERY,
            definition.severity==EventSeverity::Error?"ERROR":definition.severity==EventSeverity::Warning?"WARN":"INFO");
        GD.cmd_text(x+TableX+Columns[3]+6,centerY,TableFont,OPT_CENTERY,definition.text);
    }
    GD.ColorRGB(Theme::ToolbarText);char status[40];
    if(!log.Count()) GD.cmd_text(x+400,y+TableY+Rows*RowHeight/2,TableFont,OPT_CENTER,"No events");
    const unsigned pages=log.Count()?unsigned((log.Count()-1)/Rows+1):1;
    const int height=Rows*RowHeight;
    GD.DrawSolidRoundedRect(x+787,y+TableY,5,height,0,0x303030);
    const int thumb=height/int(pages);
    const int top=pages>1?int(_page)*(height-thumb)/int(pages-1):0;
    GD.DrawSolidRoundedRect(x+787,y+TableY+top,5,thumb,0,Theme::TabActive);
    snprintf(status,sizeof(status),"%u/%u  |  %u/%u",unsigned(log.Count()),unsigned(EventLog::Capacity),
        _page+1,pages);
    GD.cmd_text(x+292,y+433,TableFont,0,status);
    Panel::Draw();
}
