/*
 * rtc.h
 *
 *  Created on: Jun 24, 2026
 *      Author: jangm
 */

#ifndef RTC_H_
#define RTC_H_

void rtcInit();

int i2cWrite(uint8_t timAddress, uint8_t setTime);
int i2cRead();
int bcdToDec(uint8_t bcd);
uint8_t decToBcd(uint8_t n);
void printTime();

uint32_t probe(uint8_t addr);
void i2cScan();

void eepromWriteByte(uint16_t memAddr, uint8_t data);
uint8_t eepromReadByte(uint16_t memAddr);

#endif /* RTC_H_ */
