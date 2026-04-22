#ifndef I2C_LCD_H
#define I2C_LCD_H

#include <xc.h>

#define _XTAL_FREQ 8000000
#define I2C_ADDR 0x4E  // 0x27 shifted left

// --- MOVED PINS TO PORTA TO AVOID 7-SEG CONFLICT ---
#define SDA_TRIS TRISAbits.TRISA3 // Pin 5
#define SCL_TRIS TRISAbits.TRISA4 // Pin 6
#define SDA_LAT  LATAbits.LATA3
#define SCL_LAT  LATAbits.LATA4

void I2C_Init() {
    SDA_TRIS = 1; SCL_TRIS = 1; 
    SDA_LAT = 0;  SCL_LAT = 0;  
}

void I2C_Start() {
    SDA_TRIS = 1; SCL_TRIS = 1; __delay_us(10);
    SDA_TRIS = 0; __delay_us(10); 
    SCL_TRIS = 0; __delay_us(10); 
}

void I2C_Stop() {
    SDA_TRIS = 0; __delay_us(5);
    SCL_TRIS = 1; __delay_us(5); 
    SDA_TRIS = 1; __delay_us(5); 
}

void I2C_Write(unsigned char data) {
    for(int i=0; i<8; i++) {
        if(data & 0x80) SDA_TRIS = 1; else SDA_TRIS = 0;
        __delay_us(20);
        SCL_TRIS = 1; __delay_us(20); SCL_TRIS = 0;
        data <<= 1;
    }
    SDA_TRIS = 1; SCL_TRIS = 1; __delay_us(20); SCL_TRIS = 0;
}

void Lcd_Write_I2C(unsigned char data, unsigned char mode) {
    unsigned char high = (data & 0xF0) | mode | 0x08; 
    unsigned char low = ((data << 4) & 0xF0) | mode | 0x08;

    I2C_Start();
    I2C_Write(I2C_ADDR);
    
    // High Nibble
    I2C_Write(high | 0x04); __delay_us(50); // Enable pulse
    I2C_Write(high & 0xFB); __delay_us(50); // Settle
    
    // Low Nibble
    I2C_Write(low | 0x04); __delay_us(50); 
    I2C_Write(low & 0xFB); __delay_us(50); 
    
    I2C_Stop();
}

void Lcd_Command(unsigned char cmd) { Lcd_Write_I2C(cmd, 0); }
void Lcd_Print_Char(char data) { Lcd_Write_I2C(data, 1); }

void Lcd_Init() {
    I2C_Init();
    __delay_ms(100);
    Lcd_Command(0x02); Lcd_Command(0x28); Lcd_Command(0x0C); 
    Lcd_Command(0x06); Lcd_Command(0x01); __delay_ms(5);
}

void Lcd_Set_Cursor(char col, char row) {
    Lcd_Command((row == 0 ? 0x80 : 0xC0) + col);
}

void Lcd_Print_String(char *str) {
    while(*str) Lcd_Print_Char(*str++);
}
#endif
