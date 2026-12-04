#include <LPC21xx.H>

#include "header.h"
#include "LCD_header.h"


#define ENTRY (1<<16)
#define EXIT  (1<<17)


int main(void)
{
    CAN2_MSG tx,rx;

    unsigned int count = 0;

    unsigned int state = 0;

    unsigned int alive = 0;

    unsigned int entry_last = 1;

    unsigned int exit_last = 1;

    unsigned int entry_count = 0;

    unsigned int exit_count = 0;

    unsigned int tx_timer = 0;

    unsigned int lcd_timer = 0;

    unsigned int clear_timer = 0;

    unsigned int link_timer = 500;

    unsigned int gate = 2;

    unsigned int link = 0;

    unsigned int i;


    VPBDIV = 1;

    PINSEL2 &= ~(1<<3);

    IODIR1 &= ~(ENTRY|EXIT);


    LCD_INIT();

    can2_init();


    while(1)
    {
        /* ENTRY SENSOR */

        if((IOPIN1 & ENTRY) == 0)
        {
            if(entry_count < 20)
                entry_count++;
        }
        else
        {
            entry_count = 0;

            entry_last = 1;
        }


        if(entry_count == 20 && entry_last == 1)
        {
            entry_last = 0;

            count++;

            if(count == 1)
                state = 1;
            else
                state = 2;

            clear_timer = 0;
        }


        /* EXIT SENSOR */

        if((IOPIN1 & EXIT) == 0)
        {
            if(exit_count < 20)
                exit_count++;
        }
        else
        {
            exit_count = 0;

            exit_last = 1;
        }


        if(exit_count == 20 && exit_last == 1)
        {
            exit_last = 0;

            if(count > 0)
                count--;

            if(count == 0)
            {
                state = 3;

                clear_timer = 1;
            }
            else
            {
                state = 2;
            }
        }


        /* RECEIVE GATE STATUS */

        if(can2_rx_ready())
        {
            can2_rx(&rx);

            if(rx.id == 0x200 &&
               rx.rtr == 0 &&
               rx.dlc == 4)
            {
                gate = rx.byteA & 0xFF;

                link = 1;

                link_timer = 0;
            }
        }


        /* CAN TIMEOUT */

        if(link_timer < 500)
            link_timer++;

        if(link_timer >= 500)
            link = 0;


        /* TRANSMIT TRAIN STATUS EVERY 100ms */

        tx_timer++;

        if(tx_timer >= 100)
        {
            tx_timer = 0;

            tx.id = 0x100;

            tx.rtr = 0;

            tx.dlc = 4;

            tx.byteA = (state & 0xFF)
                     | ((count & 0xFF) << 8)
                     | ((alive & 0xFF) << 24);

            tx.byteB = 0;

            can2_tx(tx);

            alive++;
        }


        /* CLEAR DELAY */

        if(clear_timer > 0)
        {
            clear_timer++;

            if(clear_timer >= 2000)
            {
                state = 0;

                clear_timer = 0;
            }
        }


        /* LCD UPDATE EVERY 200ms */

        lcd_timer++;

        if(lcd_timer >= 200)
        {
            lcd_timer = 0;


            /* ROW 1 */

            LCD_CMD(0x80);

            LCD_STR("STATE: ");

            if(state == 0)
                LCD_STR("CLEAR");

            else if(state == 1)
                LCD_STR("APPROACHING");

            else if(state == 2)
                LCD_STR("CROSSING");

            else
                LCD_STR("CLEARED    ");


            /* Clear remaining row 1 characters */

            LCD_CMD(0x94);

            LCD_STR("LINK: ");

            if(link)
                LCD_STR("CONNECTED");
            else
                LCD_STR("LOST      ");


            /* ROW 2 */

            LCD_CMD(0xC0);

            LCD_STR("TRAIN COUNT: ");

            LCD_INTEGER(count);

            LCD_STR("      ");


            /* ROW 4 */

            LCD_CMD(0xD4);

            LCD_STR("GATE: ");

            if(gate == 0)
                LCD_STR("OPEN");

            else if(gate == 1)
                LCD_STR("CLOSING");

            else if(gate == 2)
                LCD_STR("CLOSED");

            else
                LCD_STR("OPENING");


            /* Clear remaining row 4 characters */

            for(i = 0; i < 6; i++)
                LCD_DATA(' ');
        }


        delay_ms(1);
    }
}