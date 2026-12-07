/*---------------------------------------------------------*\
| GeniusScorpionK7Controller.cpp                            |
|                                                           |
|   Driver for the Genius Scorpion K7 keyboard (0458:6013)  |
|                                                           |
|   Protocol notes: Brage Dorin (nirodg/scorpion-keyboard,  |
|   MIT) and USB captures of the vendor software            |
|                                                           |
|   This file is part of the OpenRGB project                |
|   SPDX-License-Identifier: GPL-2.0-or-later               |
\*---------------------------------------------------------*/

#include <chrono>
#include <cstring>
#include <thread>
#include "GeniusScorpionK7Controller.h"
#include "StringUtils.h"

using namespace std::chrono_literals;

#define K7_REPORT_ID        0x07
#define K7_REPORT_LEN       8
#define K7_OP_MEMORY        0x18
#define K7_OP_RELEASE       0x20

#define K7_HEADER_ADDR      0xD0        /* E1 1E baseLo baseHi ...      */
#define K7_LED_RECORD_OFF   0x18        /* LED record, from base        */
#define K7_PALETTE_SLOT     5           /* Slot the vendor app uses for */
                                        /* a single fixed colour        */
#define K7_PALETTE_ADDR     (1 + 2 * K7_PALETTE_SLOT)

GeniusScorpionK7Controller::GeniusScorpionK7Controller(hid_device* dev_handle, const hid_device_info& info, std::string dev_name)
{
    dev         = dev_handle;
    location    = info.path;
    name        = dev_name;
    base        = 0;
}

GeniusScorpionK7Controller::~GeniusScorpionK7Controller()
{
    hid_close(dev);
}

std::string GeniusScorpionK7Controller::GetDeviceLocation()
{
    return("HID: " + location);
}

std::string GeniusScorpionK7Controller::GetNameString()
{
    return(name);
}

std::string GeniusScorpionK7Controller::GetSerialString()
{
    wchar_t serial_string[128];
    int ret = hid_get_serial_number_string(dev, serial_string, 128);

    if(ret != 0)
    {
        return("");
    }

    return(StringUtils::wstring_to_string(serial_string));
}

/*---------------------------------------------------------*\
| Feature report 7, 8 bytes:                                |
|   07 op cmd index addrLo addrHi data last                 |
\*---------------------------------------------------------*/
bool GeniusScorpionK7Controller::SetFeature(unsigned char op, unsigned char cmd, unsigned char index, unsigned short addr, unsigned char data, unsigned char last)
{
    unsigned char buf[K7_REPORT_LEN];

    buf[0] = K7_REPORT_ID;
    buf[1] = op;
    buf[2] = cmd;
    buf[3] = index;
    buf[4] = (unsigned char)(addr & 0xFF);
    buf[5] = (unsigned char)(addr >> 8);
    buf[6] = data;
    buf[7] = last;

    return(hid_send_feature_report(dev, buf, K7_REPORT_LEN) == K7_REPORT_LEN);
}

bool GeniusScorpionK7Controller::GetFeatureByte(unsigned char* value)
{
    unsigned char buf[K7_REPORT_LEN];

    memset(buf, 0, sizeof(buf));
    buf[0] = K7_REPORT_ID;

    if(hid_get_feature_report(dev, buf, K7_REPORT_LEN) < 2)
    {
        return(false);
    }

    *value = buf[1];
    return(true);
}

/*---------------------------------------------------------*\
| Read 8 bytes: stage the length, select, then read each    |
| byte. The sequence follows the vendor software.           |
\*---------------------------------------------------------*/
bool GeniusScorpionK7Controller::ReadBlock(unsigned short addr, unsigned char* out)
{
    const unsigned char n = 8;

    for(unsigned char i = 0; i < n; i++)
    {
        if(!SetFeature(K7_OP_MEMORY, 0x03, i, addr, 0x00, n - 1))
        {
            return(false);
        }
    }

    std::this_thread::sleep_for(1ms);

    if(!SetFeature(K7_OP_MEMORY, 0x00, 0x00, addr, 0x00, 0x00))
    {
        return(false);
    }

    std::this_thread::sleep_for(1ms);

    for(unsigned char i = 0; i < n; i++)
    {
        if(!SetFeature(K7_OP_MEMORY, 0x05, i, addr, 0x00, n - 1))
        {
            return(false);
        }

        std::this_thread::sleep_for(1ms);

        if(!GetFeatureByte(&out[i]))
        {
            return(false);
        }
    }

    std::this_thread::sleep_for(1ms);

    return(SetFeature(K7_OP_MEMORY, 0x01, 0x00, 0x0000, 0x00, 0x00));
}

/*---------------------------------------------------------*\
| Write 8 bytes: stage, commit (09), end (01)               |
\*---------------------------------------------------------*/
bool GeniusScorpionK7Controller::WriteBlock(unsigned short addr, const unsigned char* data)
{
    const unsigned char n = 8;

    for(unsigned char i = 0; i < n; i++)
    {
        if(!SetFeature(K7_OP_MEMORY, 0x03, i, addr, data[i], n - 1))
        {
            return(false);
        }
    }

    std::this_thread::sleep_for(2ms);

    if(!SetFeature(K7_OP_MEMORY, 0x09, 0x00, addr, 0x00, n - 1))
    {
        return(false);
    }

    std::this_thread::sleep_for(10ms);

    return(SetFeature(K7_OP_MEMORY, 0x01, 0x00, addr, 0x00, 0x00));
}

