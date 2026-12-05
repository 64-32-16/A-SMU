#include "GraphPage.h"
#include "../Core/GDClass.h"
#include "../Core/Theme.h"
#include "../Core/UiTiming.h"
#include "../Core/GraphPlot.h"
#include "MenuPageStyle.h"
#include <stdio.h>
#include <math.h>

namespace
{
constexpr int plotX=104,plotY=128,plotW=668,plotH=240;
constexpr double cursorCatchRadius=14,cursorReleaseRadius=28;
const char* names[]={"Voltage","Current","Power","Resistance"};
const char* units[]={"V","A","W","Ohm"};
const uint32_t colors[]={Theme::MeasurementVoltage,Theme::MeasurementCurrent,Theme::MeasurementPower,Theme::MeasurementResistance};
void Text(int x,int y,const char* text,uint32_t color=0xF2F2F2,uint8_t font=28,uint16_t options=0)
{ GD.ColorRGB(color);GD.cmd_text(x,y,font,options,text); }
void Style(Button& button)
{
    button.SetFont(28);button.SetBackgroundColor(Theme::MainButtonBackground);
    button.SetTextColor(Theme::MainButtonText);button.SetCornerRadius(0);
    button.SetDisabledBackgroundColor(0x303030);button.SetDisabledTextColor(0xAAAAAA);
}
}

