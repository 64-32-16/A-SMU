#pragma once
#include "../Core/Panel.h"
#include "../Core/TouchFrame.h"
#include "../Core/GraphState.h"
#include "../Controls/Button.h"
#include "../Controls/TabControl.h"
#include "../../Core/System.h"
#include "../Panels/MeasureModePopup.h"

class GraphPage : public Panel
{
public:
    GraphPage(int16_t x,int16_t y,int16_t w,int16_t h);
    void SetSystem(SystemClass* system);
    void SetMeasureModePopup(MeasureModePopup* popup) {_measurePopup=popup;}
    void SetOnBack(ButtonClickHandler handler);
    void SetOnHome(ButtonClickHandler handler);
    void Open(bool iv=false);
    void Draw() override;
    // Consumes multitouch and all remaining contacts until full release.
    bool HandleMultiTouch(const TouchFrame& frame,bool allowStart=true);
    void TouchStart(int16_t x,int16_t y) override;
    void TouchMove(int16_t x,int16_t y) override;
    void TouchEnd(int16_t x,int16_t y) override;
    TabControl& GetTabs() { return _tabs; }
    const GraphState& GetGraphState() const {return _state;}
    bool IsCursorSnapped() const {return _cursorSnapped;}
private:
    void Layout();
    void Action(unsigned id);
    void DrawGraph();
    uint32_t CurveColor(unsigned quantity) const;
    void DrawInfo();
    void DrawSettings();
    void Configure(unsigned id,const char* text,int x,int y,int w,int h=38);
    void ReadBuffer();
    bool InPlot(int x,int y) const;
    int PlotHeight() const;
    int PlotWidth() const;
    void MoveCursor(int x,int y);
    bool CursorPoint(const BufferSample& sample,GraphState::Quantity quantity,double& nx,double& ny) const;
    void UpdateCursorSnap();
    void ReleaseCursorSnap();
    static MeasureMode ReadQuantity(void* context);
    static void SelectQuantity(void* context,MeasureMode mode);
    int AdditionalQuantity() const;
    void SelectAdditional();
    static MeasureMode ReadAdditional(void* context);
    static void SetAdditional(void* context,MeasureMode mode);
    static void ClearAdditional(void* context);
    static void Format(double value,const char* unit,char* text,size_t size);
    SystemClass* _system;
    MeasureModePopup* _measurePopup=nullptr;
    GraphState _state;
    GraphState _otherState; // Separate viewports; both consume the same non-owning buffer view.
    Button _buttons[29];
    char _captions[29][56] = {};
    bool _initialized = false;
    TabControl _tabs;
    uint8_t _info = 0;
    GraphState::ZoomAxis _zoomAxis=GraphState::ZoomXY;
    bool _pinchAxisChosen=false;
    double _pinchStartDx=0,_pinchStartDy=0;
    double PinchDistance(const TouchFrame& frame) const;
    bool _drag = false;
    uint64_t _cursorReading=0;
    uint32_t _cursorGeneration=0;
    GraphState::Quantity _cursorQuantity=GraphState::Voltage;
    bool _cursorSnapped=false;
    bool _multiBlocked = false, _pinching = false;
    uint8_t _pinchIds[2] = {};
    double _pinchDistance=0, _pinchX=0.5, _pinchY=0.5;
    int16_t _lastX = 0, _lastY = 0;
    uint16_t _count = 0;
    BufferView _samples; // Refreshed before each synchronous draw; no sample storage.
};
