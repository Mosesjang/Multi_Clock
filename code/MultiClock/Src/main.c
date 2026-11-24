
#include <stdint.h>
#include <stdio.h>
#include "rtc.h"
#include "uart.h"
#include "delay.h"
#include "interrupt.h"
#include "rotatryEncoder.h"
#include "display.h"
#include "menu.h"
#include "systick.h"

#define RCC_AHB1 (*(volatile uint32_t*)0x40023830)
#define GPIOA_MODER (*(volatile uint32_t*)0x40020000)
#define GPIOA_ODR (*(volatile uint32_t*)0x40020014)


event_t getEvent(void);



int main(void){

timInit();
rtcInit();
//i2cWrite(0x02);
//i2cWrite(0x01);
//i2cWrite(0x00);
usartInit();
rotatryInit();
interruptInit();
menuInit();
sysTickInit();

//spiInit();
//displayInit();
//delay(50);
//writeCommand(0x23);   // all pixels ON
//sendUartChar('D');   // checkpoint 4 — displayInit fully returned?

while(1){

	menuUpdate(getEvent());

	static uint32_t last = 0;            // the time I last printed, remembered between loops

	if(msTicks - last >= 1000){          // has 1000 ms passed since the last print?
	    last += 1000;                    // move the marker forward by one second
	    uartPuts("tick\r\n");            // print
	}



//     screen /dev/tty.usbmodem* 9600

}


}



event_t getEvent(void){

	if (buttonPressed){
		buttonPressed = 0;
		return EV_CLICK;
	}
	else if(encoderDelta >= 2){
		encoderDelta-=2;
		return EV_CW;
	}
	else if (encoderDelta <= -2){
		encoderDelta+=2;
		return EV_CCW;
	}
	else{
		return EV_NONE;
	}
}