GraphPage::GraphPage(int16_t x,int16_t y,int16_t w,int16_t h):Panel(x,y,w,h),_system(&System)
{
    SetShowBackground(false);SetShowBorder(false);SetShowTitle(false);
    for(auto& button:_buttons) {Style(button);AddChild(&button);}
    _tabs.AddTab("Graph");_tabs.AddTab("Data");_tabs.AddTab("Scale");
    _tabs.SetBounds(8,4,480,44);AddChild(&_tabs);
    _otherState.SetIV(true);
    SetVisible(false);Layout();
}
void GraphPage::SetSystem(SystemClass* system) {ReleaseCursorSnap();_system=system?system:&System;}
void GraphPage::SetOnBack(ButtonClickHandler handler) {_buttons[5].SetOnClick(handler);}
void GraphPage::SetOnHome(ButtonClickHandler handler) {_buttons[6].SetOnClick(handler);}
void GraphPage::Open(bool iv)
{
    Panel::TouchEnd(-1,-1);_drag=false;
    ReleaseCursorSnap();
    if(!_initialized)
    {
        switch(_system->GetMeasureMode()) {
        case MeasureMode::Current:_state.selected=GraphState::Current;break;
        case MeasureMode::Power:_state.selected=GraphState::Power;break;
        case MeasureMode::Resistance:_state.selected=GraphState::Resistance;break;
        default:break;
        }
        for(unsigned q=0;q<4;++q) _state.enabled[q]=q==_state.selected;
        _initialized=true;
    }
    if(_state.iv!=iv) {const GraphState saved=_state;_state=_otherState;_otherState=saved;}
    if(iv) _state.AutoScale();
    _state.cursorMode=GraphState::Off;_state.cursor=0;
    _tabs.SetSelectedIndex(0);_info=1;_multiBlocked=false;_pinching=false;
    SetVisible(true);ReadBuffer();Layout();
}
void GraphPage::ReadBuffer()
{
    if(_state.iv) {
        _state.SetLogarithmic(true,false);
        _state.SetLogarithmic(false,false);
    }
    _samples=_system->Buffer.View();
    _count=_samples.Count();
    UI_TIMED(PlotPrepare,_state.Resolve(_system->Buffer,_samples,MeasurementTiming::PairTimeUs(_system->GetNplcProfile())));
    UpdateCursorSnap();
}
void GraphPage::Configure(unsigned id,const char* text,int x,int y,int w,int h)
{
    snprintf(_captions[id],sizeof(_captions[id]),"%s",text);
    _buttons[id].SetText(_captions[id]);_buttons[id].SetBounds(x,y,w,h);_buttons[id].SetVisible(true);
}
void GraphPage::Layout()
{
    for(auto& b:_buttons) {b.SetVisible(false);b.SetEnabled(true);b.SetBackgroundColor(Theme::MainButtonBackground);}
    _tabs.SetVisible(true);
    _tabs.SetBounds(8,4,480,44);
    Configure(4,"AUTO SCALE",8,52,168,34);
    Configure(5,"MENU",584,8,96,40);Configure(6,"HOME",688,8,96,40);
    MenuPageStyle::Navigation(_buttons[5],_buttons[6],0,0,_buttons[4].GetHeight());
    if(!_state.iv) {
        Configure(7,names[_state.selected],192,52,180,34);
        _buttons[7].SetBackgroundColor(CurveColor(_state.selected));
        _buttons[7].SetTextColor(Theme::MainButtonText);
        _buttons[7].SetEnabled(_measurePopup!=nullptr);
    }
    char text[56];
    if(_state.iv && _tabs.GetSelectedIndex()==1) {
        Configure(12,"Line",24,324,130,44);Configure(13,"Points",166,324,130,44);Configure(14,"Both",308,324,130,44);
        _buttons[12+static_cast<unsigned>(_system->GetGraphSettings().ivStyle)].SetBackgroundColor(Theme::SourceBlue);
        return;
    }
    if(_state.iv && _tabs.GetSelectedIndex()==2) {
        return;
    }
    if(_tabs.GetSelectedIndex()==0)
    {
        Configure(25,"STATS",_state.iv?192:384,52,_state.iv?132:108,34);
        Configure(26,"CURSOR",_state.iv?336:504,52,_state.iv?144:120,34);
        _buttons[24+_info].SetBackgroundColor(Theme::SourceBlue);
    }
    else if(_tabs.GetSelectedIndex()==1)
    {
        const int second=AdditionalQuantity();
        snprintf(text,sizeof(text),"Second curve: %s",second<0?"None":names[second]);
        Configure(11,text,24,170,350,44);_buttons[11].SetEnabled(_measurePopup!=nullptr);
        Configure(12,"Line",24,248,130,44);Configure(13,"Points",166,248,130,44);Configure(14,"Both",308,248,130,44);
        _buttons[12+static_cast<unsigned>(_state.iv?_system->GetGraphSettings().ivStyle:_system->GetGraphSettings().style)].SetBackgroundColor(Theme::SourceBlue);
        Configure(17,"Clear measurement buffer",448,326,322,44);
    }

}
void GraphPage::Format(double value,const char* unit,char* text,size_t size)
{
    GraphState::FormatValue(value,unit,text,size);
}
void GraphPage::Action(unsigned id)
{
    if(id<4) return;
    else if(id==4) {_state.AutoScale();ReadBuffer();}
    else if(id==7 && !_state.iv && _measurePopup) {
        _measurePopup->OpenForSelection(ReadQuantity,SelectQuantity,this);
    }
    else if(id>=24 && id<=26) {
        ReleaseCursorSnap();
        const unsigned selected=id-24;
        _info=selected==2 && _info!=2?2:1;
        _state.cursor=0;_state.cursorMode=_info==2?GraphState::Cross:GraphState::Off;
    }
    else if(_tabs.GetSelectedIndex()==0 && id==11) {_state.cursorMode=static_cast<GraphState::CursorMode>((_state.cursorMode+1)%4);}
    else if(_tabs.GetSelectedIndex()==0 && id==12) {_state.cursor=1-_state.cursor;}
    else if(_tabs.GetSelectedIndex()==1)
    {
        if(id==11)
        {
            if(_state.iv) _state.ivEnabled=!_state.ivEnabled;
            else SelectAdditional();
        }
        else if(id>=12 && id<=14) {
            if(_state.iv) _system->SetIVGraphStyle(static_cast<GraphStyle>(id-12));
            else _system->SetGraphStyle(static_cast<GraphStyle>(id-12));
        }
        else if(id==17) {_system->ClearMeasurementBuffer();ReadBuffer();}
    }
    Layout();
}
MeasureMode GraphPage::ReadQuantity(void* context) {
    const auto quantity=static_cast<GraphPage*>(context)->_state.selected;
    return quantity==GraphState::Current?MeasureMode::Current:quantity==GraphState::Power?MeasureMode::Power:
        quantity==GraphState::Resistance?MeasureMode::Resistance:MeasureMode::Voltage;
}
void GraphPage::SelectQuantity(void* context,MeasureMode mode) {
    auto* page=static_cast<GraphPage*>(context);
    page->ReleaseCursorSnap();
    const auto old=page->_state.selected;int second=page->AdditionalQuantity();
    page->_state.selected=mode==MeasureMode::Current?GraphState::Current:mode==MeasureMode::Power?GraphState::Power:
        mode==MeasureMode::Resistance?GraphState::Resistance:GraphState::Voltage;
    if(second==page->_state.selected) second=old; // Swap, preserving the pair.
    for(auto& enabled:page->_state.enabled) enabled=false;
    page->_state.enabled[page->_state.selected]=true;
    if(second>=0 && second!=page->_state.selected) page->_state.enabled[second]=true;
    page->ReadBuffer();page->Layout();
}
int GraphPage::AdditionalQuantity() const {
    for(unsigned q=0;q<4;++q) if(q!=_state.selected && _state.enabled[q]) return q;
    return -1;
}
void GraphPage::SelectAdditional() {
    if(_measurePopup) _measurePopup->OpenForAdditionalSelection(ReadAdditional,SetAdditional,ClearAdditional,
        this,AdditionalQuantity()>=0,ReadQuantity(this));
}
MeasureMode GraphPage::ReadAdditional(void* context) {
    const int second=static_cast<GraphPage*>(context)->AdditionalQuantity();
    return second==GraphState::Current?MeasureMode::Current:second==GraphState::Power?MeasureMode::Power:
        second==GraphState::Resistance?MeasureMode::Resistance:MeasureMode::Voltage;
}
void GraphPage::SetAdditional(void* context,MeasureMode mode) {
    auto* page=static_cast<GraphPage*>(context);
    const unsigned q=mode==MeasureMode::Current?GraphState::Current:mode==MeasureMode::Power?GraphState::Power:
        mode==MeasureMode::Resistance?GraphState::Resistance:GraphState::Voltage;
    for(unsigned n=0;n<4;++n) page->_state.enabled[n]=n==page->_state.selected || n==q;
    page->ReadBuffer();page->Layout();
}
void GraphPage::ClearAdditional(void* context) {
    auto* page=static_cast<GraphPage*>(context);
    for(unsigned n=0;n<4;++n) page->_state.enabled[n]=n==page->_state.selected;
    page->ReadBuffer();page->Layout();
}
int GraphPage::PlotHeight() const {return plotH;}
int GraphPage::PlotWidth() const {
    // Reserve a compact right-axis margin for the second quantity.
    return !_state.iv && AdditionalQuantity()>=0 ? 800-plotX-100 : plotW;
}
bool GraphPage::InPlot(int x,int y) const {return x>=plotX && x<=plotX+PlotWidth() && y>=plotY && y<=plotY+PlotHeight();}
void GraphPage::ReleaseCursorSnap()
{
    _cursorSnapped=false;_cursorReading=0;_cursorGeneration=0;
    _cursorQuantity=GraphState::Voltage;
}
bool GraphPage::CursorPoint(const BufferSample& sample,GraphState::Quantity quantity,double& nx,double& ny) const
{
    double value,px;
    if(!_state.IsCurveVisible(quantity) ||
       !GraphState::Value(sample,quantity,value)) return false;
    if(_state.iv) {
        if(!GraphState::Value(sample,GraphState::Voltage,px)) return false;
    } else px=GraphState::Time(sample,_state.timeOrigin);
    const auto& xr=_state.X();const auto& yr=_state.y[quantity];
    nx=(xr.ToPlot(px)-xr.start)/(xr.division*GraphState::XDivisions);
    ny=(yr.ToPlot(value)-yr.start)/(yr.division*GraphState::YDivisions);
    return isfinite(nx) && isfinite(ny) && nx>=0 && nx<=1 && ny>=0 && ny<=1;
}
void GraphPage::UpdateCursorSnap()
{
    if(!_cursorSnapped) return;
    const auto& buffer=_system->Buffer;
    const uint64_t first=buffer.GetTotalSamples()-_samples.Count()+1;
    if(_state.cursorMode!=GraphState::Cross || !_state.IsCurveVisible(_cursorQuantity) ||
       _cursorGeneration!=buffer.GetResetGeneration() ||
       _cursorReading<first || _cursorReading>buffer.GetTotalSamples()) {
        ReleaseCursorSnap();return;
    }
    double nx,ny;
    if(!CursorPoint(_samples[static_cast<uint16_t>(_cursorReading-first)],_cursorQuantity,nx,ny)) {
        ReleaseCursorSnap();return;
    }
    _state.cursorX[0]=nx;_state.cursorY[0]=ny;
}
void GraphPage::MoveCursor(int x,int y)
{
    // Touch is dispatched after publication: never consume last frame's BufferView.
    ReadBuffer();
    if(_state.cursorMode==GraphState::Cross && InPlot(x,y)) {
        const int width=PlotWidth(),height=PlotHeight();
        double bestX=0,bestY=0;
        int found=-1;
        GraphState::Quantity foundQuantity=_state.selected;
        auto findPoint=[&](double radius,int onlyQuantity) {
            double best=radius*radius;
            // Prefer the main curve at exact ties; retain the captured curve while dragging.
            for(unsigned offset=0;offset<4;++offset) {
                const auto q=static_cast<GraphState::Quantity>((_state.selected+offset)%4);
                if(!_state.IsCurveVisible(q) || (onlyQuantity>=0 && q!=onlyQuantity)) continue;
                // All actual samples remain eligible, independently of display decimation.
                for(uint16_t n=0;n<_samples.Count();++n) {
                    double nx,ny;
                    if(!CursorPoint(_samples[n],q,nx,ny)) continue;
                    const double dx=plotX+nx*width-x,dy=plotY+(1-ny)*height-y;
                    const double distance=dx*dx+dy*dy;
                    if(distance<best || (found<0 && distance==best)) {
                        best=distance;found=n;bestX=nx;bestY=ny;foundQuantity=q;
                    }
                }
            }
        };
        if(_cursorSnapped) findPoint(cursorReleaseRadius,_cursorQuantity);
        if(found<0) findPoint(cursorCatchRadius,-1);
        if(found>=0) {
            _cursorSnapped=true;_cursorQuantity=foundQuantity;
            _cursorGeneration=_system->Buffer.GetResetGeneration();
            _cursorReading=_system->Buffer.GetTotalSamples()-_samples.Count()+found+1;
            _state.cursorX[0]=bestX;_state.cursorY[0]=bestY;return;
        }
    }
    ReleaseCursorSnap();
    const double nx=fmax(0,fmin(1,(x-plotX)/static_cast<double>(PlotWidth())));
    const double ny=fmax(0,fmin(1,1-(y-plotY)/static_cast<double>(PlotHeight())));
    if(_state.cursorMode==GraphState::Vertical || _state.cursorMode==GraphState::Cross) _state.cursorX[_state.cursor]=nx;
    if(_state.cursorMode==GraphState::Horizontal || _state.cursorMode==GraphState::Cross) _state.cursorY[_state.cursor]=ny;
}
double GraphPage::PinchDistance(const TouchFrame& frame) const
{
    const double dx=frame.points[0].x-frame.points[1].x,dy=frame.points[0].y-frame.points[1].y;
    return _zoomAxis==GraphState::ZoomX?fabs(dx):_zoomAxis==GraphState::ZoomY?fabs(dy):hypot(dx,dy);
}
bool GraphPage::HandleMultiTouch(const TouchFrame& frame,bool allowStart)
{
    if(_measurePopup && _measurePopup->IsOpen()) return false;
    if(!_multiBlocked && (!allowStart || !IsVisible() || frame.count<2)) return false;
    if(!_multiBlocked)
    {
        _multiBlocked=true;_pinching=false;_drag=false;
        Panel::TouchEnd(-1,-1); // Cancel button presses, never activate on release.
        if(IsVisible() && IsEnabled() && _tabs.GetSelectedIndex()==0 && frame.count==2 &&
           InPlot(frame.points[0].x,frame.points[0].y) && InPlot(frame.points[1].x,frame.points[1].y))
        {
            const auto& a=frame.points[0];const auto& b=frame.points[1];
            _zoomAxis=GraphState::ZoomXY;_pinchAxisChosen=false;
            _pinchStartDx=fabs(double(a.x-b.x));_pinchStartDy=fabs(double(a.y-b.y));
            _pinchDistance=hypot(_pinchStartDx,_pinchStartDy);
            _pinching=_pinchDistance>=16;
            _pinchIds[0]=a.id;_pinchIds[1]=b.id;
            _pinchX=((a.x+b.x)*0.5-plotX)/PlotWidth();
            _pinchY=1-((a.y+b.y)*0.5-plotY)/PlotHeight();
        }
    }
    else if(frame.count!=2 || frame.points[0].id!=_pinchIds[0] || frame.points[1].id!=_pinchIds[1])
        _pinching=false;
    else if(_pinching && IsVisible() && IsEnabled())
    {
        if(!_pinchAxisChosen) {
            const double dx=fabs(double(frame.points[0].x-frame.points[1].x));
            const double dy=fabs(double(frame.points[0].y-frame.points[1].y));
            const double motionX=fabs(dx-_pinchStartDx),motionY=fabs(dy-_pinchStartDy);
            if(fmax(motionX,motionY)<4) return true; // ignore initial touch jitter
            _zoomAxis=motionX>2*motionY?GraphState::ZoomX:
                      motionY>2*motionX?GraphState::ZoomY:GraphState::ZoomXY;
            _pinchAxisChosen=true; // lock the direction until both fingers are released
            _pinchDistance=_zoomAxis==GraphState::ZoomX?_pinchStartDx:
                           _zoomAxis==GraphState::ZoomY?_pinchStartDy:hypot(_pinchStartDx,_pinchStartDy);
            if(_pinchDistance<16) {_pinchDistance=PinchDistance(frame);return true;}
        }
        const double distance=PinchDistance(frame);
        if(distance>=16 && fabs(distance-_pinchDistance)>=2)
        {
            _state.Zoom(_pinchDistance/distance,_pinchX,_pinchY,_zoomAxis);
            _pinchDistance=distance;
        }
    }
    if(frame.count==0) {_multiBlocked=false;_pinching=false;}
    return true;
}
void GraphPage::TouchStart(int16_t x,int16_t y)
{
    if(_measurePopup && _measurePopup->IsOpen()) return;
    if(!IsVisible() || !IsEnabled()) return;
    _drag=_tabs.GetSelectedIndex()==0 && InPlot(x,y);_lastX=x;_lastY=y;
    if(_drag) {if(_info==2 && _state.cursorMode!=GraphState::Off) {ReleaseCursorSnap();MoveCursor(x,y);}}
    else Panel::TouchStart(x,y);
}
void GraphPage::TouchMove(int16_t x,int16_t y)
{
    if(_measurePopup && _measurePopup->IsOpen()) return;
    if(_drag)
    {
        if(x==_lastX && y==_lastY) return;
        if(_info==2 && _state.cursorMode!=GraphState::Off) MoveCursor(x,y);
        else if(x!=_lastX || y!=_lastY) _state.Pan((x-_lastX)/static_cast<double>(PlotWidth()),(y-_lastY)/static_cast<double>(PlotHeight()));
        _lastX=x;_lastY=y;
    }
    else Panel::TouchMove(x,y);
}
void GraphPage::TouchEnd(int16_t x,int16_t y)
{
    if(_measurePopup && _measurePopup->IsOpen()) return;
    if(!IsVisible() || !IsEnabled()) return;
    if(_drag) {if(x>=0 && y>=0) TouchMove(x,y);_drag=false;return;}
    int id=-1;
    for(unsigned i=0;i<29;++i) if(_buttons[i].IsVisible() && _buttons[i].IsEnabled() && _buttons[i].IsPressed() && _buttons[i].Contains(x,y)) id=i;
    Panel::TouchEnd(x,y);
    if(id>=0 && id!=5 && id!=6) Action(id);
}
void GraphPage::Draw()
{
    if(!IsVisible()) return;
    ReadBuffer();Layout();
    char status[64];
    if(_state.iv) {
        snprintf(status,sizeof(status),"%s | Buffer: %u",_system->GetBackendText(),_count);
        Text(784,69,status,Theme::ToolbarText,28,OPT_RIGHTX|OPT_CENTERY);
    } else {
        snprintf(status,sizeof(status),"%s %u",_system->GetBackendText(),_count);
        Text(784,69,status,Theme::ToolbarText,28,OPT_RIGHTX|OPT_CENTERY);
    }
    GD.SaveContext();GD.VertexFormat(0);GD.ColorRGB(Theme::TabActive);GD.LineWidth(32);
    GD.Begin(LINES);GD.Vertex2f(8,46);GD.Vertex2f(792,46);GD.RestoreContext();
    if(_tabs.GetSelectedIndex()==0) {
        // Finish controls/info before budgeting curves. They do not overlap
        // the plot/axes; only cursors and subsequent traces remain afterward.
        Panel::Draw();DrawInfo();DrawGraph();
    } else {DrawSettings();Panel::Draw();}
}
uint32_t GraphPage::CurveColor(unsigned quantity) const
{
    return colors[_state.iv?GraphState::Current:quantity];
}
void GraphPage::DrawGraph()
{
    // Legend shares each trace's color; [Y] identifies the labeled Y scale.
    Text(4,96,"Y scale:",CurveColor(_state.selected),26);
    if(_state.iv) Text(plotX,96,"I(V) [Y]",CurveColor(_state.selected),28);
    else {
        char legend[48];snprintf(legend,sizeof(legend),"%s [Y]",names[_state.selected]);
        Text(plotX,96,legend,CurveColor(_state.selected),28);
        const int second=AdditionalQuantity();
        if(second>=0) {
            Text(796,96,names[second],colors[second],28,OPT_RIGHTX);
        }
    }
    const auto& xr=_state.X();
#if ASMU_UI_TIMING
    UiTiming::PlotWindow(xr.start);
#endif
    const GraphPlot::Layout area{plotX,plotY,PlotWidth(),PlotHeight(),4,14,_state.iv?Theme::MeasurementVoltage:Theme::ToolbarText,_state.iv,false,_state.iv?-1:AdditionalQuantity(),796};
    const bool any=GraphPlot::Draw(_state,_samples,_system->Buffer,(_state.iv?_system->GetGraphSettings().ivStyle:_system->GetGraphSettings().style),area,colors,
        _system->GetTriggerSettings().mode==TriggerMode::Manual || _system->IsSweepBufferActive());
    if(!any) Text(360,204,_count?"No visible valid curve":"Buffer empty",0xAAAAAA,26);
    if(_state.cursorMode!=GraphState::Off)
    {
        GD.SaveContext();GD.VertexFormat(0);GD.LineWidth(12);GD.Begin(LINES);
        GD.ColorRGB(Theme::GraphCursor);
        const int x=plotX+_state.cursorX[0]*PlotWidth(),y=plotY+(1-_state.cursorY[0])*PlotHeight();
        if(_state.cursorMode==GraphState::Vertical || _state.cursorMode==GraphState::Cross) {GD.Vertex2f(x,plotY);GD.Vertex2f(x,plotY+PlotHeight());}
        if(_state.cursorMode==GraphState::Horizontal || _state.cursorMode==GraphState::Cross) {GD.Vertex2f(plotX,y);GD.Vertex2f(plotX+PlotWidth(),y);}
        GD.RestoreContext();
    }
}
void GraphPage::DrawInfo()
{
    char text[160],a[32],b[32],c[32],d[32];
    const unsigned q=_cursorSnapped?_cursorQuantity:_state.selected;
    if(_info==2) {
        double voltage=_state.X().ToValue(_state.X().start+_state.cursorX[0]*_state.X().division*GraphState::XDivisions);
        double current=_state.y[q].ToValue(_state.y[q].start+_state.cursorY[0]*_state.y[q].division*GraphState::YDivisions);
        if(_cursorSnapped) {
            const uint64_t first=_system->Buffer.GetTotalSamples()-_samples.Count()+1;
            const auto& sample=_samples[static_cast<uint16_t>(_cursorReading-first)];
            voltage=_state.iv?sample.Voltage:GraphState::Time(sample,_state.timeOrigin);
            GraphState::Value(sample,_cursorQuantity,current);
        }
        if(_state.iv) Format(voltage,"V",a,sizeof(a));else GraphState::FormatTime(voltage,_cursorSnapped?.001:_state.X().division,a,sizeof(a));
        Format(current,units[q],b,sizeof(b));
        snprintf(text,sizeof(text),"Cursor X: %s",a);Text(12,410,text,_state.iv?Theme::MeasurementVoltage:Theme::ToolbarText);
        snprintf(text,sizeof(text),"Cursor Y: %s",b);Text(410,410,text,CurveColor(q));
        if(_cursorSnapped) snprintf(text,sizeof(text),"Snapped: %s. Drag away to release.",names[q]);
        else snprintf(text,sizeof(text),"Free cursor. Touch near a curve to snap.");
        Text(12,444,text,_cursorSnapped?CurveColor(q):Theme::ToolbarText);
        return;
    }
    const auto stats=_system->Buffer.GetStatistics(static_cast<BufferQuantity>(q));
    if(!stats.Count) {Text(12,412,"Buffer statistics: no valid samples",Theme::SourceBlue);return;}
    Format(stats.Minimum,units[q],a,sizeof(a));Format(stats.Maximum,units[q],b,sizeof(b));
    Format(stats.Average,units[q],c,sizeof(c));Format(stats.StandardDeviation,units[q],d,sizeof(d));
    Text(12,410,names[q],Theme::SourceBlue);
    Text(12,440,"N:",Theme::SourceBlue);
    snprintf(text,sizeof(text),"%u",stats.Count);Text(44,440,text,Theme::MeasureLabel);
    Text(170,410,"Max:",Theme::SourceBlue);Text(240,410,b,Theme::MeasureLabel);
    Text(170,440,"Min:",Theme::SourceBlue);Text(240,440,a,Theme::MeasureLabel);
    Text(490,410,"Avg:",Theme::SourceBlue);Text(560,410,c,Theme::MeasureLabel);
    Text(490,440,"Std:",Theme::SourceBlue);Text(560,440,d,Theme::MeasureLabel);
}

