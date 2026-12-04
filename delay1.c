#include <LPC21xx.H>

void delay_ms(unsigned int ms)
{
    T0TCR = 0x02;

    T0PR = 59999;

    T0PC = 0;
    T0TC = 0;

    T0TCR = 0x01;

    while(T0TC < ms);

    T0TCR = 0x00;
}


void delay_s(unsigned int sec)
{
    while(sec--)
    {
        delay_ms(1000);
    }
}