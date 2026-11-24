/*
 * rtc.h
 *
 *  Created on: Jun 24, 2026
 *      Author: jangm
 */

#ifndef RTC_H_
#define RTC_H_

void rtcInit();
void i2cScan();
int i2cWrite(uint8_t timAddress, uint8_t setTime);
int i2cRead();
int bcdToDec(uint8_t bcd);
uint8_t decToBcd(uint8_t n);
void printTime();


#endif /* RTC_H_ */