void GraphPage::DrawSettings()
{
    if(_state.iv) {
        if(_tabs.GetSelectedIndex()==1) {
            Text(24,126,"Buffer:",Theme::SourceBlue);Text(300,126,"Active Buffer");
            Text(24,182,"X-Axis:",Theme::SourceBlue);Text(300,182,"Measured Voltage [V]",Theme::MeasurementVoltage);
            Text(24,238,"Y-Axis:",Theme::SourceBlue);Text(300,238,"Measured Current [A]",Theme::MeasurementCurrent);
            Text(24,288,"Trace style:",Theme::SourceBlue);
            Text(24,410,"Measured U/I pairs in acquisition order.");
            Text(24,446,"Shared measurement buffer.");
        } else {
            Text(24,108,"X: Voltage [V]",Theme::MeasurementVoltage);
            Text(410,108,"Y: Current [A]",Theme::MeasurementCurrent);
            Text(24,158,"Linear axis");Text(410,158,"Linear axis");
            char text[64],low[24],high[24];
            const auto& x=_state.X();const auto& y=_state.y[GraphState::Current];
            Format(x.start,"V",low,sizeof(low));Format(x.start+x.division*GraphState::XDivisions,"V",high,sizeof(high));
            snprintf(text,sizeof(text),"%s to %s",low,high);Text(24,208,text);
            Format(y.start,"A",low,sizeof(low));Format(y.start+y.division*GraphState::YDivisions,"A",high,sizeof(high));
            snprintf(text,sizeof(text),"%s to %s",low,high);Text(410,208,text);
            Text(24,294,"AUTO SCALE fits all valid U/I pairs.");
            Text(24,338,"New sweeps start with automatic scaling.");
            Text(24,382,"Pan / zoom to inspect; AUTO SCALE to reset.");
        }
        return;
    }

    if(_tabs.GetSelectedIndex()==1)
    {
        Text(24,112,"Data source: Active Buffer (timestamped measurements)",Theme::SourceBlue,27);
        Text(24,142,"Select the main and optional second measurement.");
        Text(24,222,"Display style:");Text(24,300,"X-Axis: Time");
        Text(24,402,"Main Y axis: left. Second Y axis: right.");
        Text(24,438,"At most two curves. None hides only the second curve.");
    }
    else if(_tabs.GetSelectedIndex()==2)
    {
        Text(24,108,"X: Time [s]",Theme::ToolbarText);
        char text[80],low[24],high[24];
        const auto& x=_state.X();
        Format(x.start,"s",low,sizeof(low));
        Format(x.start+x.division*GraphState::XDivisions,"s",high,sizeof(high));
        snprintf(text,sizeof(text),"%s to %s",low,high);Text(24,158,text);
        const unsigned q=_state.selected;
        snprintf(text,sizeof(text),"Y: %s [%s]",names[q],units[q]);
        Text(410,108,text,colors[q]);
        const auto& y=_state.y[q];
        Format(y.start,units[q],low,sizeof(low));
        Format(y.start+y.division*GraphState::YDivisions,units[q],high,sizeof(high));
        snprintf(text,sizeof(text),"%s to %s",low,high);Text(410,158,text);
        const int second=AdditionalQuantity();
        if(second>=0) {
            snprintf(text,sizeof(text),"Second: %s [%s]",names[second],units[second]);
            Text(24,226,text,colors[second]);
            const auto& y2=_state.y[second];
            Format(y2.start,units[second],low,sizeof(low));
            Format(y2.start+y2.division*GraphState::YDivisions,units[second],high,sizeof(high));
            snprintf(text,sizeof(text),"%s to %s",low,high);Text(24,276,text);
        }
        Text(24,338,"Automatic time window; step scrolling.");
        Text(24,382,"Pan / zoom to inspect; AUTO SCALE to reset.");
    }
}
