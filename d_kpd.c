/*
 * File:   d_kpd.c
 * Author: Akki
 *
 * Created on 6 November, 2026, 12:05 PM
 */


#include <xc.h>
#include "d_kpd.h"

void init_digital_keypad(void)
{
    // Set Keypad Port as input 
    KEYPAD_PORT_DDR = KEYPAD_PORT_DDR | INPUT_LINES;
}

unsigned char read_digital_keypad(unsigned char mode)
{
    static unsigned char once = 1;
    static unsigned int hold_count = 0;
    static unsigned char pressed_key = ALL_RELEASED;
    static unsigned char long_sent = 0;
    unsigned char key = KEYPAD_PORT & INPUT_LINES;

    if (mode == LEVEL_DETECTION)
    {
        return KEYPAD_PORT & INPUT_LINES;
    }
    else
    {
        if (key == ALL_RELEASED)
        {
            once = 1;
            hold_count = 0;
            long_sent = 0;
            pressed_key = ALL_RELEASED;
        }
        else if ((key != ALL_RELEASED) && once)
        {
            once = 0;
            pressed_key = key;
            hold_count = 0;
            long_sent = 0;
            return KEYPAD_PORT & INPUT_LINES;
        }
        else if (key == pressed_key)
        {
            hold_count++;
            if (hold_count >= 50000 && long_sent == 0)
            {
                long_sent = 1;
                return pressed_key | 0x80;
            }
        }
    }
    return ALL_RELEASED;
}
