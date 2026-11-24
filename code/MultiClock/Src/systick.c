/*
 * systick.c
 *
 *  Created on: Oct 25, 2026
 *      Author: j
 */

#include <stdint.h>

#define SYST_CSR (*(volatile uint32_t*)0xE000E010)  // control
#define SYST_RVR (*(volatile uint32_t*)0xE000E014)  // reload value
#define SYST_CVR (*(volatile uint32_t*)0xE000E018)  // current value

volatile uint32_t msTicks = 0;


void sysTickInit(void){
    SYST_RVR = 16000 - 1;   // 16 MHz / 16000 = 1 interrupt per ms
    SYST_CVR = 0;           // any write clears the counter, start clean
    SYST_CSR = (1 << 2)     // CLKSOURCE: use the CPU clock (16 MHz)
             | (1 << 1)     // TICKINT: interrupt when it hits 0
             | (1 << 0);    // ENABLE: start counting
}

void SysTick_Handler(void){
    msTicks++;
}
