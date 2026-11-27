/*
 * File:   CBB.c
 * Author: Akki
 *
 * Created on 6 November, 2026, 12:41 PM
 */


#include <xc.h>
#include <stdio.h>
#include <string.h>
#include "adc.h"
#include "d_kpd.h"
#include "eeprom.h"
#include "i2c.h"
#include "clcd.h"
#include  "uart.h"
#include "RTC.h"
#include "CBB.h"


unsigned char time[9];
unsigned char log[11];
unsigned char pos = 0;
unsigned char sec , return_time;
volatile unsigned char menu_pos = 0;
unsigned char hour, min, sec;
unsigned char field = 0;
unsigned char new_pass[4];
unsigned char confirm_pass[4];

unsigned char *menu[] = {"view log","clear log","download log","set time","change password"};
static void get_time( )
{
    unsigned char clock_reg[3];
    // reading the time from REAL TIME CLOCK using addresses
    // they are in BCD format
    clock_reg[0] = read_ds1307(HOUR_ADDR);
    clock_reg[1] = read_ds1307(MIN_ADDR);
    clock_reg[2] = read_ds1307(SEC_ADDR);
    
        // calculating HOUR and stored in time
        time[0] = ((clock_reg[0]>>4) & 0x03) + '0';
        time[1] = (clock_reg[0] & 0x0F) + '0';

        clcd_putch(time[0], LINE2(0));
        clcd_putch(time[1], LINE2(1));
        clcd_putch(':', LINE2(2));

        //calculating minutes and stored intime 
        time[2] = ((clock_reg[1]>>4) & 0x07) + '0';
        time[3] = (clock_reg[1] & 0x0F) + '0';

        clcd_putch(time[2], LINE2(3));
        clcd_putch(time[3], LINE2(4));
        clcd_putch(':', LINE2(5));

        // calculating seconds and stored in time
        time[4] = ((clock_reg[2]>>4) & 0x07) + '0';
        time[5] = (clock_reg[2] & 0x0F) + '0';

        clcd_putch(time[4], LINE2(6));
        clcd_putch(time[5], LINE2(7));

        time[6] = '\0';
        }

void display_dashboard(unsigned char event[],unsigned char speed)
{
    // displaying the time , event  and speed on display
    clcd_print("TIME      EV SP",LINE1(0));
    get_time();
    clcd_print(event,LINE2(10));
    clcd_putch((speed/10) + '0' , LINE2(13));
    clcd_putch((speed%10) + '0' , LINE2(14));
}
// to store and write the event into the external eepromm
void log_car_event(unsigned char event[ ] , unsigned int speed)
{
    unsigned char addr;
    get_time();
    // copy the time to the log for first 6 bytes
    strncpy(log , time , 6);
    // copy the event from the 6 to 7 bytes
    strncpy(&log[6],event ,2 );
    // copy the speed to the log 
    log[8] = (speed / 10 ) + '0';
    log[9] = (speed % 10 ) +'0';
    log[10] = '\0';
    
    // for every log it is consuming 10 bytes 
    if (pos++ == 10 )
        pos = 0;
    addr = pos *10 ;
    // writting into the eeprom
    eeprom_write_string(addr,log);
}


unsigned char check_password(unsigned char key, unsigned char reset_flag)
{
    static unsigned char saved_password[5];
    static unsigned char user_password[5];
    static unsigned char i = 0, attempts = 3;
    
    if(reset_flag == RESET_PASSWORD)
    {
        // reading the password from external EEPROM
        for(int j = 0; j < 4; j++)
        {
            saved_password[j] = read_external_eeprom(PASS_ADDR + j);
        }
        saved_password[4] = '\0';

        /* at start if the eeprom is null or empty then a 
         * static password is store in saved password "1100" and write to eeprom*/
        if(saved_password[0] == 0xFF || saved_password[0] == '\0')
        {
            saved_password[0] = '1';
            saved_password[1] = '1';
            saved_password[2] = '0';
            saved_password[3] = '0';
            saved_password[4] = '\0';
            for(int j = 0; j < 4; j++)
            {
                write_external_eeprom(PASS_ADDR + j, saved_password[j]);
                __delay_ms(10);
            }
        }

        for(i = 0; i < 5; i++)
        {
            user_password[i] = '\0';
        }
        return_time = 5;
        i = 0;
        key = ALL_RELEASED;
    }
    // for calculating 5 seconds ( if nothing is entered in 5 seconds then it is return back )
    if(return_time == 0)
    {
        return RETURN_BACK;
    }

    if(i < 4)
    {
        //SW4 and SW5 are used for password digits 
        if(key == SW4)
        {
            clcd_putch('*', LINE2(i));
            user_password[i++] = '1';
            return_time = 5;
            __delay_ms(100);
        }
        else if(key == SW5)
        {
            clcd_putch('*', LINE2(i));
            user_password[i++] = '0';
            return_time = 5;
            __delay_ms(100);
        }
    }
    
    // after entering 4 digits
    if(i == 4)
    {
        user_password[i] = '\0';
        i = 0;
        
        // compare the entered password with saved password
        // if it is true return login success and make atepts as 3
        if(strcmp(user_password, saved_password) == 0)
        {
            attempts = 3; 
            return LOGIN_SUCCESS;
        }
        // for false condition
        else
        {
            //reduce the attempts and display the attempts
            attempts--;
            clear_display();
            clcd_print("WRONG PASSWORD", LINE1(0));
            clcd_putch(attempts + '0', LINE2(0));
            clcd_print("ATTEMPTS LEFT", LINE2(1));
            return_time = 5;
            __delay_ms(1500);
            // if attempts becomes 0
            if(attempts == 0)
            {
                // then block the screen for 90 seconds
                sec = 90;
                clear_display();
                clcd_print("YOU ARE BLOCKED", LINE1(0));
                clcd_print("WAIT FOR 90 SEC", LINE2(0));
                
                // sec is decrement using timer in isr
                // to display the sec in display continuously
                while(sec)
                {
                    clcd_putch((sec / 10) + '0', LINE2(9));
                    clcd_putch((sec % 10) + '0', LINE2(10));
                    __delay_ms(100);
                }
                // after 90 seconds blocked
                attempts = 3;
                clear_display();
                clcd_print("ENTER PASSWORD", LINE1(0));
            }
            return WRONG_PASS;
        }
    }
    return 0;
}

