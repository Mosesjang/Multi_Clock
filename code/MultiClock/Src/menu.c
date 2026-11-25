/*
 * menu.c
 *
 *  Created on: Oct 6, 2026
 *      Author: j
 */
#include <stdint.h>
#include "menu.h"
#include "uart.h"
#include "delay.h"
#include "rtc.h"
#include "systick.h"

static void printScreen(void);
static void screenMenu(event_t ev);

static screen_t currentScreen;
static uint8_t  selection = 0;
static uint32_t count = 0;
static uint8_t setHour;
static uint8_t setMin;
static uint8_t setSec;
static uint8_t setFirst = 0;
static uint32_t last = 0;


static const char *menuNames[]   = { "Clock", "Alarm", "Pomodoro" };
static const char *screenNames[] = { "MENU", "CLOCK", "ALARM", "POMODORO"};
static const char *clockMenuNames[] = {"Display clock", "Set clock", "Back"};
//static const char *clockScreenNames[] = { "TIME", "SET", "BACK"};
static pState_t pState = P_SET;


static void printScreen(void){
	switch(currentScreen){
	case SCR_MENU: 		uartPuts("Menu > ");
						uartPuts(menuNames[selection]);
	break;
	case SCR_CLOCK: 	uartPuts("Clock > ");
						uartPuts(clockMenuNames[selection]);
	break;
	}
		uartPuts("\r\n");
}

static void screenMenu(event_t ev){
	switch(ev){
				case EV_CW: selection = (selection + 1) % 3;
				break;
				case EV_CCW: selection = (selection + 2) % 3;
				break;
				case EV_CLICK: currentScreen = (screen_t)(SCR_CLOCK + selection);
							   selection = 0;
				break;
				default: return;
	}
	printScreen();
}

static void clockMenu(event_t ev){
	switch(ev){
	case EV_CW: selection = (selection + 1) % 3;
    break;
	case EV_CCW: selection = (selection + 2) % 3;
	break;
	case EV_CLICK: currentScreen = selection;
			if(currentScreen == 2){ // if we click back it goes to menu
					currentScreen = SCR_MENU;
			}
			else if(currentScreen == 0){
						currentScreen = SCR_DISPLAY_CLOCK;
			}
			else{
				currentScreen =	SCR_SET_CLOCK;
			}
				     selection = 0;
	break;
	default: return;
	}
	printScreen();
}

//----------------- Clock -------------------//
static void printSetClock(){
	printNumber(setHour);
	sendUartChar(':');
	printNumber(setMin);
	sendUartChar(':');
	printNumber(setSec);
	sendUartChar('\r');
    sendUartChar('\n'); // newline for readability
}

static void setClock(event_t ev){

	switch(ev){
		case EV_CW:
			if(setFirst == 0){
				setHour = (setHour + 1) % 24;
			}
			else if(setFirst == 1){
				setMin = (setMin + 1) % 59;
			}
			else{
				setSec = (setSec + 1) % 59;
			}
			printSetClock();
		break;

		case EV_CCW:
			if(setFirst == 0){
			setHour = (setHour + 23) % 24;
			}
			else if(setFirst == 1){
				setMin = (setMin + 58) % 59;
			}
			else{
				setSec = (setSec + 58) % 59;
			}
			printSetClock();
		break;

		case EV_CLICK:
			setFirst ++;
			if(setFirst > 2){
				setFirst = 0;
				i2cWrite(0x00, decToBcd(setSec));   // seconds
				i2cWrite(0x01, decToBcd(setMin));   // minutes
				i2cWrite(0x02, decToBcd(setHour));  // hours
				currentScreen =  SCR_DISPLAY_CLOCK;
				printScreen();
			}
		break;
	}

}


static void screenDisplayClock(event_t ev){
	switch(ev){
	case EV_NONE: printTime();
	break;
	case EV_CLICK: currentScreen = SCR_CLOCK;
				   printScreen();
	break;

	}
}
// ----------------- end -------------- //

//--------------- Pomodora timer ---------------//
static void printTimer(uint32_t count){
	uint32_t Hour;
	uint32_t Min;
	uint32_t Sec;
	Hour = count / 3600;
	Min = (count % 3600)/60;
	Sec = (count % 60);
	printNumber(Hour);
	sendUartChar(':');
	printNumber(Min);
	sendUartChar(':');
	printNumber(Sec);
	sendUartChar('\r');
    sendUartChar('\n'); // newline for readability
}
static void pomodoroHandle(event_t ev){
	switch(pState){
	case P_SET:

		if(ev == EV_CW && count + 60 <= 356400){
			count += 60;
			printTimer(count);
		}
		else if(ev == EV_CCW && count >= 60){
			count -= 60;
			printTimer(count);
		}
		else if(ev == EV_CLICK && count > 0){
			pState = P_RUN;
			last = msTicks;
			printTimer(count);
		}

		break;


	case P_RUN:
		if(msTicks - last >= 1000){         // CHANGE 2: the "last = msTicks" line is gone from here
			last += 1000;
			count--;
			printTimer(count);
			if(count == 0) pState = P_DONE; // zero check inside the tick
		}
		break;

	case P_DONE:                            // CHANGE 3: now INSIDE the switch
		uartPuts("Done\r\n");               // CHANGE 4: right function
		break;

	}
}

static void pCountDown(){
	while(count > 0){
		count--;
		printTimer(count);
		delay(1000);
	}
}


static void screenStub(event_t ev)
{
    if (ev == EV_CLICK) {
        currentScreen = SCR_MENU;
        selection = 0;
        printScreen();
    }
}


void menuUpdate(event_t ev)
{
    switch (currentScreen) {
    case SCR_MENU: screenMenu(ev); break;
    case SCR_CLOCK: clockMenu(ev); break;
    case SCR_DISPLAY_CLOCK: screenDisplayClock(ev); break;
    case SCR_SET_CLOCK: setClock(ev); break;
    case SCR_POMODORO: pomodoroHandle(ev); break;
    default:       screenStub(ev); break;
    }
}

void menuInit(){
		printScreen();
}

