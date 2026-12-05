#ifndef LCD_H_
#define LCD_H_

#include <msp430.h>
#include <stdint.h>

// --- PIN AYARLARI ---

#define LCD_DIR P2DIR
#define LCD_OUT P2OUT

#define RS BIT0 // P2.0
#define EN BIT1 // P2.1
#define D4 BIT2 // P2.2
#define D5 BIT3 // P2.3
#define D6 BIT4 // P2.4
#define D7 BIT5 // P2.5

// --- FONKSİYON PROTOTİPLERİ ---
void lcd_init(void);
void lcd_clear(void);
void lcd_goto(uint8_t row, uint8_t col);
void lcd_putc(char c);
void lcd_puts(char *s);

#endif /* LCD_H_ */
