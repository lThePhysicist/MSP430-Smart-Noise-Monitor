#include <msp430.h>
#include "uart_bt.h"

void UART_Init(void) {
    P1SEL |= BIT1 + BIT2 ;    // P1.1 = RXD, P1.2 = TXD pinlerini UART moduna al
    P1SEL2 |= BIT1 + BIT2 ;
    
    UCA0CTL1 |= UCSSEL_2;     // clock: SMCLK (1 MHz)
    UCA0BR0 = 104;            // 9600 baud at 1 MHz
    UCA0BR1 = 0; 
    UCA0MCTL = UCBRS0; 
    UCA0CTL1 &= ~UCSWRST;     // release the UART
}

void UART_SendChar(char c) {
    while (!(IFG2 & UCA0TXIFG)); // wait for the TX buffer
    UCA0TXBUF = c;               // send
}

void UART_SendString(char *str) {
    while(*str) {
        UART_SendChar(*str++);
    }
}
