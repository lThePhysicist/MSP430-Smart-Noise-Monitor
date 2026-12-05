#include <msp430.h>
#include <stdint.h>
#include "lcd.h"      
#include "uart_bt.h"  

#define NUM_SAMPLES 256 // sistemin hafızasını yormamak için ortalama bir değer aldım 8 bit 2^8

// --- GÜRÜLTÜ EŞİKLERİ ---
#define THRESHOLD_MID  20000  // 20k - 60k: medium noise
#define THRESHOLD_HIGH 60000  // >= 60k: high noise

// --- STATE TANIMLAMALARI ---
#define STATE_MONITORING   0
#define STATE_ALARM_MID    1
#define STATE_ALARM_HIGH   2
#define STATE_COOLDOWN     3

volatile uint32_t sum_squares = 0; //volatile değişkenleri interrupt tarafından aniden değişir her seferinde ram'den okur değeri
volatile uint16_t sample_count = 0;
volatile uint8_t rms_ready = 0;
volatile uint32_t mean_square = 0; 

volatile uint16_t state_timer = 0;
volatile uint8_t current_state = STATE_MONITORING; // shared with the timer ISR -> volatile

// Rakamları doğrudan Bluetooth'a at ascii tablosundan çeviriyoruz
void UART_SendNumber(uint32_t num) {
    char buf[12];
    int i = 0;
    if (num == 0) { UART_SendChar('0'); return; }
    while (num > 0) { buf[i++] = (num % 10) + '0'; num /= 10; }
    while (i > 0) { UART_SendChar(buf[--i]); }
}

// Rakamları doğrudan LCD kütüphanesine at 
void LCD_SendNumber(uint32_t num) {
    char buf[12];
    int i = 0;
    if (num == 0) { lcd_putc('0'); return; }
    while (num > 0) { buf[i++] = (num % 10) + '0'; num /= 10; }
    while (i > 0) { lcd_putc(buf[--i]); }
}

// --- ALARM FONKSİYONLARI VE HEARTBEAT LOGLARI ---

// Orta Gürültü: 3 Saniye boyunca 3 defa öter
void handle_mid_alarm() {
    static uint16_t last_log = 0; //static kullandım çünkü fonksiyon bitse bile değer saklanmalı son log attığımız saniyeyi hatırlar

    // Her 1 saniyede bir Bluetooth'a log at (Donmayı engeller)
    if (state_timer - last_log >= 1000) {
        UART_SendString(">>> [ALARM] ORTA GURULTU Uyarisi!\r\n");
        last_log = state_timer;
    }

    if ((state_timer / 500) % 2 == 0) { // state timer her milisaniyede 1 arttığı için ilk 500sn buzzeri susturuyoruz
        P2OUT |= BIT6;                  // 500 yerine 125 yazarsak saniyede 4 kere öter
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

// Çok Gürültü: 5 Saniye boyunca saniyede 2 defa ötsün
void handle_high_alarm() {
    static uint16_t last_log = 0;

    // Her 1 saniyede bir Bluetooth'a log at
    if (state_timer - last_log >= 1000) {
        UART_SendString(">>> [ALARM] COK GURULTU TEHLIKESI!\r\n");
        last_log = state_timer;
    }

    if ((state_timer / 250) % 2 == 0) { // bir döngüde 1 ötüp 1 susacağı için 2 şer hesaplarız. 4 defa çalması için 8 döngü, 1000/8 125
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

    // --- BUZZER AYARI VE KRİSTAL KİLİDİNİ AÇMA ---
    P2SEL  &= ~BIT6; // bu pini buzzer için kullandık o yüzden iptal ettim
    P2SEL2 &= ~BIT6; 
    P2DIR |= BIT6;   
    P2OUT &= ~BIT6;  

    // --- MODÜLLERİ BAŞLAT ---
    lcd_init();   
    UART_Init();

    lcd_clear();
    lcd_goto(0, 0);
    lcd_puts("Sistem Hazir!  ");
    UART_SendString("\r\n--- Anlik Skor Izleme Basladi ---\r\n");

    // --- ADC (MİKROFON) AYARI ---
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
                
                // 1. BLUETOOTH ANLIK SKOR GÖNDERİMİ
                UART_SendString("Skor: ");
                UART_SendNumber(mean_square);
                UART_SendString(" - Durum: ");

                // 2. LCD ANLIK SKOR GÖNDERİMİ
                lcd_goto(0, 0);       
                lcd_puts("Skor: ");
                LCD_SendNumber(mean_square);
                lcd_puts("    "); 

                // 3. EŞİK KONTROLLERİ VE DURUM METİNLERİ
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
            // Soğuma modundayken Bluetooth terminali donmasın diye her saniye log at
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

// --- TIMER KESMESİ ---
#pragma vector=TIMER0_A0_VECTOR
__interrupt void Timer_A (void)
{
    state_timer++;
    if (current_state == STATE_MONITORING && rms_ready == 0) 
    {
        ADC10CTL0 |= ENC + ADC10SC;     
        while (ADC10CTL1 & ADC10BUSY);  
        int16_t sample = ADC10MEM;      
        sample = sample - 512; // ses AC dalga olduğu için 0 noktası orta nokta yani dc offset 512 oluyor
        sum_squares += (uint32_t)((int32_t)sample * (int32_t)sample);
        sample_count++;
        if (sample_count >= NUM_SAMPLES) { rms_ready = 1; }
    }
}