bool GeniusScorpionK7Controller::FindBase()
{
    unsigned char header[8];

    if(!ReadBlock(K7_HEADER_ADDR, header))
    {
        return(false);
    }

    /*-----------------------------------------------------*\
    | Unknown firmware layout: do not touch anything        |
    \*-----------------------------------------------------*/
    if(header[0] != 0xE1 || header[1] != 0x1E)
    {
        return(false);
    }

    base = (unsigned short)(header[2] | (header[3] << 8));

    return(base != 0);
}

/*---------------------------------------------------------*\
| After any memory access the keyboard stops typing until   |
| "apply" is sent. Always finish with apply, then release.  |
\*---------------------------------------------------------*/
void GeniusScorpionK7Controller::EndSession(bool memory_used)
{
    if(memory_used)
    {
        SetFeature(K7_OP_MEMORY, 0x11, 0x00, 0x0000, 0x00, 0x00);
        std::this_thread::sleep_for(10ms);
        SetFeature(K7_OP_MEMORY, 0x00, 0x00, 0x0000, 0x00, 0x00);
    }

    SetFeature(K7_OP_RELEASE, 0x00, 0x00, 0x0000, 0x00, 0x00);
}

/*---------------------------------------------------------*\
| Colours are stored inverted (0 = on) with 16 levels.      |
| Slot bytes: (15-R)<<4 | (15-B)   and   X<<4 | (15-G)      |
\*---------------------------------------------------------*/
static unsigned char ToLevel(unsigned char v)
{
    return((unsigned char)(15 - ((v * 15 + 127) / 255)));
}

static unsigned char FromLevel(unsigned char n)
{
    return((unsigned char)(((15 - (n & 0x0F)) * 255 + 7) / 15));
}

bool GeniusScorpionK7Controller::ReadState(GeniusScorpionK7State& state)
{
    unsigned char led[8];
    unsigned char pal[16];
    bool          ok = FindBase();

    if(ok)
    {
        ok = ReadBlock(base + K7_LED_RECORD_OFF, led) && ReadBlock(base, pal) && ReadBlock(base + 8, pal + 8);
    }

    EndSession(true);

    if(!ok)
    {
        return(false);
    }

    state.mode       = led[1] & 0x0F;
    state.brightness = (led[0] >> 3) & 0x07;
    state.speed      = led[0] & 0x07;
    state.count      = 0;

    /*-----------------------------------------------------*\
    | Colours = palette slots enabled in the mask (byte 2)  |
    \*-----------------------------------------------------*/
    for(int k = 0; k < 7; k++)
    {
        if(led[2] & (1 << k))
        {
            const unsigned char* slot = &pal[1 + 2 * k];

            state.red[state.count]   = FromLevel(slot[0] >> 4);
            state.blue[state.count]  = FromLevel(slot[0]);
            state.green[state.count] = FromLevel(slot[1]);
            state.count++;
        }
    }

    if(state.count == 0)
    {
        state.count    = 1;
        state.red[0]   = 255;
        state.green[0] = 0;
        state.blue[0]  = 0;
    }

    return(true);
}

bool GeniusScorpionK7Controller::WriteState(const GeniusScorpionK7State& state)
{
    unsigned char led[8];
    unsigned char pal[16];
    bool          ok = FindBase();

    if(ok)
    {
        ok = ReadBlock(base + K7_LED_RECORD_OFF, led) && ReadBlock(base, pal) && ReadBlock(base + 8, pal + 8);
    }

    if(ok)
    {
        unsigned char new_led[8];
        unsigned char new_pal[16];
        unsigned char mask = 0;
        int           n    = (state.count < 1) ? 1 : (state.count > 7 ? 7 : state.count);

        memcpy(new_led, led, 8);
        memcpy(new_pal, pal, 16);

        /*-------------------------------------------------*\
        | One colour: slot 5 like the vendor software.      |
        | Several: slots 0..n-1. Mask = enabled slots.      |
        \*-------------------------------------------------*/
        for(int i = 0; i < n; i++)
        {
            int k = (n == 1) ? K7_PALETTE_SLOT : i;
            unsigned char* slot = &new_pal[1 + 2 * k];

            slot[0] = (unsigned char)((ToLevel(state.red[i]) << 4) | ToLevel(state.blue[i]));
            slot[1] = (unsigned char)((slot[1] & 0xF0) | ToLevel(state.green[i]));
            mask   |= (unsigned char)(1 << k);
        }

        new_led[0] = (unsigned char)((led[0] & 0xC0) | ((state.brightness & 0x07) << 3) | (state.speed & 0x07));
        new_led[1] = (unsigned char)((led[1] & 0xF0) | (state.mode & 0x0F));
        new_led[2] = 0x80 | mask;

        if(memcmp(new_pal, pal, 8) != 0)
        {
            ok = WriteBlock(base, new_pal);
        }

        if(ok && memcmp(new_pal + 8, pal + 8, 8) != 0)
        {
            ok = WriteBlock(base + 8, new_pal + 8);
        }

        if(ok && memcmp(new_led, led, 8) != 0)
        {
            ok = WriteBlock(base + K7_LED_RECORD_OFF, new_led);
        }
    }

    EndSession(true);

    return(ok);
}