//displaying menu screen
unsigned char menu_screen(unsigned char k , unsigned char reset_flag )
{
    // initially menu positon is 0
    if(reset_flag == RESET_MENU)
    {
        menu_pos = 0;
        clear_display();
    }
    // SW4 s for incrementing the menu positon
    if(k == SW4 )
    {
        clear_display();
        if(menu_pos < 4)
            menu_pos++;
        __delay_ms(150);
    }
    // SW3 is for decrementing the menu position
    if(k == SW3)
    {
        clear_display();
        if(menu_pos > 0)
            menu_pos--;
        __delay_ms(150);
    }
    clcd_putch('*', LINE1(0));
    // displaying options on screen
    clcd_print(menu[menu_pos], LINE1(2));

    if(menu_pos < 4)
        clcd_print(menu[menu_pos + 1], LINE2(2));
    else
        clcd_print("                ", LINE2(0));
    
    // returning menu positon
    return menu_pos;
}
unsigned char view_log_screen(unsigned char key, unsigned char reset_flag)
{
    static unsigned char log_pos = 0;
    unsigned char log_data[11];
    unsigned char i, addr;

    if(reset_flag == RESET_VIEW_LOG)
    {
        log_pos = 0;
        clear_display();
    }
    
    // if SW4 is pressed then increment the log position
    if(key == SW4 || key == L_SW4)
    {
        if(log_pos < 9)
            log_pos++;
        __delay_ms(150);
    }
    
    // if SW5 is pressed then decrement the log position
    if(key == SW5 || key == L_SW5)
    {
        if(log_pos > 0)
            log_pos--;
        __delay_ms(150);
    }
    
    // read the data from the address 0XAA
    addr = (log_pos + 1) * 10;
    if(addr > 100)
        addr = 0;

    // readinf from the external eeprom
    for(i = 0; i < 10; i++)
    {
        log_data[i] = read_external_eeprom(addr + i);
    }
    log_data[10] = '\0';

    // if there is no data is stored then displaying NO LOGS
    if(log_data[0] == 0xFF || log_data[0] == '\0')
    {
        clear_display();
        clcd_print("NO LOGS", LINE1(0));
        clcd_print("                ", LINE2(0));
    }
    else
    {
        clcd_print("TIME     EV  SP",LINE1(0));
        clcd_putch(log_data[0], LINE2(0));
        clcd_putch(log_data[1], LINE2(1));
        clcd_putch(':', LINE2(2));
        clcd_putch(log_data[2], LINE2(3));
        clcd_putch(log_data[3], LINE2(4));
        clcd_putch(':', LINE2(5));
        clcd_putch(log_data[4], LINE2(6));
        clcd_putch(log_data[5], LINE2(7));
        clcd_putch(log_data[6], LINE2(10));
        clcd_putch(log_data[7], LINE2(11));
        clcd_putch(log_data[8], LINE2(14));
        clcd_putch(log_data[9], LINE2(15));
    }
      
    return 0;
}

// clearing all saved logs 
void clear_log(void)
{
    // clear the data from the adress 0XAA 
    // make it as empty 
    for(unsigned char i = 10; i <= 100; i++)
    {
        write_external_eeprom(i, 0xFF);
    }
}

