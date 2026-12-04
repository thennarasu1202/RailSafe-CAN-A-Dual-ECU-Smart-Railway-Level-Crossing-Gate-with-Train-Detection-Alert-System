#include <LPC21xx.H>

#include "header.h"


#define RED   (1<<16)
#define GREEN (1<<17)
#define BUZZ  (1<<18)


#define OPEN     0
#define CLOSING  1
#define CLOSED   2
#define OPENING  3


int main(void)
{
    CAN2_MSG rx,tx;


    unsigned int train_state = 0;

    unsigned int train_count = 0;

    unsigned int servo_position = 1000;

    unsigned int rx_timer = 500;

    unsigned int tx_timer = 0;

    unsigned int warning_timer = 0;

    unsigned int servo_timer = 0;

    unsigned int blink_timer = 0;

    unsigned int warning_started = 0;

    unsigned int gate_state = OPEN;

    unsigned int alive = 0;

    unsigned int comm_lost = 1;

    unsigned int close_gate = 1;

    unsigned int red_status = 1;


    VPBDIV = 1;

    PINSEL2 &= ~(1<<3);


    /* LED AND BUZZER GPIO */

    IODIR1 |= RED|GREEN|BUZZ;


    /* INITIAL ACTIVE-LOW SAFE OUTPUT */

    IOCLR1 = RED|BUZZ;

    IOSET1 = GREEN;


    /* CAN INITIALIZATION */

    can2_init();


    /* SERVO INITIALIZATION */

    PINSEL0 &= ~(3<<14);

    PINSEL0 |= (2<<14);


    PWMTCR = 0x02;

    PWMPR = 59;

    PWMMR0 = 20000;

    PWMMR2 = 1000;

    PWMMCR = (1<<1);

    PWMPCR = (1<<10);

    PWMLER = (1<<0)|(1<<2);

    PWMTCR = 0x09;


    while(1)
    {
        /* RECEIVE TRAIN STATUS */

        if(can2_rx_ready())
        {
            can2_rx(&rx);

            if(rx.id == 0x100 &&
               rx.rtr == 0 &&
               rx.dlc == 4)
            {
                train_state = rx.byteA & 0xFF;

                train_count = (rx.byteA >> 8) & 0xFF;

                rx_timer = 0;

                comm_lost = 0;
            }
        }


        /* COMMUNICATION TIMEOUT */

        if(rx_timer < 500)
            rx_timer++;

        if(rx_timer >= 500)
            comm_lost = 1;


        /* DEFAULT */

        close_gate = 0;


        /* FAIL SAFE */

        if(comm_lost)
        {
            close_gate = 1;

            warning_started = 0;

            warning_timer = 0;

            IOCLR1 = RED|BUZZ;

            IOSET1 = GREEN;
        }


        /* TRAIN APPROACHING */

        else if(train_count > 0 && train_state == 1)
        {
            if(warning_started == 0)
            {
                warning_started = 1;

                warning_timer = 0;

                blink_timer = 0;

                red_status = 0;
            }


            IOCLR1 = BUZZ;

            IOSET1 = GREEN;


            /* THREE SECOND WARNING */

            if(warning_timer < 3000)
            {
                close_gate = 0;

                gate_state = OPEN;

                blink_timer++;

                if(blink_timer >= 250)
                {
                    blink_timer = 0;

                    if(red_status == 0)
                    {
                        IOSET1 = RED;

                        red_status = 1;
                    }
                    else
                    {
                        IOCLR1 = RED;

                        red_status = 0;
                    }
                }
            }
            else
            {
                close_gate = 1;

                IOCLR1 = RED;
            }
        }


        /* TRAIN ON CROSSING OR MULTIPLE TRAINS */

        else if(train_count > 0)
        {
            warning_started = 0;

            warning_timer = 0;

            close_gate = 1;

            IOCLR1 = RED|BUZZ;

            IOSET1 = GREEN;
        }


        /* ALL TRAINS EXITED */

        else
        {
            warning_started = 0;

            warning_timer = 0;

            close_gate = 0;

            IOSET1 = RED|BUZZ;

            IOSET1 = GREEN;
        }


        /* WARNING TIMER */

        if(warning_started && warning_timer < 3000)
        {
            warning_timer++;
        }


        /* SERVO UPDATE EVERY 20ms */

        servo_timer++;

        if(servo_timer >= 20)
        {
            servo_timer = 0;


            /* CLOSE GATE */

            if(close_gate)
            {
                if(servo_position < 2000)
                {
                    servo_position += 10;

                    if(servo_position > 2000)
                        servo_position = 2000;

                    PWMMR2 = servo_position;

                    PWMLER = (1<<2);
                }

                if(servo_position >= 2000)
                {
                    gate_state = CLOSED;

                    IOCLR1 = RED|BUZZ;

                    IOSET1 = GREEN;
                }
                else
                {
                    gate_state = CLOSING;
                }
            }


            /* OPEN GATE */

            else
            {
                if(servo_position > 1000)
                {
                    servo_position -= 10;

                    if(servo_position < 1000)
                        servo_position = 1000;

                    PWMMR2 = servo_position;

                    PWMLER = (1<<2);
                }


                if(servo_position <= 1000)
                {
                    gate_state = OPEN;

                    IOSET1 = RED|BUZZ;

                    IOCLR1 = GREEN;
                }
                else
                {
                    gate_state = OPENING;
                }
            }
        }


        /* TRANSMIT GATE STATUS EVERY 100ms */

        tx_timer++;

        if(tx_timer >= 100)
        {
            tx_timer = 0;

            tx.id = 0x200;

            tx.rtr = 0;

            tx.dlc = 4;

            tx.byteA = (gate_state & 0xFF)
                     | ((alive & 0xFF) << 24);

            tx.byteB = 0;

            can2_tx(tx);

            alive++;
        }


        delay_ms(1);
    }
}