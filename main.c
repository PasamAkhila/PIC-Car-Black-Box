/*
 * File:   main.c
 * Author: Akki
 * Created on 6 November, 2026, 12:18 PM
 */
#include <xc.h>
#include <stdio.h>
#include <string.h>
#include "adc.h"
#include "d_kpd.h"
#include "i2c.h"
#include "eeprom.h"
#include "timer.h"
#include "uart.h"
#include "clcd.h"
#include "RTC.h"
#include "CBB.h"

#pragma config WDTE = OFF

volatile unsigned screen_flag = DASHBOARD_SCREEN;
volatile unsigned char key ;
extern unsigned char menu_pos ;
volatile unsigned char login_timer = 0;
volatile unsigned char login_flag = 0;

static void init_config(void) 
{
    init_clcd();
    init_adc();
    init_digital_keypad();
    init_timer2();
    init_i2c(100000);
    init_uart(9600);
    init_ds1307();
    GIE = 1;
    PEIE = 1;
}

void main(void) 
{
    init_config();
    unsigned char gr = 0,attempts;
    unsigned char *gear[] = { "ON","G1" , "G2" , "G3" , "G4" , "GN" , "GR"};
    unsigned char reset_flag = RESET_NOTHING;
    unsigned int speed , flag;
    unsigned char event[3] = "ON";
    while (1) 
    {
        // speed is reading from the potentiometer usind adc in the range(0 - 100))
        speed = (read_adc( ) / 10 );
        if( speed > 100)
            speed = 99;
        key = read_digital_keypad(STATE);
           
        // initially the screen is DASHBOARD_SCREEN
        if(screen_flag == DASHBOARD_SCREEN)
        {
            // SW1 , SW2 are used for incrementing and decrementing the gears
            if(key == SW1 )
            {
                if(gr < 5 )
                    gr++;
                // copy and store the event 
                strcpy(event , gear[gr]);
                log_car_event(event,speed);
            }
            else if(key == SW2)
            {
               if(gr > 0 )
                    gr--;
                // copy and store the event 
                strcpy(event , gear[gr]);
                log_car_event(event,speed);
            }
            else if(key == SW3 )
            {
                // SW3 is used for collision indication
                strcpy(event , "C ");
                log_car_event(event,speed);
            }
        }

        // while in DASHBOARD SREEN either entered SW4 OR SW5 it will change to PASSWORD SCREEN
        if((key == SW4 || key == SW5) && screen_flag == DASHBOARD_SCREEN)
        {
            //screen flag is changed into the password_screen
            screen_flag = PASSWORD_SCREEN;
            clear_display();
            clcd_print("ENTER PASSWORD", LINE1(0));
            // timer is on for the seconds calculate for returning and blocking in checking password
            TMR2ON = 1;
            // initialy the reset_flag is RESET_PASSWORD in checking password function
            reset_flag = RESET_PASSWORD;
        }
        
        // long key press is for to open the options in manu screen
        else if((screen_flag == MAIN_MENU_SCREEN) && key == L_SW5)    
        { 
            // based on menu position
            switch(menu_pos)
            {
                // for view logs
                case 0:
                    screen_flag = VIEW_LOG_SCREEN;
                    reset_flag = RESET_VIEW_LOG;
                    break;
                // for clear logs
                case 1:
                    screen_flag = CLEAR_LOG_SCREEN;
                    clear_display();
                    break;
                // for download logs through UART
                case 2:
                    screen_flag = DOWNLOAD_LOG_SCREEN;
                    clear_display();
                    break;
                // setting the time 
                case 3:
                    screen_flag = SET_TIME_SCREEN;
                    reset_flag = RESET_SET_TIME;
                    clear_display();
                    key = ALL_RELEASED;
                    break;
                // for setting up new password
                case 4:
                    screen_flag = CHANGE_PASSWORD_SCREEN;
                    reset_flag = RESET_PASSWORD;
                    clear_display();
                    break;
            }
            
        }
        
        // after sucessfull login wait for 5 seconds and move to menu screen 
        if(login_flag == 1 && login_timer == 0)
        {
            login_flag = 0;
            // changing the screen flag to menu screen and resetiing the flag to reset_menu
            screen_flag = MAIN_MENU_SCREEN;
            reset_flag = RESET_MENU;
            clear_display();
        }

        
        // checking for screen flag cases
        // based on the screen flag calling the functions
        switch(screen_flag)
        {
            // display the dashboard screen
            case DASHBOARD_SCREEN:
                display_dashboard(event,speed);
                break;
            
            // for password checking
            case PASSWORD_SCREEN:
                // calling the password and checking and collecting the returning value
                switch(check_password(key, reset_flag))
                {
                    // if nothing is entered within 5 seconds then go back to the DASHBOARD SCREEN 
                    case RETURN_BACK:
                        clear_display();
                        screen_flag = DASHBOARD_SCREEN;
                        // timer is off in the DASHBOARD SREEN
                        TMR2ON = 0;
                        break;
                    // if the password is correct
                   case LOGIN_SUCCESS:
                        clear_display();
                        // display login successfull
                        clcd_print("LOGIN SUCCESSFULL", LINE1(0));
                        clcd_print("OPENING MENU",LINE2(0));
                        // to stay 5 seconds in the PASSWORD SCREEN
                        login_timer = 2;
                        login_flag = 1;
                        // timer is on for 5 seconds
                        TMR2ON = 1;
                        break;
                    // when the password is wrong 
                    case WRONG_PASS:
                        screen_flag = PASSWORD_SCREEN;
                        reset_flag = RESET_PASSWORD; 
                        clear_display();
                        clcd_print("ENTER PASSWORD", LINE1(0));
                        break;
                }
                reset_flag = RESET_NOTHING;
                break;
            
            // displaying main menu 
            case MAIN_MENU_SCREEN:
               menu_pos = menu_screen(key , reset_flag);
               reset_flag = RESET_NOTHING;
                break;
            
            // option 1 - view logs 
            case VIEW_LOG_SCREEN:
                view_log_screen(key, reset_flag);
                reset_flag = RESET_NOTHING;
                if(key == SW3)
                {
                    screen_flag = MAIN_MENU_SCREEN;
                    clear_display( );
                }
                break;
            
            // option 2 - clear the logs
            case CLEAR_LOG_SCREEN:
                clear_log( );
                clcd_print("LOGS CLEARD",LINE1(0));
                clcd_print("SUCCESSFULLY",LINE2(0));
                
                __delay_ms(1000); 
                clear_display();
                // after the logs are cleared return to the menu screen
                screen_flag = MAIN_MENU_SCREEN;
                reset_flag = RESET_MENU;
                break;
                
            // option 3 - download logs
            case DOWNLOAD_LOG_SCREEN:
                download_log();__delay_ms(1000);
                clcd_print("DOWNLOADED", LINE1(0));
                clcd_print("LOGS IN UART",LINE2(0));
                __delay_ms(500);
                // after the download logs return to the menu screen
                clear_display();
                screen_flag = MAIN_MENU_SCREEN;
                reset_flag = RESET_MENU;
                break; 
                
            // option 4 - setting the time 
            case SET_TIME_SCREEN:
                // after setting the time and long press the switch 5 to save data
                
                if(key == L_SW5) 
                {
                    save_time();
                    clear_display();
                    clcd_print("TIME SAVED", LINE1(0));
                    __delay_ms(1000);
                    clear_display();
                    screen_flag = MAIN_MENU_SCREEN;
                    reset_flag = RESET_MENU;
                }
                else 
                {
                    set_time_screen(key, reset_flag);
                    reset_flag = RESET_NOTHING;
                }
                break;
                
            // setting the new password
            case CHANGE_PASSWORD_SCREEN:
                switch(change_password_screen(key, reset_flag))
                {
                    // time out - return to the main menu 
                    case RETURN_BACK:
                        clear_display();
                        screen_flag = MAIN_MENU_SCREEN;
                        reset_flag = RESET_MENU;
                        break;

                    // passord is changed and return to the menu
                    case LOGIN_SUCCESS:
                        clear_display();
                        clcd_print("PASSWORD CHANGED", LINE1(0));
                        __delay_ms(1500);
                        clear_display();
                        screen_flag = MAIN_MENU_SCREEN;
                        reset_flag = RESET_MENU;
                        break;

                    // password is wrong
                    case WRONG_PASS:
                        clear_display();
                        screen_flag = CHANGE_PASSWORD_SCREEN;
                        reset_flag = RESET_PASSWORD;
                        break;
                }
                reset_flag = RESET_NOTHING;
                break;
            }

    }
 }