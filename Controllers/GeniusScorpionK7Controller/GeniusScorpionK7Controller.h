/*---------------------------------------------------------*\
| GeniusScorpionK7Controller.h                              |
|                                                           |
|   Driver for the Genius Scorpion K7 keyboard (0458:6013)  |
|                                                           |
|   Protocol notes: Brage Dorin (nirodg/scorpion-keyboard,  |
|   MIT) and USB captures of the vendor software            |
|                                                           |
|   This file is part of the OpenRGB project                |
|   SPDX-License-Identifier: GPL-2.0-or-later               |
\*---------------------------------------------------------*/

#pragma once

#include <string>
#include <hidapi.h>
#include "RGBController.h"

/*---------------------------------------------------------*\
| The keyboard has no live colour streaming. Every change   |
| is written to its configuration memory, so writes are     |
| slow (about a second) and the controller skips writes     |
| that would not change anything.                           |
\*---------------------------------------------------------*/
struct GeniusScorpionK7State
{
    unsigned char   mode;           /* Lighting mode nibble, 0..15              */
    unsigned char   brightness;     /* Device value: 0 = brightest, 4 = dimmest */
    unsigned char   speed;          /* Device value 0..4                        */
    unsigned char   count;          /* Number of colours, 1..7                  */
    unsigned char   red[7];
    unsigned char   green[7];
    unsigned char   blue[7];
};

class GeniusScorpionK7Controller
{
public:
    GeniusScorpionK7Controller(hid_device* dev_handle, const hid_device_info& info, std::string dev_name);
    ~GeniusScorpionK7Controller();

    std::string     GetDeviceLocation();
    std::string     GetNameString();
    std::string     GetSerialString();

    bool            ReadState(GeniusScorpionK7State& state);
    bool            WriteState(const GeniusScorpionK7State& state);

private:
    hid_device*     dev;
    std::string     location;
    std::string     name;
    unsigned short  base;           /* Profile base address, read from header   */

    bool            SetFeature(unsigned char op, unsigned char cmd, unsigned char index, unsigned short addr, unsigned char data, unsigned char last);
    bool            GetFeatureByte(unsigned char* value);
    bool            ReadBlock(unsigned short addr, unsigned char* out);
    bool            WriteBlock(unsigned short addr, const unsigned char* data);
    bool            FindBase();
    void            EndSession(bool memory_used);
};
