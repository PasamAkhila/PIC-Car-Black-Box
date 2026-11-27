#ifndef CBB_H
#define CBB_H


#define DASHBOARD_SCREEN      0X01
#define PASSWORD_SCREEN       0X02
#define MAIN_MENU_SCREEN      0X03
#define VIEW_LOG_SCREEN       0X04
#define SET_TIME_SCREEN       0X05
#define CHANGE_PASSWORD_SCREEN  0X06
#define CLEAR_LOG_SCREEN        0X07
#define DOWNLOAD_LOG_SCREEN     0X08

#define RESET_NOTHING           0X00
#define RESET_PASSWORD          0XF1

#define RETURN_BACK             0XAA
#define LOGIN_SUCCESS           0XFE
#define WRONG_PASS              0XF3
#define RESET_VIEW_LOG          0xF4
#define RESET_MENU              0XF2
#define RESET_SET_TIME          0XF5

#define PASS_ADDR               0XF6
          

void display_dashboard(unsigned char event[],unsigned char speed);
void log_car_event(unsigned char event[ ] , unsigned int speed);
unsigned char check_password(unsigned char key , unsigned char reset_flag );
unsigned char menu_screen(unsigned char k , unsigned char reset_flag);
unsigned char view_log_screen(unsigned char key, unsigned char reset_flag);
void clear_log(void);
void download_log(void);
void set_time_screen(unsigned char key, unsigned char reset_flag);
void save_time(void);
unsigned char change_password_screen(unsigned char key, unsigned char reset_flag);
#endif