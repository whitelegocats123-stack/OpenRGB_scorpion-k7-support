/*---------------------------------------------------------*\
| RGBController_GeniusScorpionK7.cpp                        |
|                                                           |
|   RGBController for the Genius Scorpion K7 keyboard       |
|                                                           |
|   This file is part of the OpenRGB project                |
|   SPDX-License-Identifier: GPL-2.0-or-later               |
\*---------------------------------------------------------*/

#include "RGBController_GeniusScorpionK7.h"

/**------------------------------------------------------------------*\
    @name Genius Scorpion K7
    @category Keyboard
    @type USB
    @save :white_check_mark:
    @direct :x:
    @effects :white_check_mark:
    @detectors DetectGeniusScorpionK7Controllers
    @comment The keyboard has no live colour streaming, so there is
        no Direct mode. Every change is written to its memory and
        takes about a second. Each mode takes 1 to 7 colours. The mode
        numbers follow the vendor software's list and are unverified
        on hardware; "Combination" is left out because it turned
        the backlight off.
\*-------------------------------------------------------------------*/

void RGBController_GeniusScorpionK7::AddMode(const char* mode_name, int value, bool has_color)
{
    mode new_mode;

    new_mode.name           = mode_name;
    new_mode.value          = value;
    new_mode.flags          = MODE_FLAG_HAS_BRIGHTNESS | MODE_FLAG_AUTOMATIC_SAVE;
    new_mode.brightness_min = 0;
    new_mode.brightness_max = 4;
    new_mode.brightness     = 4;

    if(has_color)
    {
        new_mode.flags     |= MODE_FLAG_HAS_MODE_SPECIFIC_COLOR;
        new_mode.color_mode = MODE_COLORS_MODE_SPECIFIC;
        new_mode.colors_min = 1;
        new_mode.colors_max = 7;
        new_mode.colors.resize(1);
        new_mode.colors[0]  = ToRGBColor(255, 0, 0);
    }
    else
    {
        new_mode.color_mode = MODE_COLORS_NONE;
    }

    if(value != 0 && value != 2)
    {
        new_mode.flags     |= MODE_FLAG_HAS_SPEED;
        new_mode.speed_min  = 0;
        new_mode.speed_max  = 4;
        new_mode.speed      = 4;
    }

    modes.push_back(new_mode);
}

RGBController_GeniusScorpionK7::RGBController_GeniusScorpionK7(GeniusScorpionK7Controller* controller_ptr)
{
    controller          = controller_ptr;
    have_last_written   = false;

    name                = controller->GetNameString();
    vendor              = "Genius";
    type                = DEVICE_TYPE_KEYBOARD;
    description         = "Genius Scorpion K7 Keyboard";
    location            = controller->GetDeviceLocation();
    serial              = controller->GetSerialString();

    AddMode("Constant",             2,  true);
    AddMode("Breathing",            1,  true);
    AddMode("Response",             3,  true);
    AddMode("Neon",                 4,  true);
    AddMode("Ambilight",            5,  true);
    AddMode("Comet Tail",           6,  true);
    AddMode("Single Water",         7,  true);
    AddMode("Flow Water",           8,  true);
    AddMode("Flashing",             9,  true);
    AddMode("Monochromatic Wave",   10, true);
    AddMode("Partition",            11, true);
    AddMode("Off",                  0,  false);

    SetupZones();

    /*-----------------------------------------------------*\
    | Start from what the keyboard is showing now           |
    \*-----------------------------------------------------*/
    GeniusScorpionK7State state;

    if(controller->ReadState(state))
    {
        for(unsigned int i = 0; i < modes.size(); i++)
        {
            if(modes[i].value == state.mode)
            {
                active_mode = i;

                if(modes[i].flags & MODE_FLAG_HAS_MODE_SPECIFIC_COLOR)
                {
                    modes[i].colors.resize(state.count);

                    for(unsigned int c = 0; c < state.count; c++)
                    {
                        modes[i].colors[c] = ToRGBColor(state.red[c], state.green[c], state.blue[c]);
                    }
                }

                modes[i].brightness = 4 - (state.brightness > 4 ? 4 : state.brightness);

                if(modes[i].flags & MODE_FLAG_HAS_SPEED)
                {
                    modes[i].speed = (state.speed > 4) ? 4 : state.speed;
                }
            }
        }

        last_written      = state;
        have_last_written = true;

        ShowColor((state.mode == 0) ? ToRGBColor(0, 0, 0) : ToRGBColor(state.red[0], state.green[0], state.blue[0]));
    }
}

