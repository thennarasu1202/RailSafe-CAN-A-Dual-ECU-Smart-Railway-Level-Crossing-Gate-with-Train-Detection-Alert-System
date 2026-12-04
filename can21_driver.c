#include <LPC21xx.H>
#include "header.h"


void can2_init(void)
{
    // P0.23 = RD2
    // P0.24 = TD2

    PINSEL1 &= ~(0x0003C000);

    PINSEL1 |= 0x00014000;

    VPBDIV = 1;

    C2MOD = 0x01;

    AFMR = 0x02;

    C2BTR = 0x00160002;  // 1 Mbps at 60 MHz

    C2MOD = 0x00;
}


u32 can2_rx_ready(void)
{
    return (C2GSR & 0x01);
}


void can2_tx(CAN2_MSG m1)
{
    // Do not block if the transmit buffer is busy

    if((C2GSR & (1<<3)) == 0)
        return;

    C2TID1 = m1.id;

    C2TFI1 = (m1.dlc & 0x0F) << 16;

    if(m1.rtr == 0)
    {
        C2TDA1 = m1.byteA;

        C2TDB1 = m1.byteB;
    }
    else
    {
        C2TFI1 |= (1<<30);
    }

    // Request transmission using buffer 1

    C2CMR = (1<<0) | (1<<5);
}


void can2_rx(CAN2_MSG *m1)
{
    if(can2_rx_ready())
    {
        m1->id = C2RID;

        m1->dlc = (C2RFS >> 16) & 0x0F;

        m1->rtr = (C2RFS >> 30) & 0x01;

        m1->byteA = 0;

        m1->byteB = 0;

        if(m1->rtr == 0)
        {
            m1->byteA = C2RDA;

            m1->byteB = C2RDB;
        }

        // Release receive buffer

        C2CMR = (1<<2);
    }
}