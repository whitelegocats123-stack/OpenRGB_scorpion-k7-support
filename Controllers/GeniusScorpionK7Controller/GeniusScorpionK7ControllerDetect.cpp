/*---------------------------------------------------------*\
| GeniusScorpionK7ControllerDetect.cpp                      |
|                                                           |
|   Detector for the Genius Scorpion K7 keyboard            |
|                                                           |
|   This file is part of the OpenRGB project                |
|   SPDX-License-Identifier: GPL-2.0-or-later               |
\*---------------------------------------------------------*/

#include "DetectionManager.h"
#include "GeniusScorpionK7Controller.h"
#include "RGBController_GeniusScorpionK7.h"

/*---------------------------------------------------------*\
| KYE / Genius vendor ID and product ID                     |
\*---------------------------------------------------------*/
#define GENIUS_VID                      0x0458
#define GENIUS_SCORPION_K7_PID          0x6013

DetectedControllers DetectGeniusScorpionK7Controllers(hid_device_info* info, const std::string& name)
{
    DetectedControllers detected_controllers;
    hid_device*         dev;

    dev = hid_open_path(info->path);

    if(dev)
    {
        GeniusScorpionK7Controller*     controller      = new GeniusScorpionK7Controller(dev, *info, name);
        RGBController_GeniusScorpionK7* rgb_controller  = new RGBController_GeniusScorpionK7(controller);

        detected_controllers.push_back(rgb_controller);
    }

    return(detected_controllers);
}

/*---------------------------------------------------------*\
| Configuration channel: interface 1, usage page 0xFF01     |
\*---------------------------------------------------------*/
REGISTER_HID_DETECTOR_IPU("Genius Scorpion K7", DetectGeniusScorpionK7Controllers, GENIUS_VID, GENIUS_SCORPION_K7_PID, 1, 0xFF01, 0x01);
