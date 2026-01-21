#include <xc.h>
#include <stdio.h>
 
#pragma config FOSC = HS, WDTE = OFF, PWRTE = OFF, BOREN = ON
#pragma config LVP = OFF, CPD = OFF, WRT = OFF, CP = OFF
 
#define _XTAL_FREQ 20000000
 
/* ===== LCD PIN DEFINITIONS ===== */
#define RS RD0
#define EN RD1
 
/* ===== LCD PROTOTYPES ===== */
void LCD_Init(void);
void LCD_Command(unsigned char);
void LCD_Char(unsigned char);
void LCD_String(const char *);
void LCD_SetCursor(char,char);
 
/* ===== GLOBALS ===== */
volatile unsigned int overflow_count = 0;
unsigned int frequency = 0;
char buffer[16];
 
/* ===== LCD FUNCTIONS ===== */
void LCD_Command(unsigned char cmd) {
    PORTD = (PORTD & 0x0F) | (cmd & 0xF0);
    RS = 0; EN = 1; __delay_us(5); EN = 0;
    PORTD = (PORTD & 0x0F) | (cmd << 4);
    EN = 1; __delay_us(5); EN = 0;
    __delay_ms(2);
}
 
void LCD_Char(unsigned char data) {
    PORTD = (PORTD & 0x0F) | (data & 0xF0);
    RS = 1; EN = 1; __delay_us(5); EN = 0;
    PORTD = (PORTD & 0x0F) | (data << 4);
    EN = 1; __delay_us(5); EN = 0;
    __delay_ms(2);
}
 
void LCD_String(const char *str) {
    while(*str) LCD_Char(*str++);
}
 
void LCD_SetCursor(char row, char col) {
    char pos[] = {0x80, 0xC0};
    LCD_Command(pos[row-1] + col - 1);
}
 
void LCD_Init(void) {
    TRISD = 0x00;
    __delay_ms(20);
    LCD_Command(0x02);
    LCD_Command(0x28);
    LCD_Command(0x0C);
    LCD_Command(0x06);
    LCD_Command(0x01);
}
 
/* ===== INTERRUPT ===== */
void __interrupt() isr(void) {
    if (INTCONbits.TMR0IF) {
        INTCONbits.TMR0IF = 0;
        overflow_count++;
    }
}
 
/* ===== MAIN ===== */
void main(void) {
 
    TRISC0 = 1;
    TRISC1 = 0;
    PORTC = 0;
 
    LCD_Init();
    LCD_SetCursor(1,1);
    LCD_String("Frequency Meter");
 
    T1CON = 0x00;
    T1CONbits.TMR1CS = 1;
    T1CONbits.T1SYNC = 1;
    T1CONbits.TMR1ON = 1;
 
    OPTION_REGbits.T0CS = 0;
    OPTION_REGbits.PSA  = 0;
    OPTION_REGbits.PS   = 0b111;
 
    INTCONbits.TMR0IE = 1;
    INTCONbits.GIE = 1;
 
    while(1) {
 
        TMR1H = 0;
        TMR1L = 0;
        overflow_count = 0;
 
        while (overflow_count < 76);
 
        T1CONbits.TMR1ON = 0;
        frequency = ((unsigned int)TMR1H << 8) | TMR1L;
 
        LCD_SetCursor(2,1);
        sprintf(buffer,"Freq:%u Hz",frequency);
        LCD_String("                ");
        LCD_SetCursor(2,1);
        LCD_String(buffer);
 
        PORTCbits.RC1 = 1;
        __delay_ms(200);
        PORTCbits.RC1 = 0;
 
        __delay_ms(800);
        T1CONbits.TMR1ON = 1;
    }
}