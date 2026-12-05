#include "../Core/BootManager.h"
#include "Core/GDClass.h"
#include "Core/Theme.h"
#include "Pages/MenuPageStyle.h"
#include <stdio.h>

namespace {
// Use built-in font handles only: startup also draws before the main loop
// maps extended ROM fonts. All ordinary text follows HOME's font 28.
void Text(int x,int y,const char* text,uint32_t color,int font=Theme::FontLabel,uint16_t options=OPT_CENTERY) {
    GD.ColorRGB(color);GD.cmd_text(x,y,font,options,text);
}
}
void BootManager::Draw() const {
    GD.SaveContext();GD.VertexFormat(0);
    GD.DrawSolidRoundedRect(0,0,800,480,0,Theme::MainScreenBackground);
    MenuPageStyle::TitleFrame();
    Text(20,30,"SYSTEMSTART",Theme::ToolbarText);
    Text(780,30,"OUTPUT OFF",Theme::ToolbarText,Theme::FontHeader,OPT_RIGHTX|OPT_CENTERY);
    Text(20,86,"A-SMU",Theme::MeasureValue,31);
    Text(780,86,"Source Measure Unit",Theme::SourceValue,Theme::FontLabel,OPT_RIGHTX|OPT_CENTERY);
    Text(20,128,"STARTPRUEFUNG",Theme::MeasureLabel);
    Text(780,128,"SIMULATION",Theme::ListHeaderText,Theme::FontLabel,OPT_RIGHTX|OPT_CENTERY);
    GD.DrawSolidRoundedRect(20,146,760,2,0,Theme::PanelBorder);

    static const char* const names[]={"Display","Schnittstellen / SPI / I2C","Temperatursensoren","Luefter","Einstellungen","Messwerterfassung","Netzwerk / W5500"};
    static_assert(sizeof(names)/sizeof(names[0])==Count,"Boot labels cover components");
    for(unsigned n=0;n<Count;++n) {
        uint32_t color=Theme::ListHeaderText;const char* status="WARTET";
        switch(_results[n]) {
            case Result::Running:color=Theme::SourceValue;status="INITIALISIERUNG";break;
            case Result::Ok:color=Theme::ToolbarAccent;status="OK";break;
            case Result::NotChecked:status="NICHT GEPRUEFT";break;
            case Result::Warning:color=Theme::FocusYellow;status="WARNING";break;
            case Result::Error:color=Theme::ErrorText;status="ERROR";break;
            default:break;
        }
        const int y=166+Theme::TableRowHeight*n;
        // A self-contained GD shape avoids leaving an open LINE_STRIP before
        // coprocessor text commands. Status words carry the meaning as well.
        GD.DrawSolidRoundedRect(20,y-5,10,10,2,color);
        Text(42,y,names[n],Theme::SourceLabel);
        Text(780,y,status,color,Theme::FontTable,OPT_RIGHTX|OPT_CENTERY);
    }
    GD.DrawSolidRoundedRect(20,410,760,8,3,Theme::PanelBorder);
    const unsigned progress=GetProgress();
    if(progress) GD.DrawSolidRoundedRect(20,410,760*progress/100,8,3,HasError()?Theme::ErrorText:Theme::ToolbarAccent);
    const char* footer="System wird initialisiert ...";
    if(HasError()) footer="ERROR - Ausgang gesperrt";
    else if(_complete) footer=GetState()==State::Warning?"WARNING - Ausgang bleibt aus":"Bereit - Ausgang bleibt aus";
    Text(20,450,footer,HasError()?Theme::ErrorText:Theme::ToolbarText);
    char percent[8];snprintf(percent,sizeof(percent),"%u %%",progress);
    Text(780,450,percent,Theme::ToolbarText,Theme::FontLabel,OPT_RIGHTX|OPT_CENTERY);
    GD.RestoreContext();
}
