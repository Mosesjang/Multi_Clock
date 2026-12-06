/*
 * menu.h
 *
 *  Created on: Oct 6, 2026
 *      Author: j
 */

#ifndef MENU_H_
#define MENU_H_


typedef enum { EV_NONE, EV_CW, EV_CCW, EV_CLICK, EV_HOLD } event_t;
typedef enum { SCR_MENU, SCR_CLOCK, SCR_ALARM, SCR_POMODORO,
			   SCR_SET_CLOCK, SCR_DISPLAY_CLOCK} screen_t;
typedef enum { P_SET, P_RUN, P_PAUSED, P_DONE} pState_t;
typedef enum { SCR_DISPLAY_ALARMS, ALARM_SET_TIME,
					SET_COUNTDOWN_TIMER, NFC_REGISTER, ENABLE_ALARM}aState_t;


void menuInit(void);
void menuUpdate(event_t ev);
void menuUpdate(event_t ev);


#endif /* MENU_H_ */
