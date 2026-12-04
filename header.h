#ifndef HEADER_H
#define HEADER_H

typedef unsigned int u32;
typedef signed int s32;

typedef unsigned char u8;
typedef signed char s8;

typedef unsigned short int u16;
typedef signed short int s16;

typedef struct CAN2
{
    u32 id;
    u32 rtr;
    u32 dlc;
    u32 byteA;
    u32 byteB;

} CAN2_MSG;


/* Delay functions */

void delay_ms(unsigned int ms);
void delay_s(unsigned int sec);


/* CAN2 functions */

void can2_init(void);

void can2_tx(CAN2_MSG m1);

void can2_rx(CAN2_MSG *m1);

u32 can2_rx_ready(void);


#endif