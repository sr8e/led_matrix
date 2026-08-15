/* 
 * File:   main.c
 * Author: MeL0H1
 *
 * Created on 2026/06/21, 23:47
 */

#include <xc.h>
#include <stdint.h>

// CONFIG1
#pragma config FEXTOSC = OFF    // External Oscillator mode selection bits (Oscillator not enabled)
#pragma config RSTOSC = HFINT32  // Power-up default value for COSC bits (HFINTOSC with OSCFRQ= 32 MHz and CDIV = 1:1)
#pragma config CLKOUTEN = OFF   // Clock Out Enable bit (CLKOUT function is disabled; i/o or oscillator function on OSC2)
#pragma config CSWEN = ON       // Clock Switch Enable bit (Writing to NOSC and NDIV is allowed)
#pragma config FCMEN = ON       // Fail-Safe Clock Monitor Enable bit (FSCM timer enabled)
//
// CONFIG2
#pragma config MCLRE = OFF      // Master Clear Enable bit (IO)
#pragma config PWRTE = ON       // Power-up Timer Enable bit (PWRT enabled)
#pragma config LPBOREN = OFF    // Low-Power BOR enable bit (ULPBOR disabled)
#pragma config BOREN = ON       // Brown-out reset enable bits (Brown-out Reset Enabled, SBOREN bit is ignored)
#pragma config BORV = LO        // Brown-out Reset Voltage Selection (Brown-out Reset Voltage (VBOR) set to 1.9V on LF, and 2.45V on F Devices)
#pragma config ZCD = OFF        // Zero-cross detect disable (Zero-cross detect circuit is disabled at POR.)
#pragma config PPS1WAY = ON     // Peripheral Pin Select one-way control (The PPSLOCK bit can be cleared and set only once in software)
#pragma config STVREN = ON      // Stack Overflow/Underflow Reset Enable bit (Stack Overflow or Underflow will cause a reset)
//
// CONFIG3
#pragma config WDTCPS = WDTCPS_31// WDT Period Select bits (Divider ratio 1:65536; software control of WDTPS)
#pragma config WDTE = OFF       // WDT operating mode (WDT Disabled, SWDTEN is ignored)
#pragma config WDTCWS = WDTCWS_7// WDT Window Select bits (window always open (100%); software control; keyed access not required)
#pragma config WDTCCS = SC      // WDT input clock selector (Software Control)
//
// CONFIG4
#pragma config WRT = OFF        // UserNVM self-write protection bits (Write protection off)
#pragma config SCANE = available// Scanner Enable bit (Scanner module is available for use)
#pragma config LVP = ON         // Low Voltage Programming Enable bit (Low Voltage programming enabled. MCLR/Vpp pin function is MCLR.)
//
// CONFIG5
#pragma config CP = OFF         // UserNVM Program memory code protection bit (Program Memory code protection disabled)
#pragma config CPD = OFF        // DataNVM code protection bit (Data EEPROM code protection disabled)

#define _XTAL_FREQ 3.2e+7

#define CLK_INTR_ENABLE IOCAP4  // RA4 for clock (rising edge)
#define CLK_INTR_FLAG IOCAF4

#define DATA_IN_PIN RA5
#define COMMIT_PIN RA6


uint16_t next_state = 0;
/*
 * initialize pin configurations
 */
void init() {
    // output directions
    // 0 for out, 1 for in
    TRISA = 0b01110000;
    TRISB = 0;
    TRISC = 0;
    
    // disable analog mode
    ANSELA = 0;
    ANSELB = 0;
    ANSELC = 0;
    
    // enable global interrupt
    GIE = 1;
    // enable interrupt-on-change
    IOCIE = 1;
    CLK_INTR_ENABLE = 1;
}

/** 
 * interrupt service routine for rising edge of clock
 */
void __interrupt() isr() {
    if (CLK_INTR_FLAG == 1) { // IOC on RA4
        next_state = (next_state << 1) | DATA_IN_PIN;
        if (COMMIT_PIN == 1) {
            LATB = (next_state >> 8);
            LATC = (next_state & 0xffU);
        }
        CLK_INTR_FLAG = 0;
    }
}

/**
 * main function
 */
int main(int argc, char** argv) {
    init();
    
    while(1);
    return 0;
}

