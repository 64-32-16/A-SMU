#pragma once
#include "../Core/Panel.h"
#include "../Controls/Button.h"
#include "../../Core/System.h"

class EventLogPage : public Panel {
public:
    static constexpr unsigned Rows=8;
    EventLogPage(int16_t x,int16_t y,int16_t w,int16_t h);
    void SetSystem(SystemClass* system) {_system=system?system:&System;}
    void SetOnBack(ButtonClickHandler handler) {_buttons[0].SetOnClick(handler);}
    void SetOnHome(ButtonClickHandler handler) {_buttons[1].SetOnClick(handler);}
    void Open() {Panel::TouchEnd(-1,-1);_page=0;SetVisible(true);Layout();}
    void Draw() override;
    void TouchEnd(int16_t x,int16_t y) override;
private:
    void Layout();
    SystemClass* _system=&System;
    Button _buttons[6]; // MENU, HOME, Clear, Newer, Older, Error beep
    unsigned _page=0;
};
