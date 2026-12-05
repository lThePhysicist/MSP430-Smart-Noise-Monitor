#include <msp430.h>
#include "uart_bt.h"

void UART_Init(void) {
    P1SEL |= BIT1 + BIT2 ;    // P1.1 = RXD, P1.2 = TXD pinlerini UART moduna al
    P1SEL2 |= BIT1 + BIT2 ;
    
    UCA0CTL1 |= UCSSEL_2;     // Saat kaynağı: SMCLK (1MHz)
    UCA0BR0 = 104;            // 9600 Baud Rate (1MHz işlemci için kalibre edilmiş değer)
    UCA0BR1 = 0; 
    UCA0MCTL = UCBRS0; 
    UCA0CTL1 &= ~UCSWRST;     // UART modülünü aktif et
}

void UART_SendChar(char c) {
    while (!(IFG2 & UCA0TXIFG)); // Gönderme tamponu (buffer) boşalana kadar bekle
    UCA0TXBUF = c;               // Karakteri donanıma yolla
}

void UART_SendString(char *str) {
    while(*str) {
        UART_SendChar(*str++);
    }
}
