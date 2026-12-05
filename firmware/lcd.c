#include "lcd.h"

// 1 MHz için Milisaniye Gecikme Fonksiyonu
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

// 4-Bit Veri Gönderme (Nibble)
void lcd_nibble(uint8_t data) {
    LCD_OUT &= ~(D4 | D5 | D6 | D7); // Önce pinleri temizle
    
    if(data & 0x01) LCD_OUT |= D4;
    if(data & 0x02) LCD_OUT |= D5;
    if(data & 0x04) LCD_OUT |= D6;
    if(data & 0x08) LCD_OUT |= D7;
    
    lcd_trigger();
}

// Ekrana Komut Gönderme
void lcd_cmd(uint8_t cmd) {
    LCD_OUT &= ~RS; // RS = 0 (Komut Modu)
    lcd_nibble(cmd >> 4);
    lcd_nibble(cmd & 0x0F);
    delay_ms(2);
}

// Ekrana Tek Bir Harf (Karakter) Gönderme
void lcd_putc(char data) {
    LCD_OUT |= RS; // RS = 1 (Veri Modu)
    lcd_nibble(data >> 4);
    lcd_nibble(data & 0x0F);
    delay_ms(1);
}

// Ekranı Başlatma (Init)
void lcd_init(void) {
    LCD_DIR |= (RS | EN | D4 | D5 | D6 | D7);
    LCD_OUT &= ~(RS | EN | D4 | D5 | D6 | D7);

    delay_ms(100); // Voltajın oturmasını bekle

    LCD_OUT &= ~RS; 
    
    // Datasheet Uyandırma Sekansı
    lcd_nibble(0x03);
    delay_ms(5);
    lcd_nibble(0x03);
    delay_ms(1);
    lcd_nibble(0x03);
    delay_ms(1);
    lcd_nibble(0x02); // 4-bit moda geçiş
    delay_ms(1);

    // Ekran Ayarları
    lcd_cmd(0x28); // 4-bit, 2 satır, 5x8 font
    lcd_cmd(0x0C); // Ekranı aç, imleci gizle
    lcd_cmd(0x06); // Yazdıkça sağa kay
    lcd_clear();   // Ekranı temizle
}

// Ekranı Tamamen Temizleme
void lcd_clear(void) {
    lcd_cmd(0x01);
    delay_ms(3);
}

// İmleci İstediğin Satır ve Sütuna Götürme
void lcd_goto(uint8_t row, uint8_t col) {
    uint8_t address = (row == 0) ? 0x80 : 0xC0;
    lcd_cmd(address | col);
}

// Ekrana Cümle (String) Yazdırma
void lcd_puts(char *s) {
    while(*s) {
        lcd_putc(*s++);
    }
}
