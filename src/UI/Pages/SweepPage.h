#pragma once
#include "../Core/Panel.h"
#include "../Controls/Button.h"
#include "../Panels/NumericEntryDialog.h"
#include "../Panels/NumberPadPopup.h"
#include "../../Core/System.h"
class SweepPage : public Panel {
public:
    SweepPage(int16_t x,int16_t y,int16_t w,int16_t h);
    void SetSystem(SystemClass* s) {_system=s?s:&System;}
    void SetOnBack(ButtonClickHandler h) {_buttons[0].SetOnClick(h);}
    void SetOnHome(ButtonClickHandler h) {_buttons[1].SetOnClick(h);}
    void SetNumberPad(NumberPadPopup* pad) {_numberPad=pad;}
    void Open();
    void Draw() override;
    void TouchStart(int16_t x,int16_t y) override;
    void TouchMove(int16_t x,int16_t y) override;
    void TouchEnd(int16_t x,int16_t y) override;
private:
    void Layout();
    void Action(unsigned id);
    static bool Accept(void*,double);
    SystemClass* _system=&System;
    Button _buttons[10];
    NumericEntryDialog _editor;
    NumberPadPopup* _numberPad=nullptr; // shared application-owned Home dialog
    char _captions[5][32]={};
    unsigned _field=0;
    bool _invalid=false;
};
