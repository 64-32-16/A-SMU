#pragma once
#include "../Core/Panel.h"
#include "../Controls/Button.h"
#include "../../Core/System.h"
#include "../Panels/NumericEntryDialog.h"

class CommunicationPage : public Panel {
public:
    CommunicationPage(int16_t x,int16_t y,int16_t w,int16_t h);
    void SetSystem(SystemClass* system) {_system=system;}
    void SetOnBack(ButtonClickHandler handler) {_back.SetOnClick(handler);}
    void SetOnHome(ButtonClickHandler handler) {_home.SetOnClick(handler);}
    void Open() {Panel::TouchEnd(-1,-1);_setup=false;_invalid=false;_number.Close();SetVisible(true);Layout();}
    void Draw() override;
    void TouchStart(int16_t x,int16_t y) override;
    void TouchMove(int16_t x,int16_t y) override;
    void TouchEnd(int16_t x,int16_t y) override;
private:
    void Layout();
    static bool AcceptAddress(void* context,const char* text);
    SystemClass* _system=&System;
    Button _back,_home;
    Button _configure,_apply,_fields[4];
    NumericEntryDialog _number;
    bool _setup=false,_invalid=false;
    unsigned _editingField=0;
    char _addresses[3][16]={};
};
