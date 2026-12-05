#include "lcd.h"

// Millisecond delay at 1 MHz
void delay_ms(uint16_t ms) {
    while(ms--) {
        __delay_cycles(1000);
    }
}

// Enable Pinini Tetikleme
void lcd_trigger(void) {
    LCD_OUT |= EN;
    __delay_cycles(2000); 
    LCD_OUT &= ~EN;
    __delay_cycles(2000);
}

// Send 4 bits (nibble)
void lcd_nibble(uint8_t data) {
    LCD_OUT &= ~(D4 | D5 | D6 | D7); // clear the data pins first
    
    if(data & 0x01) LCD_OUT |= D4;
    if(data & 0x02) LCD_OUT |= D5;
    if(data & 0x04) LCD_OUT |= D6;
    if(data & 0x08) LCD_OUT |= D7;
    
    lcd_trigger();
}

// Send a command
void lcd_cmd(uint8_t cmd) {
    LCD_OUT &= ~RS; // RS = 0 (Komut Modu)
    lcd_nibble(cmd >> 4);
    lcd_nibble(cmd & 0x0F);
    delay_ms(2);
}

// Send one character
void lcd_putc(char data) {
    LCD_OUT |= RS; // RS = 1 (Veri Modu)
    lcd_nibble(data >> 4);
    lcd_nibble(data & 0x0F);
    delay_ms(1);
}

// Init
void lcd_init(void) {
    LCD_DIR |= (RS | EN | D4 | D5 | D6 | D7);
    LCD_OUT &= ~(RS | EN | D4 | D5 | D6 | D7);

    delay_ms(100); // let the supply settle

    LCD_OUT &= ~RS; 
    
    // wake-up sequence from the datasheet
    lcd_nibble(0x03);
    delay_ms(5);
    lcd_nibble(0x03);
    delay_ms(1);
    lcd_nibble(0x03);
    delay_ms(1);
    lcd_nibble(0x02); // switch to 4-bit mode
    delay_ms(1);

    // display settings
    lcd_cmd(0x28); // 4-bit, 2 lines, 5x8 font
    lcd_cmd(0x0C); // display on, cursor off
    lcd_cmd(0x06); // auto-increment to the right
    lcd_clear();   // clear display
}

// Clear the whole display
void lcd_clear(void) {
    lcd_cmd(0x01);
    delay_ms(3);
}

// Move the cursor to a row/column
void lcd_goto(uint8_t row, uint8_t col) {
    uint8_t address = (row == 0) ? 0x80 : 0xC0;
    lcd_cmd(address | col);
}

// Print a string
void lcd_puts(char *s) {
    while(*s) {
        lcd_putc(*s++);
    }
}