// downloading logs and displauing on the tera term
void download_log(void)
{
    unsigned char i, j, addr;
    unsigned char log_data[11];

    // displaying heading 
    uart_puts("----- CAR BLACK BOX LOGS -----\r\n");
    uart_puts("No.  TIME      EVENT  SPEED\r\n");
    uart_puts("------------------------------\r\n");

    // reading from the log addresses
    for(j = 0; j < 10; j++)
    {
        addr = (j + 1) * 10;

        // reading the data from the log
        for(i = 0; i < 10; i++)
        {
            log_data[i] = read_external_eeprom(addr + i);
        }

        // if it is not containing any information then continue to next
        if(log_data[0] == 0xFF || log_data[0] == '\0')
            continue;

        // for serial number
        uart_putchar(j + '1');
        uart_putchar('.');
        uart_putchar(' ');
        uart_putchar(' ');

        // dsiplaying the time 
        uart_putchar(log_data[0]);
        uart_putchar(log_data[1]);
        uart_putchar(':');
        uart_putchar(log_data[2]);
        uart_putchar(log_data[3]);
        uart_putchar(':');
        uart_putchar(log_data[4]);
        uart_putchar(log_data[5]);
        uart_putchar(' ');
        uart_putchar(' ');

        // displaying the event
        uart_putchar(log_data[6]);
        uart_putchar(log_data[7]);
        uart_putchar(' ');
        uart_putchar(' ');

        // displaying the speed
        uart_putchar(log_data[8]);
        uart_putchar(log_data[9]);
        uart_puts("\r\n");
        __delay_ms(50);
    }
    // after displaying all logs then display download omplete message
    uart_puts("------------------------------\r\n");
    uart_puts("DOWNLOAD COMPLETE\r\n");
}

// setting the time 
void set_time_screen(unsigned char key, unsigned char reset_flag)
{
    // initially all flags are reset to zero
    if(reset_flag == RESET_SET_TIME)
    {
        hour = 0;
        min = 0;
        sec = 0;
        field = 0;
        clear_display();
        clcd_print("Time (HH:MM:SS)", LINE1(0));
    }
    
    //SW4 is used to increase the time on selected field
    if(key == SW4)
    {
        // hour
        if(field == 0)
        {
            hour++;
            if(hour > 23) 
                hour = 0;
        }
        // minutes
        else if(field == 1)
        {
            min++;
            if(min > 59) 
                min = 0;
        }
        //seconds
        else if(field == 2)
        {
            sec++;
            if(sec > 59) 
                sec = 0;
        }
    }

    //SW3 is for changing the field
    if(key == SW3)
    {
        key = ALL_RELEASED;
        field++;
        if(field > 2) field = 0;
    }

    // display the time on screen
    clcd_putch(hour / 10 + '0', LINE2(0));
    clcd_putch(hour % 10 + '0', LINE2(1));
    clcd_putch(':', LINE2(2));
    clcd_putch(min / 10 + '0', LINE2(3));
    clcd_putch(min % 10 + '0', LINE2(4));
    clcd_putch(':', LINE2(5));
    clcd_putch(sec / 10 + '0', LINE2(6));
    clcd_putch(sec % 10 + '0', LINE2(7));

    
}

// save the time to the external eeprom
void save_time(void)
{
    write_ds1307(0x02, ((hour / 10) << 4) | (hour % 10));
    write_ds1307(0x01, ((min / 10) << 4) | (min % 10));
    write_ds1307(0x00, ((sec / 10) << 4) | (sec % 10));
}
unsigned char change_password_screen(unsigned char key, unsigned char reset_flag)
{
    static unsigned char new_pass[5];
    static unsigned char confirm_pass[5];
    static unsigned char i = 0;
    static unsigned char step = 0; // 0 - new_pass
                                    // 1 - confirm_pass

    if(reset_flag == RESET_PASSWORD)
    {
        i = 0;
        step = 0;
        // initially make the both passwords are null 
        for(int j = 0; j < 5; j++)
        {
            new_pass[j] = '\0';
            confirm_pass[j] = '\0';
        }
        // display the NEW PASSWORD on the 
        clear_display();
        clcd_print("NEW PASSWORD", LINE1(0));
        key = ALL_RELEASED;
    }

    if(i < 4)
    {
        if(step == 0)
        {
            if( key == SW4 )
            {
                clcd_putch('*', LINE2(i));
                new_pass[i++] = '1';
            }
            else if( key == SW5)
            {
                clcd_putch('*', LINE2(i));
                new_pass[i++] = '0';
            }
        }
        else
        {
            if( key == SW4 )
            {
               clcd_putch('*', LINE2(i));
               confirm_pass[i++] = '1';
            }
            else if( key == SW5)
            {
                clcd_putch('*', LINE2(i));
                confirm_pass[i++] = '0';
            }
        }

    }
    
    // after entering the 4 digits then again ask for confirming password
    if(i == 4)
    {
        i = 0;

        if(step == 0)
        {
            new_pass[4] = '\0';
            step = 1;
            // for confirming password
            clear_display();
            clcd_print("CONFIRM PASSWORD", LINE1(0));
            key = ALL_RELEASED;
        }
        else
        {
            confirm_pass[4] = '\0';

            // if the both entered passwords are matched then 
            // write the new password to the exteranl eeprom 
            if(strcmp(new_pass, confirm_pass) == 0)
            {
                for(int j = 0; j < 4; j++)
                {
                    write_external_eeprom(PASS_ADDR + j, new_pass[j]);
                }
                return LOGIN_SUCCESS;
            }
            // if not match both entered passwords
            else
            {
                i = 0;
                step = 0;
                clear_display();
                clcd_print("MISMATCH", LINE1(0));
                __delay_ms(1500);
                return WRONG_PASS;
            }
        }
    }
    return ALL_RELEASED;

}