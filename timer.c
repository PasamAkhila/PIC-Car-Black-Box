/*
 * File:   timer.c
 * Author: Akki
 *
 * Created on 6 November, 2026, 12:05 PM
 */


#include <xc.h>
#include "timer.h"
#pragma config WDTE = OFF

void init_timer2( )
{
    TMR2ON = 0;
    PR2 = 250;
    TMR2IE = 1;
    TMR2IF = 0;
}