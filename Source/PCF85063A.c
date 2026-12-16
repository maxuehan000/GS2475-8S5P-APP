/******************************************************************************

  Copyright (C), 2017-2018, Blueway Electronics Co., Ltd.

 ******************************************************************************
  File Name     : PCF85063A.c
  Version       : Initial Draft
  Author        : Robert Shi (63507)
  Created       : 2022/9/21
  Last Modified :
  Description   : Tiny Real-Time Clock/calendar with alarm function and
                  I2C-bus
  Function List :
  History       :
  1.Date        : 2022/9/21
    Author      : Robert Shi (63507)
    Modification: Created file

******************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "n32l40x.h"
#include "McuHal_N32L40X.h"
#include "I2cSoftware.h"
#include "SystemDefs.h"
#include "Board.h"
#include "DataFlash.h"
#include "PCF85063A.h"

#ifdef TIME_INCREMENT
// 初始化时间
void init_time(_RTC_TIME_T *time) 
{    
    time->second = 1;    
	time->minute = 1;    
	time->hour = 1;    
	time->day = 1;    
	//time->Weekday = 1;    
	time->month = 1;    
	time->year = 20;
}
// 判断是否为闰年
int is_leap_year(int year) 
{    
   return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}
// 获取每个月的天数
int get_days_in_month(int month, int year) 
{    
   int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};    
   if (month == 2 && is_leap_year(year)) 
   	{        
   	return 29;    
	}    
   return days[month - 1];
}
// 时间加 1 秒并更新
void increment_time(_RTC_TIME_T *time) 
{    
    time->second++;    
	if (time->second >= 60) 
    {        
       time->second = 0;        
	   time->minute++;       
	   if (time->minute >= 60) 
	   	{            
	   	    time->minute = 0;            
			time->hour++;            
			if (time->hour >= 24) 
			{                
			    time->hour = 0;                
				time->day++;                
				//time->Weekdays = (time->Weekdays % 7) + 1;                
				if (time->day > get_days_in_month(time->month, time->year+2000)) 
				{                    
				    time->day = 1;                    
					time->month++;                    
					if (time->month > 12) 
					{                        
					   time->month = 1;                        
					   time->year++;                    
					}                
				}            
			}        
		}    
  }
}
void TimeCtrl(void)
{
    // ticks 1000ms
    if (TimerRtcFlag == 0)
    {
        return;
    }
 
    TimerRtcFlag = 0;
    if(RtcCheckDateTime(&SystemRtcTime) != false)
		init_time(&SystemRtcTime);
    increment_time(&SystemRtcTime);
}

uint8_t RtcCheckDateTime(_RTC_TIME_T *rtcTime)
{
	uint8_t max;

	if(rtcTime->year >= 200)		// Error year
	{
		return true;
	}

	if(rtcTime->month == 0 || rtcTime->month > 12)	// Error month
	{
		return true;
	}

	max = get_days_in_month(rtcTime->month, rtcTime->year+2000); //RtcGetDaysOfMonth(2000 + rtcTime->year, rtcTime->month);	// Error Day

	if(rtcTime->day == 0 || rtcTime->day > max)
	{
		return true;
	}

	if(rtcTime->hour >= 24			// Error Time
		|| rtcTime->minute >= 60
		|| rtcTime->second >= 60)
	{
		return true;
	}

	return false;
}
#endif
#ifdef RTC_PCF85063A
/*函数is_leap_year()的返回值是判断该年是否闰年*/
uint8_t RtcIsLeapYear(uint16_t year)
{
	uint8_t result;
	result = false;

	if((year % 4 == 0 && year % 100 != 0) || (year % 400 == 0))
	{
		result = true;
	}

	return result;
}

/*函数len_of_month()的返回值为某年year的某月month的天数*/
uint8_t RtcGetDaysOfMonth(uint16_t year, uint8_t month)
{
	uint8_t value;

	if(month == 2)
	{
		if(RtcIsLeapYear(year))
		{
			value = 29;
		}
		else
		{
			value = 28;
		}
	}
	else if(month == 4
		|| month == 6
		|| month == 9
		|| month == 11)
	{
		value = 30;
	}
	else
	{
		value = 31;
	}

	return value;
}

uint16_t RtcGetDaysOfDate(uint8_t year, uint8_t month, uint8_t day)
{
	uint8_t i;
	uint16_t value;

	//计算2000-01-01到当前时间所过的总天数
	value = 0;
	for(i = 0; i < year; i++)
	{
		if(RtcIsLeapYear(2000 + i))
		{
			value += 366;
		}
		else
		{
			value += 365;
		}
	}

	for(i = 1; i < month; i++)
	{
		value += RtcGetDaysOfMonth(2000 + year, i);
	}

	value += (day - 1);

	return value;
}

uint8_t RtcDateToWeek(uint8_t year, uint8_t month, uint8_t day)
{
	uint8_t week;
	uint16_t value;

	value = RtcGetDaysOfDate(year, month, day);

	//计算当前为周几，0为周日 1～6对应周一至周六
	week = (value % 7 + 6) % 7;				// 2000-01-01 为周6

	return week;
}

uint8_t RtcBCDToBin(uint8_t value)
{
	uint8_t low, high;

	low = value & 0x0F;
	high = ((value >> 4) & 0x0F) * 10;

	return high + low;
}

uint8_t RtcBinToBCD(uint8_t value)
{
	uint8_t low, high;

	low = value % 10;
	high = (value / 10) << 4;

	return high + low;
}

