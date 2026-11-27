#include <xc.h>
#include "timer.h"
#include "CBB.h"
#include "d_kpd.h"
#pragma config WDTE = OFF

extern unsigned char sec , return_time , login_timer;
unsigned int count;
unsigned char ch;
    
void __interrupt() isr()
{
    if( TMR2IF == 1)
    {
        // for every 1 second
        if(++count == 20000)
        {
            count = 0;

            if(sec > 0)
                sec--;

            if(return_time > 0)
                return_time--;

            if(login_timer > 0)
                login_timer--;
        }
        TMR2IF = 0;
    }
    // for uart
    if (RCIF == 1)
    {
        if (OERR == 1)
            OERR = 0;
        
        ch = RCREG;
        
        RCIF = 0;
    }
}