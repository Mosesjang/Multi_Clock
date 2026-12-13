/*
 * menu.c
 *
 *  Created on: Oct 6, 2026
 *      Author: j
 */
#include <stdint.h>
#include <string.h>
#include "menu.h"
#include "uart.h"
#include "delay.h"
#include "rtc.h"
#include "systick.h"

static void printScreen(void);
static void screenMenu(event_t ev);
static void startRun(void);
void alarmEnter(void);

static screen_t currentScreen;
static uint8_t  selection = 0;


static uint8_t setHour;
static uint8_t setMin;
static uint8_t setSec;
static uint8_t setFirst = 0;

static uint32_t last = 0;
static uint8_t firstPrint = 0;
static uint32_t count = 0;

static 	uint8_t tempHour = 0;
static  uint8_t tempMin = 0;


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
							   alarmEnter();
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

	if(firstPrint < 1){
		printTimer(count);
		firstPrint ++;
	}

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
			startRun();
			printTimer(count);
		}

		break;


	case P_RUN:
		if(ev == EV_CLICK && count > 0){
				pState = P_PAUSED;
				printTimer(count);
		}
		else if(msTicks - last >= 1000){
			last += 1000;
			count--;
			printTimer(count);
		}

		if(count == 0){ pState = P_DONE;
		}
	break;

	case P_PAUSED:
		if(ev == EV_CW || ev == EV_CCW){
			currentScreen = SCR_MENU;
			count = 0;
			pState = P_SET;
			firstPrint = 0;
		}
		else if(ev == EV_CLICK){
			startRun();
		}
	break;

	case P_DONE:
		uartPuts("Done\r\n");
		if(ev == EV_CLICK){
			currentScreen = SCR_MENU;
			pState = P_SET;
			firstPrint = 0;
		}
	break;

	}
}

static void startRun(void){
	pState = P_RUN;
	last = msTicks;
}

//------------------ pomodora end ------------------//


//-----------------Alarm Start---------------------//

#define MAX_ALARM 8
uint8_t alarmCount = 1;
static aState_t aState = SCR_DISPLAY_ALARMS;

typedef struct {

	uint8_t hour;
	uint8_t min;
	uint16_t timerSetMin;
	uint8_t enable;

}Alarm;

Alarm habit[MAX_ALARM];

static void printAlarm(){
	if(selection < alarmCount){
		uartPuts("Habit ");
		printNumber(selection + 1);
		uartPuts("\r\n");
	}
	else{
		uartPuts("+");
		uartPuts("\r\n");
	}

}

static void setAlarm(){
	printNumber(tempHour);
	uartPuts(":");
	printNumber(tempMin);
	uartPuts("\r\n");
}

static void alarmHandle(event_t ev){

	switch(aState){
	case SCR_DISPLAY_ALARMS:
		if(ev == EV_CW && selection < alarmCount){
			selection++;
			printAlarm();
		}
		else if(ev == EV_CCW && selection > 0){
			selection--;
			printAlarm();
		}
		else if(ev == EV_CLICK && selection == alarmCount && alarmCount < MAX_ALARM){
			alarmCount++;
			printAlarm();
		}
		else if(ev == EV_CLICK && selection < alarmCount){
			aState = ALARM_SET_TIME;
			habit[alarmCount].hour = 0;
			habit[alarmCount].min = 0;
			habit[alarmCount].timerSetMin = 0;
			habit[alarmCount].enable = 0;

			firstPrint = 0;
		}
	break;
	case ALARM_SET_TIME:

		if(ev == EV_CW && firstPrint == 0){
			tempHour = (tempHour + 1) % 25;
			setAlarm();
		}
		else if(ev == EV_CCW && firstPrint == 0){
			tempHour = (tempHour + 24) % 25;
			setAlarm();
		}
		else if(ev == EV_CW && firstPrint == 1){
			tempMin = (tempMin + 1) % 61;
			setAlarm();
		}
		else if(ev == EV_CCW && firstPrint == 1){
			tempMin = (tempMin + 59) % 61;
			setAlarm();
		}
		if(ev == EV_CLICK){
			firstPrint++;
			if(firstPrint >= 2){
				habit[alarmCount].hour = tempHour;
				habit[alarmCount].min = tempMin;
				tempHour = 0;
				tempMin = 0;
				uartPuts("Timer: ");
				uartPuts("\r\n");
				aState = SET_COUNTDOWN_TIMER;
			}
		}
	break;
	case SET_COUNTDOWN_TIMER:

	break;


	}
}

void alarmEnter(void){
	selection = 0;
	printAlarm();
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
    case SCR_ALARM: alarmHandle(ev); break;
    default:       screenStub(ev); break;
    }
}

void menuInit(){
		printScreen();
}

