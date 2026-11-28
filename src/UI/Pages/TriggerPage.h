#pragma once
#include "../Core/Panel.h"
#include "../Controls/Button.h"
#include "../Panels/NumericEntryDialog.h"
#include "../../Core/System.h"
class TriggerPage : public Panel {
public:
    TriggerPage(int16_t x,int16_t y,int16_t w,int16_t h);
    void SetOnBack(ButtonClickHandler h) {_buttons[0].SetOnClick(h);}
    void SetOnHome(ButtonClickHandler h) {_buttons[1].SetOnClick(h);}
    void SetOnSweep(ButtonClickHandler h) {_buttons[9].SetOnClick(h);}
    void Open();
    void Draw() override;
    void TouchStart(int16_t x,int16_t y) override;
    void TouchMove(int16_t x,int16_t y) override;
    void TouchEnd(int16_t x,int16_t y) override;
private:
    void Layout();
    static bool AcceptInterval(void*,double);
    Button _buttons[10];
    NumericEntryDialog _editor;
    char _interval[32]={};
};