volatile uint8_t rtcIsFault;

uint8_t RtcGetPcf85063aTime(void)
{
	uint8_t result;

	result = rtcIsFault;
	if(rtcIsFault == false)
	{
		_RTC_PCF_TIME_T tempTime;
		_RTC_TIME_T readTime;

		result = I2CRtcReadBuffer(RTC_REG_SECONDS, (uint8_t *)tempTime.uc, sizeof(_RTC_PCF_TIME_T));
		if(result != 0)
		{
			rtcIsFault = true;
			return result;
		}

		readTime.second = RtcBCDToBin(tempTime.Seconds & 0x7F);
		readTime.minute = RtcBCDToBin(tempTime.Minutes);
		readTime.hour = RtcBCDToBin(tempTime.Hours);
		readTime.day = RtcBCDToBin(tempTime.Days);
		readTime.month = RtcBCDToBin(tempTime.Months);
		readTime.year = RtcBCDToBin(tempTime.Years);

		result = RtcCheckDateTime(&readTime);
		if(result != 0)
		{
			rtcIsFault = true;
			return result;
		}

		SystemRtcTime = readTime;
		
	}

	return result;
}

uint8_t RtcSetPcf85063aTime(_RTC_TIME_T setTime)
{
	uint8_t result;
	_RTC_PCF_TIME_T tempTime;

	tempTime.Years    = RtcBinToBCD(setTime.year);
	tempTime.Months   = RtcBinToBCD(setTime.month);
	tempTime.Days     = RtcBinToBCD(setTime.day);
	tempTime.Weekdays = RtcBinToBCD(RtcDateToWeek(setTime.year, setTime.month, setTime.day));
	tempTime.Hours    = RtcBinToBCD(setTime.hour);
	tempTime.Minutes  = RtcBinToBCD(setTime.minute);
	tempTime.Seconds  = RtcBinToBCD(setTime.second);

	rtcIsFault = false;
	result = I2CRtcSendBuffer(RTC_REG_SECONDS, (uint8_t *)&tempTime, sizeof(_RTC_PCF_TIME_T));
	if(result != 0)
	{
		rtcIsFault = true;
	}

	return result;
}

// Software reset command
uint8_t RtcPcf85063aReset(void)
{
	uint8_t result;
	uint8_t writeData;

	rtcIsFault = false;
	writeData = RTC_CMD_SW_RESET;
	result = I2CRtcSendBuffer(RTC_REG_CONTROL_1, &writeData, 1);
	if(result != 0)
	{
		rtcIsFault = true;
	}

	return result;
}

void RtcPcf85063aInit(void)
{
	uint8_t result;
	uint8_t rtcReadBuf[16];

	rtcIsFault = false;
	while(1)
	{
		result = I2CRtcReadBuffer(RTC_REG_CONTROL_1, rtcReadBuf, 16);
		if(result != 0)
		{
			rtcIsFault = true;
			return;
		}
		if(rtcReadBuf[RTC_REG_CONTROL_1] == 0 && rtcReadBuf[RTC_REG_CONTROL_2] == 0)
		{
			break;
		}
		else
		{
			result = RtcPcf85063aReset();
			if(result != 0)
			{
				rtcIsFault = true;
				return;
			}
		}
	}

	if(rtcReadBuf[RTC_REG_SECONDS] & 0x80)
	{
		rtcReadBuf[RTC_REG_SECONDS] &= 0x7F;
		result = I2CRtcSendBuffer(RTC_REG_SECONDS, &rtcReadBuf[RTC_REG_SECONDS], sizeof(uint8_t));
		if(result != 0)
		{
			rtcIsFault = true;
			return;
		}
	}

	uint8_t day = RtcBCDToBin(rtcReadBuf[RTC_REG_DAYS]);
	uint8_t month = RtcBCDToBin(rtcReadBuf[RTC_REG_MONTHS]);
	uint8_t year = RtcBCDToBin(rtcReadBuf[RTC_REG_YEARS]);
	uint16_t rtcDays = RtcGetDaysOfDate(year, month, day);
	uint16_t sysDays = RtcGetDaysOfDate(StoreData.timeInfo.year, StoreData.timeInfo.month, StoreData.timeInfo.day);
	if(rtcDays >= sysDays)
	{
		return;
	}

	RtcSetPcf85063aTime(StoreData.timeInfo);
}

void RtcInit(void)
{
	RtcPcf85063aInit();
	RtcGetPcf85063aTime();
}

void RtcGetTime(void)
{
	uint8_t result;
    static uint8_t TimeReCnt = 0;
    
	result = RtcGetPcf85063aTime();
	MCURtcTimer++;
	TimeReCnt++;
	if(result == 0)
	{
	    TimeReCnt = 0;
		BatStatus.Bit.RTCFail = 0; 
	}
	else
	{
	   MCURtcErrTimer++;
	}
	if(TimeReCnt > 5)
	   BatStatus.Bit.RTCFail = 1;
	if(TimeReCnt > 10)
	{ 
	    RtcInit();
        TimeReCnt = 0;
	}
}

void RtcSetTime(_RTC_TIME_T setTime)
{
	uint8_t result;

	result = RtcSetPcf85063aTime(setTime);
	if(result != 0)
	{
	}
}

uint8_t RtcGetWorkState(void)
{
	return rtcIsFault;
}

#endif
