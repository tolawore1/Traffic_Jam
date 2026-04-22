#include <xc.h>
#include <stdlib.h>
#include <stdio.h>

#pragma config OSC = IRCIO, WDTEN = OFF, MCLRE = ON, LVP = OFF

#define _XTAL_FREQ 8000000
#include "i2c_lcd.h" // Ensure __delay_us(40) is used in this file for stability

// --- GLOBAL VARIABLES ---
unsigned char seg_map[] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F};
int score = 0, high_score = 0, active_digit = 0;
signed char player_row = 0;

#define MAX_OBS 3  
signed char obs_col[MAX_OBS], obs_row[MAX_OBS];
signed char old_obs_col[MAX_OBS], old_obs_row[MAX_OBS];

void Variable_Delay() {
    ADCON0bits.GO = 1;      
    while(ADCON0bits.GO);   
    int pot_val = (ADRESH << 8) + ADRESL; 
    for(int i = 0; i < (pot_val / 10); i++) { __delay_ms(1); }
    __delay_ms(30); 
}

void Init_System() {
    OSCCON = 0x72;      
    ANSEL0 = 0x01; ANSEL1 = 0x00; ADCON1 = 0x00;      
    TRISA = 0x19; TRISB = 0xF0; TRISC = 0x00; TRISD = 0x00;       
    INTCON2bits.RBPU = 0; 
    T1CON = 0x01; TMR1 = 63536;       
    INTCONbits.GIE = 1; INTCONbits.PEIE = 1; PIE1bits.TMR1IE = 1;    
    Lcd_Init();
}

void __interrupt() ISR() {
    if (TMR1IF) {
        PORTD |= 0x0F; 
        int val = score;
        int d[4]; 
        d[0]=(val/1000)%10; d[1]=(val/100)%10; d[2]=(val/10)%10; d[3]=val%10;
        PORTC = ~seg_map[d[active_digit]];
        PORTD &= ~(1 << active_digit);     
        active_digit = (active_digit + 1) % 4;
        TMR1 = 63536; TMR1IF = 0;
    }
}

void main() {
    Init_System();
    signed char old_p_row;

    while(1) {
        // --- RESET GAME ---
        score = 0; player_row = 0;
        LATAbits.LATA1 = 0; LATAbits.LATA2 = 0; 
        for(int i=0; i<MAX_OBS; i++) {
            obs_col[i] = 15 + (i * 6); obs_row[i] = rand() % 2;
            old_obs_col[i] = obs_col[i]; old_obs_row[i] = obs_row[i];
        }

        Lcd_Init(); // Force wake up
        Lcd_Command(0x01); Lcd_Set_Cursor(2, 0); Lcd_Print_String("TRAFFIC JAM");
        __delay_ms(1500); Lcd_Command(0x01);
        old_p_row = player_row;

        while(1) {
            LATB = 0xFF; // Set all Rows High
            LATBbits.LATB0 = 0; LATBbits.LATB1 = 0; // Prepare for player move

            // 1. SMART ERASE
            Lcd_Set_Cursor(0, (char)old_p_row); Lcd_Print_Char(' ');
            for(int i=0; i<MAX_OBS; i++) {
                if(old_obs_col[i] >= 0 && old_obs_col[i] <= 15) {
                    Lcd_Set_Cursor((char)old_obs_col[i], (char)old_obs_row[i]);
                    Lcd_Print_Char(' ');
                }
            }

            // 2. MOVEMENT & COLLISION
            for(int i=0; i<MAX_OBS; i++) {
                obs_col[i]--;
                if (obs_col[i] < 0) { score++; obs_col[i] = 15; obs_row[i] = rand() % 2; }

                if (obs_col[i] == 0 && obs_row[i] == player_row) {
                    // --- CRASH STABILIZATION ---
                    __delay_ms(200);     // Wait for power to settle
                    LATAbits.LATA2 = 1;  // Red LED ON
                    
                    // RE-INIT LCD (Fixed Blank Screen)
                    Lcd_Init(); 
                    Lcd_Command(0x01); __delay_ms(50);
                    Lcd_Set_Cursor(0, 0); Lcd_Print_String("CRASH! SCR: ");
                    Lcd_Print_Char((score/10) + '0'); Lcd_Print_Char((score%10) + '0');
                    Lcd_Set_Cursor(0, 1); Lcd_Print_String("REPLAY? #(Y) D(N)");

                    // Wait for button release to prevent auto-choosing
                    while(PORTBbits.RB4 == 0 || PORTBbits.RB5 == 0 || PORTBbits.RB7 == 0);

                    while(1) {
                        LATB = 0xFF; LATBbits.LATB0 = 0; __delay_us(40); // A
                        if (PORTBbits.RB7 == 0) { while(PORTBbits.RB7==0); goto restart_game; }

                        LATB = 0xFF; LATBbits.LATB1 = 0; __delay_us(40); // B
                        if (PORTBbits.RB7 == 0) {
                            while(PORTBbits.RB7 == 0); 
                            Lcd_Command(0x01); Lcd_Set_Cursor(0,0); Lcd_Print_String("STAY READY...");
                            Lcd_Set_Cursor(0,1); Lcd_Print_String("PRESS D/0 TO PLAY");
                            while(1) {
                                LATB = 0xFF; LATBbits.LATB2 = 0; __delay_us(40); // C
                                if (PORTBbits.RB7 == 0) { while(PORTBbits.RB7==0); goto restart_game; }
                            }
                        }
                    }
                }
            }

            // 3. INPUT
            if (PORTBbits.RB4 == 0) player_row = 0; 
            if (PORTBbits.RB5 == 0) player_row = 1; 
            
            // 4. DRAW
            Lcd_Set_Cursor(0, (char)player_row); Lcd_Print_Char('>'); 
            for(int i=0; i<MAX_OBS; i++) {
                if(obs_col[i] >= 0 && obs_col[i] <= 15) {
                    Lcd_Set_Cursor((char)obs_col[i], (char)obs_row[i]);
                    Lcd_Print_Char('#');
                }
            }

            if (score > high_score && score > 0) { high_score = score; LATAbits.LATA1 = 1; }

            old_p_row = player_row;
            for(int i=0; i<MAX_OBS; i++) {
                old_obs_col[i] = obs_col[i]; old_obs_row[i] = obs_row[i];
            }
            Variable_Delay(); 
        }
        restart_game:; 
    }
}
