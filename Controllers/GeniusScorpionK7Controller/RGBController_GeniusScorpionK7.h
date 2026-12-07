/*---------------------------------------------------------*\
| RGBController_GeniusScorpionK7.h                          |
|                                                           |
|   RGBController for the Genius Scorpion K7 keyboard       |
|                                                           |
|   This file is part of the OpenRGB project                |
|   SPDX-License-Identifier: GPL-2.0-or-later               |
\*---------------------------------------------------------*/

#pragma once

#include "RGBController.h"
#include "GeniusScorpionK7Controller.h"
#include "KeyboardLayoutManager.h"

class RGBController_GeniusScorpionK7 : public RGBController
{
public:
    RGBController_GeniusScorpionK7(GeniusScorpionK7Controller* controller_ptr);
    ~RGBController_GeniusScorpionK7();

    void SetupZones();

    void DeviceUpdateLEDs();
    void DeviceUpdateZoneLEDs(int zone);
    void DeviceUpdateSingleLED(int led);

    void DeviceUpdateMode();

private:
    GeniusScorpionK7Controller*     controller;
    GeniusScorpionK7State           last_written;
    bool                            have_last_written;

    void ShowColor(RGBColor color);
    void AddMode(const char* mode_name, int value, bool has_color);
};
