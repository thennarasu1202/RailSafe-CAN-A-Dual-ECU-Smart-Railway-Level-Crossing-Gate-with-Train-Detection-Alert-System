#ifndef LCD_HEADER_H
#define LCD_HEADER_H

#include <LPC21xx.H>
#include "header.h"

#define RS (1<<20)
#define EN (1<<21)

#define D4 (1<<22)
#define D5 (1<<23)
#define D6 (1<<24)
#define D7 (1<<25)

#define DM (D4|D5|D6|D7)


void LCD_WRITE(unsigned char data);

void LCD_INIT(void);

void LCD_CMD(unsigned char cmd);

void LCD_DATA(unsigned char data);

void LCD_STR(char *s);

void LCD_INTEGER(int n);


void LCD_WRITE(unsigned char data)
{
    IOCLR1 = DM;

    if(data & 0x01)
        IOSET1 = D4;

    if(data & 0x02)
        IOSET1 = D5;

    if(data & 0x04)
        IOSET1 = D6;

    if(data & 0x08)
        IOSET1 = D7;

    IOSET1 = EN;

    delay_ms(1);

    IOCLR1 = EN;

    delay_ms(1);
}


void LCD_CMD(unsigned char cmd)
{
    IOCLR1 = RS;

    LCD_WRITE((cmd >> 4) & 0x0F);

    LCD_WRITE(cmd & 0x0F);

    delay_ms(2);
}


void LCD_DATA(unsigned char data)
{
    IOSET1 = RS;

    LCD_WRITE((data >> 4) & 0x0F);

    LCD_WRITE(data & 0x0F);

    delay_ms(1);
}


void LCD_INIT(void)
{
    PINSEL2 &= ~(1<<3);

    IODIR1 |= RS|EN|DM;

    IOCLR1 = RS|EN|DM;

    delay_ms(20);

    IOCLR1 = RS;

    LCD_WRITE(0x03);

    delay_ms(5);

    LCD_WRITE(0x03);

    delay_ms(2);

    LCD_WRITE(0x03);

    delay_ms(2);

    LCD_WRITE(0x02);

    delay_ms(2);

    LCD_CMD(0x28);

    LCD_CMD(0x0C);

    LCD_CMD(0x06);

    LCD_CMD(0x01);

    delay_ms(5);
}


void LCD_STR(char *s)
{
    while(*s)
    {
        LCD_DATA(*s++);
    }
}


void LCD_INTEGER(int n)
{
    char arr[10];

    int i = 0;

    if(n == 0)
    {
        LCD_DATA('0');

        return;
    }

    if(n < 0)
    {
        LCD_DATA('-');

        n = -n;
    }

    while(n > 0)
    {
        arr[i++] = n % 10;

        n = n / 10;
    }

    while(i > 0)
    {
        LCD_DATA(arr[--i] + 48);
    }
}

#endif