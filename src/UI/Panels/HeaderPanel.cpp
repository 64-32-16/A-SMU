#include "HeaderPanel.h"
#include "../Core/Theme.h"
#include "../Pages/MenuPageStyle.h"

#include <stdio.h>

HeaderPanel::HeaderPanel()
    : Panel(),
      _system(&System),
      _timeTextBuffer{0}
{
    SetupControls();
}

HeaderPanel::HeaderPanel(int16_t x, int16_t y, int16_t w, int16_t h)
    : Panel(x, y, w, h),
      _system(&System),
      _timeTextBuffer{0}
{
    SetupControls();
}

void HeaderPanel::SetSystem(SystemClass* system)
{
    _system = (system != nullptr) ? system : &System;
    UpdateTexts();
}

SystemClass* HeaderPanel::GetSystem() const
{
    return _system;
}

Button& HeaderPanel::GetMenuButton()
{
    return _menuButton;
}

void HeaderPanel::Draw()
{
    if (!IsVisible())
    {
        return;
    }

    UpdateLayout();
    UpdateTexts();
    MenuPageStyle::TitleFrame(GetX(),GetY(),GetWidth());
    Panel::Draw();
}

void HeaderPanel::UpdateLayout()
{
    const int16_t labelCenterY = GetY() + 30;
    MenuPageStyle::RightNavigation(_menuButton,GetX(),GetY(),GetWidth());
    _triggerLabel.SetBounds(GetX() + 65, labelCenterY, 90, 24);
    _controlLabel.SetBounds(GetX() + 190, labelCenterY, 110, 24);
    _lanLabel.SetBounds(GetX() + 355, labelCenterY, 200, 24);
    _timeLabel.SetBounds(GetX() + 550, labelCenterY, 104, 24);
}

void HeaderPanel::UpdateTexts()
{
    if (_system == nullptr)
    {
        _triggerLabel.SetText(_system?_system->GetAcquisitionStatusText():"IDLE");
        _controlLabel.SetText("--");
        _lanLabel.SetText(_system?_system->GetHardwareStatusText():"--");
        _timeLabel.SetText("--:--:--");
        return;
    }

    const uint32_t totalSeconds = millis() / 1000UL;
    const uint8_t hours = (totalSeconds / 3600UL) % 24UL;
    const uint8_t minutes = (totalSeconds / 60UL) % 60UL;
    const uint8_t seconds = totalSeconds % 60UL;

    snprintf(_timeTextBuffer, sizeof(_timeTextBuffer), "%02u:%02u:%02u",
        static_cast<unsigned int>(hours),
        static_cast<unsigned int>(minutes),
        static_cast<unsigned int>(seconds));

    _triggerLabel.SetText(_system?_system->GetAcquisitionStatusText():"IDLE");
    _controlLabel.SetText(_system->GetControlStatusText());
    _lanLabel.SetText(_system?_system->GetHardwareStatusText():"--");
    _timeLabel.SetText(_timeTextBuffer);
}

void HeaderPanel::SetupControls()
{
    SetShowBackground(false);
    SetShowBorder(false);
    SetShowTitle(false);

    _menuButton.SetText("MENU");
    _menuButton.SetFont(Theme::FontHeader);
    _menuButton.SetBackgroundColor(Theme::MainButtonBackground);
    _menuButton.SetTextColor(Theme::MainButtonText);
    _menuButton.SetTextOptions(OPT_CENTER);
    _menuButton.SetBold(true);

    _triggerLabel.SetFont(Theme::FontHeader);
    _triggerLabel.SetTextColor(Theme::ToolbarText);
    _triggerLabel.SetTextOptions(OPT_CENTER);

    _controlLabel.SetFont(Theme::FontHeader);
    _controlLabel.SetTextColor(Theme::ToolbarText);
    _controlLabel.SetTextOptions(OPT_CENTER);

    _lanLabel.SetFont(26);
    _lanLabel.SetTextColor(Theme::ToolbarText);
    _lanLabel.SetTextOptions(OPT_CENTER);

    _timeLabel.SetFont(Theme::FontHeader);
    _timeLabel.SetTextColor(Theme::ToolbarText);
    _timeLabel.SetTextOptions(OPT_CENTER);

    AddChild(&_menuButton);
    AddChild(&_triggerLabel);
    AddChild(&_controlLabel);
    AddChild(&_lanLabel);
    AddChild(&_timeLabel);

    UpdateLayout();
    UpdateTexts();
}
