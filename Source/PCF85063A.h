/******************************************************************************

  Copyright (C), 2017-2018, Blueway Electronics Co., Ltd.

 ******************************************************************************
  File Name     : PCF85063A.h
  Version       : Initial Draft
  Author        : Robert Shi (63507)
  Created       : 2022/9/21
  Last Modified :
  Description   : PCF85063A.c header file
  Function List :
  History       :
  1.Date        : 2022/9/21
    Author      : Robert Shi (63507)
    Modification: Created file

******************************************************************************/


#ifndef __PCF85063A_H__
#define __PCF85063A_H__


#ifdef __MAIN_DEF__
	#define MainDef
#else
	#define MainDef extern
#endif


#ifdef __cplusplus
#if __cplusplus
extern "C"{
#endif
#endif /* __cplusplus */

#define RTC_REG_CONTROL_1			0x00
#define RTC_REG_CONTROL_2			0x01
#define RTC_REG_OFFSET				0x02
#define RTC_REG_RAM_BYTE			0x03
#define RTC_REG_SECONDS				0x04
#define RTC_REG_MINUTES				0x05
#define RTC_REG_HOURS				0x06
#define RTC_REG_DAYS				0x07
#define RTC_REG_WEEKDAYS			0x08
#define RTC_REG_MONTHS				0x09
#define RTC_REG_YEARS				0x0A
#define RTC_REG_SECOND_ALARM		0x0B
#define RTC_REG_MINUTE_ALARM		0x0C
#define RTC_REG_HOUR_ALARM			0x0D
#define RTC_REG_DAY_ALARM			0x0E
#define RTC_REG_WEEKDAY_ALARM		0x0F
#define RTC_REG_TIMER_VALUE			0x10
#define RTC_REG_TIMER_MODE			0x11

#define RTC_CMD_SW_RESET			0x58

typedef union
{
	volatile uint8_t uc;
	struct {
		volatile uint8_t CAP_SEL	:1;		// bit 0 : 0: 7 pF		1: 12.5 pF
		volatile uint8_t M12		:1;		// bit 1 : 0: 24-hour	1: 12-hour
		volatile uint8_t CIE 		:1; 	// bit 2 : 0: disable	1: correction interrupt enable
		uint8_t dummy3				:1; 	// bit 3 : Resreved
		volatile uint8_t SR 		:1; 	// bit 4 : 0: no		1: software reset
		volatile uint8_t STOP 		:1; 	// bit 5 : 0: runs		1: RTC clock is stopped
		uint8_t dummy6	 			:1; 	// bit 6 : Resreved
		volatile uint8_t EXT_TEST	:1;		// bit 7 : 0: normal	1: external clock test mode
	};
}_RTC_CONTROL_1_T;

typedef union
{
	volatile uint8_t uc;
	struct {
		volatile uint8_t COF		:3;		// bit 0-2: CLKOUT control
		volatile uint8_t TF			:1; 	// bit 3 : 0: no		1: flag set when timer interrupt generated
		volatile uint8_t HMI 		:1; 	// bit 4 : 0: disabled	1: half minute interrupt enable
		volatile uint8_t MI 		:1; 	// bit 5 : 0: disabled	1: minute interrupt enable
		volatile uint8_t AF		 	:1; 	// bit 6 : 0: inactive	1: alarm flag active
		volatile uint8_t AIE		:1;		// bit 7 : 0: disabled	1: alarm interrupt enable
	};
}_RTC_CONTROL_2_T;

typedef union
{
	volatile uint8_t uc;
	struct {
		volatile uint8_t OFFSET		:7;		// bit 0-6: offset value
		volatile uint8_t MODE		:1;		// bit 7 : 0: normal mode	1: course mode
	};
}_RTC_OFFSET_T;

typedef union
{
	volatile uint8_t uc;
	struct {
		volatile uint8_t SECONDS	:7;		// bit 0-6: actual seconds coded in BCD format
		volatile uint8_t OS			:1;		// bit 7 : 0: clock integrity is guaranteed 1: oscillator stop
	};
}_RTC_SECONDS_T;

typedef union
{
	volatile uint8_t uc[7];
	struct {
		volatile uint8_t Seconds;			// 04h Seconds
		volatile uint8_t Minutes;			// 05h Minutes
		volatile uint8_t Hours;				// 06h Hours
		volatile uint8_t Days;				// 07h Days
		volatile uint8_t Weekdays;			// 08h Weekdays
		volatile uint8_t Months;			// 09h Months
		volatile uint8_t Years;				// 0Ah Years
	};
}_RTC_PCF_TIME_T;

extern uint8_t RtcBCDToBin(uint8_t value);
extern uint8_t RtcBinToBCD(uint8_t value);
extern uint8_t RtcCheckDateTime(_RTC_TIME_T *rtcTime);
extern uint8_t RtcDateToWeek(uint8_t year, uint8_t month, uint8_t day);
extern uint16_t RtcGetDaysOfDate(uint8_t year, uint8_t month, uint8_t day);
extern uint8_t RtcGetDaysOfMonth(uint16_t year, uint8_t month);
extern void RtcGetTime(void);
extern uint8_t RtcGetWorkState(void);
extern void RtcInit(void);
extern uint8_t RtcIsLeapYear(uint16_t year);
extern void RtcSetTime(_RTC_TIME_T setTime);

//extern void init_time(_RTC_TIME_T *time); 
//extern void increment_time(_RTC_TIME_T *time); 
extern void TimeCtrl(void);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */


#endif /* __PCF85063A_H__ */


