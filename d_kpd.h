#ifndef DIGITAL_KEYPAD_H
#define	DIGITAL_KEYPAD_H

#define LEVEL_DETECTION         0
#define LEVEL                   0

#define STATE_DETECTION         1
#define STATE                   1

#define KEYPAD_PORT             PORTB
#define KEYPAD_PORT_DDR         TRISB

#define INPUT_LINES  0xFF

#define SW1  0xFE
#define SW2  0xFD
#define SW3  0xFB
#define SW4  0xF7
#define SW5  0xEF 

#define L_SW4       (0XF7 | 0X80)
#define L_SW5       (0XEF | 0X80)
#define ALL_RELEASED            INPUT_LINES

unsigned char read_digital_keypad(unsigned char mode);
void init_digital_keypad(void);

#endif	/* DIGITAL_KEYPAD_H */