RGBController_GeniusScorpionK7::~RGBController_GeniusScorpionK7()
{
    Shutdown();

    delete controller;
}

/*---------------------------------------------------------*\
| The keyboard lights all keys together. The key layout     |
| (full size, ISO) is only a picture: every key shows the   |
| colour the keyboard is using.                             |
\*---------------------------------------------------------*/
void RGBController_GeniusScorpionK7::SetupZones()
{
    KeyboardLayoutManager   new_kb(KEYBOARD_LAYOUT_ISO_QWERTY, KEYBOARD_SIZE_FULL);
    zone                    new_zone;

    new_zone.name           = "Keyboard";
    new_zone.type           = ZONE_TYPE_MATRIX;
    new_zone.matrix_map     = new_kb.GetKeyMap(KEYBOARD_MAP_FILL_TYPE_COUNT);
    new_zone.leds_count     = new_kb.GetKeyCount();
    new_zone.leds_min       = new_zone.leds_count;
    new_zone.leds_max       = new_zone.leds_count;

    for(unsigned int led_idx = 0; led_idx < new_zone.leds_count; led_idx++)
    {
        led new_led;

        new_led.name        = new_kb.GetKeyNameAt(led_idx);
        new_led.value       = new_kb.GetKeyValueAt(led_idx);
        leds.push_back(new_led);
    }

    zones.emplace_back(new_zone);

    SetupColors();
}

void RGBController_GeniusScorpionK7::ShowColor(RGBColor color)
{
    for(unsigned int i = 0; i < colors.size(); i++)
    {
        colors[i] = color;
    }
}

void RGBController_GeniusScorpionK7::DeviceUpdateLEDs()
{
    DeviceUpdateMode();
}

void RGBController_GeniusScorpionK7::DeviceUpdateZoneLEDs(int /*zone*/)
{
    DeviceUpdateMode();
}

void RGBController_GeniusScorpionK7::DeviceUpdateSingleLED(int /*led*/)
{
    DeviceUpdateMode();
}

void RGBController_GeniusScorpionK7::DeviceUpdateMode()
{
    const mode&             m = modes[active_mode];
    GeniusScorpionK7State   state;

    state.mode       = (unsigned char)m.value;
    state.brightness = (unsigned char)(4 - (m.brightness > 4 ? 4 : m.brightness));
    state.speed      = (unsigned char)((m.flags & MODE_FLAG_HAS_SPEED) ? m.speed : 4);
    state.count      = 1;
    memset(state.red,   0, sizeof(state.red));
    memset(state.green, 0, sizeof(state.green));
    memset(state.blue,  0, sizeof(state.blue));

    if((m.flags & MODE_FLAG_HAS_MODE_SPECIFIC_COLOR) && m.colors.size() > 0)
    {
        state.count = (unsigned char)(m.colors.size() > 7 ? 7 : m.colors.size());

        for(unsigned int c = 0; c < state.count; c++)
        {
            state.red[c]   = RGBGetRValue(m.colors[c]);
            state.green[c] = RGBGetGValue(m.colors[c]);
            state.blue[c]  = RGBGetBValue(m.colors[c]);
        }
    }
    else if(have_last_written)
    {
        state = last_written;
        state.mode       = (unsigned char)m.value;
        state.brightness = (unsigned char)(4 - (m.brightness > 4 ? 4 : m.brightness));
        state.speed      = (unsigned char)((m.flags & MODE_FLAG_HAS_SPEED) ? m.speed : 4);
    }

    ShowColor((state.mode == 0) ? ToRGBColor(0, 0, 0) : ToRGBColor(state.red[0], state.green[0], state.blue[0]));

    /*-----------------------------------------------------*\
    | Every write goes to the keyboard's memory: skip it if |
    | nothing changed                                       |
    \*-----------------------------------------------------*/
    if(have_last_written
    && last_written.mode       == state.mode
    && last_written.brightness == state.brightness
    && last_written.speed      == state.speed
    && last_written.count      == state.count
    && memcmp(last_written.red,   state.red,   7) == 0
    && memcmp(last_written.green, state.green, 7) == 0
    && memcmp(last_written.blue,  state.blue,  7) == 0)
    {
        return;
    }

    if(controller->WriteState(state))
    {
        last_written      = state;
        have_last_written = true;
    }
}
