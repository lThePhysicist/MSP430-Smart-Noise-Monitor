#include <msp430.h>
#include <stdint.h>
#include "lcd.h"      
#include "uart_bt.h"  

#define NUM_SAMPLES 256 // 2^8 samples: cheap on RAM and the mean is a shift

// --- noise thresholds ---
#define THRESHOLD_MID  20000  // 20k - 60k: medium noise
#define THRESHOLD_HIGH 60000  // >= 60k: high noise

// --- STATE TANIMLAMALARI ---
#define STATE_MONITORING   0
#define STATE_ALARM_MID    1
#define STATE_ALARM_HIGH   2
#define STATE_COOLDOWN     3

volatile uint32_t sum_squares = 0; // written in the ISR, so volatile
volatile uint16_t sample_count = 0;
volatile uint8_t rms_ready = 0;
volatile uint32_t mean_square = 0; 

volatile uint16_t state_timer = 0;
volatile uint8_t current_state = STATE_MONITORING; // shared with the timer ISR -> volatile

// Print digits over Bluetooth (ASCII)
void UART_SendNumber(uint32_t num) {
    char buf[12];
    int i = 0;
    if (num == 0) { UART_SendChar('0'); return; }
    while (num > 0) { buf[i++] = (num % 10) + '0'; num /= 10; }
    while (i > 0) { UART_SendChar(buf[--i]); }
}

// Print digits on the LCD
void LCD_SendNumber(uint32_t num) {
    char buf[12];
    int i = 0;
    if (num == 0) { lcd_putc('0'); return; }
    while (num > 0) { buf[i++] = (num % 10) + '0'; num /= 10; }
    while (i > 0) { lcd_putc(buf[--i]); }
}

// --- alarms and heartbeat logs ---

// Medium noise: beep 3 times over 3 s
void handle_mid_alarm() {
    static uint16_t last_log = 0; // static: remembers the second of the last log between calls

    // log to Bluetooth once a second (keeps the terminal alive)
    if (state_timer - last_log >= 1000) {
        UART_SendString(">>> [ALARM] ORTA GURULTU Uyarisi!\r\n");
        last_log = state_timer;
    }

    if ((state_timer / 500) % 2 == 0) { // state_timer counts ms: buzzer on for 500 ms, off for 500 ms
        P2OUT |= BIT6;                  // 125 instead of 500 -> 4 beeps per second
    } else {
        P2OUT &= ~BIT6; 
    }
    
    if (state_timer >= 3000) {
        P2OUT &= ~BIT6;  
        current_state = STATE_COOLDOWN;
        state_timer = 0;
        last_log = 0; 
        lcd_goto(1, 0); 
        lcd_puts("SOGUMA (5sn)... ");
    }
}

// High noise: beep twice a second for 5 s
void handle_high_alarm() {
    static uint16_t last_log = 0;

    // log to Bluetooth once a second
    if (state_timer - last_log >= 1000) {
        UART_SendString(">>> [ALARM] COK GURULTU TEHLIKESI!\r\n");
        last_log = state_timer;
    }

    if ((state_timer / 250) % 2 == 0) { // 250 ms on / 250 ms off
        P2OUT |= BIT6;
    } else {
        P2OUT &= ~BIT6;
    }
    
    if (state_timer >= 5000) {
        P2OUT &= ~BIT6; 
        current_state = STATE_COOLDOWN;
        state_timer = 0;
        last_log = 0;
        lcd_goto(1, 0); 
        lcd_puts("SOGUMA (5sn)... ");
    }
}

int main(void)
{
    WDTCTL = WDTPW | WDTHOLD;   // watchdog timer kapat sistem kendini resetlemesin
    BCSCTL1 = CALBC1_1MHZ;      
    DCOCTL = CALDCO_1MHZ;

    // --- buzzer pin, release the crystal pins ---
    P2SEL  &= ~BIT6; // P2.6 is XIN by default; use it as GPIO for the buzzer
    P2SEL2 &= ~BIT6; 
    P2DIR |= BIT6;   
    P2OUT &= ~BIT6;  

    // --- init peripherals ---
    lcd_init();   
    UART_Init();

    lcd_clear();
    lcd_goto(0, 0);
    lcd_puts("Sistem Hazir!  ");
    UART_SendString("\r\n--- Anlik Skor Izleme Basladi ---\r\n");

    // --- ADC (microphone) ---
    ADC10CTL0 = SREF_0 + ADC10SHT_2 + ADC10ON;
    ADC10CTL1 = INCH_0;
    ADC10AE0 |= BIT0;

    // --- TIMER AYARI ---
    TA0CCTL0 = CCIE;                           
    TA0CCR0 = 999;   // 1 MHz / (999+1) = 1 kHz -> 1 ms tick
    TA0CTL = TASSEL_2 + MC_1 + TACLR;          

    __enable_interrupt(); 

    while(1)
    {
        if (current_state == STATE_MONITORING)
        {
            if (rms_ready == 1) 
            {
                mean_square = sum_squares / NUM_SAMPLES;
                
                // 1. send the score over Bluetooth
                UART_SendString("Skor: ");
                UART_SendNumber(mean_square);
                UART_SendString(" - Durum: ");

                // 2. show the score on the LCD
                lcd_goto(0, 0);       
                lcd_puts("Skor: ");
                LCD_SendNumber(mean_square);
                lcd_puts("    "); 

                // 3. thresholds and status text
                if (mean_square >= THRESHOLD_HIGH) 
                {
                    current_state = STATE_ALARM_HIGH;
                    state_timer = 0; 
                    lcd_goto(1, 0); 
                    lcd_puts("COK GURULTU!    ");
                    UART_SendString("COK GURULTU!\r\n");
                } 
                else if (mean_square >= THRESHOLD_MID) 
                {
                    current_state = STATE_ALARM_MID;
                    state_timer = 0; 
                    lcd_goto(1, 0); 
                    lcd_puts("ORTA GURULTU!   ");
                    UART_SendString("ORTA GURULTU!\r\n");
                }
                else 
                {
                    lcd_goto(1, 0); 
                    lcd_puts("AZ GURULTU      ");
                    UART_SendString("AZ GURULTU\r\n");
                }

                sum_squares = 0;
                sample_count = 0;
                rms_ready = 0; 
            }
        }
        else if (current_state == STATE_ALARM_MID)
        {
            handle_mid_alarm(); 
        }
        else if (current_state == STATE_ALARM_HIGH)
        {
            handle_high_alarm(); 
        }
        else if (current_state == STATE_COOLDOWN)
        {
            // keep logging every second during cool-down so the BT terminal doesn't look frozen
            static uint16_t last_cool_log = 0;
            if (state_timer - last_cool_log >= 1000) {
                UART_SendString("... Soguma Bekleniyor ...\r\n");
                last_cool_log = state_timer;
            }

            if (state_timer >= 5000) { 
                last_cool_log = 0;
                current_state = STATE_MONITORING;
            }
        }
    }
}

// --- timer ISR ---
#pragma vector=TIMER0_A0_VECTOR
__interrupt void Timer_A (void)
{
    state_timer++;
    if (current_state == STATE_MONITORING && rms_ready == 0) 
    {
        ADC10CTL0 |= ENC + ADC10SC;     
        while (ADC10CTL1 & ADC10BUSY);  
        int16_t sample = ADC10MEM;      
        sample = sample - 512; // audio is AC: mid-scale 512 is the DC offset
        sum_squares += (uint32_t)((int32_t)sample * (int32_t)sample);
        sample_count++;
        if (sample_count >= NUM_SAMPLES) { rms_ready = 1; }
    }
}