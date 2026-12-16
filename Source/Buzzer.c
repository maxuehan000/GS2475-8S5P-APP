/******************************************************************************

  Copyright (C), 2017-2018, Blueway Electronics Co., Ltd.

 ******************************************************************************
  File Name     : Buzzer.c
  Version       : Initial Draft
  Author        : Robert Shi (63507)
  Created       : 2022/9/24
  Last Modified :
  Description   : Buzzer drive
  Function List :
              char
              Music_Set
  History       :
  1.Date        : 2022/9/24
    Author      : Robert Shi (63507)
    Modification: Created file

******************************************************************************/


#include "n32l40x.h"
#include "McuHal_N32L40X.h"
#include "SystemDefs.h"
#include "Board.h"
#include "Buzzer.h"
#include "DataFlash.h"
#include "BmsCtrl.h"
#include "SocCalc.h"

#ifdef BUZZER_MODEULE

#define TONE_P25		(25)		        // 25 *10ms
#define TONE_P75		(75)		        // 75 *10ms
#define TONE_P175		(175)		        // 175 *10ms
#define TONE_P275		(275)		        // 275 *10ms

#define TONE_HIGH		2
#define TONE_LOW		1
#define TONE_STOP		0


const uint16_t (*buzzerTonePos)[2];

const uint16_t MUSIC_PROTECT[][2] =
{
	{TONE_HIGH, TONE_P25},
	{TONE_LOW, TONE_P175},
	{TONE_STOP, 0}
};

const uint16_t MUSIC_ALARM[][2] =
{
	{TONE_HIGH, TONE_P25},
	{TONE_LOW, TONE_P275},
	{TONE_STOP, 0}
};

const uint16_t MUSIC_ERROR[][2] =
{
	{TONE_HIGH, TONE_P25},
	{TONE_LOW, TONE_P75},
	{TONE_STOP, 0}
};

const uint16_t MUSIC_INIT[][2] =
{
	{TONE_HIGH, TONE_P25},
	{TONE_LOW, TONE_P25},
	{TONE_HIGH, TONE_P25},
	{TONE_LOW, TONE_P25},	
	{TONE_HIGH, TONE_P25},
	{TONE_LOW, TONE_P25},	
	{TONE_STOP, 0}
};
const uint16_t MUSIC_NORMAL[][2] =
{
	{TONE_HIGH, TONE_P175},
	{TONE_STOP, 0}
};
const uint16_t MUSIC_SHUTDOWN[][2] =
{
	{TONE_HIGH, TONE_P175},
	{TONE_STOP, 0}
};

static volatile uint16_t toneMeter;
static volatile uint8_t toneIsPlay;

void BuzzerTonePlay(void)
{
	uint16_t tone;

	tone = buzzerTonePos[0][0];
	toneMeter = buzzerTonePos[0][1];

	if(tone != TONE_STOP)				// Set tone frequency
	{
		if(tone == TONE_HIGH)
		{
			PWM_BUZZER_ON();
		}
		else
		{
			PWM_BUZZER_OFF();
		}
	}
	else
	{
		PWM_BUZZER_OFF();
	}

	buzzerTonePos += 1;
}

void BuzzerToneSet(uint8_t toneId)
{
    if(BmsIsFactoryTest())
    {
        return;
    }

    if(toneIsPlay == true)
    {
        return;
    }

    switch(toneId)
    {
        case TONE_ID_ALARM:
		    buzzerTonePos = MUSIC_ALARM;
            break;
        case TONE_ID_ERROR:
            buzzerTonePos = MUSIC_ERROR;
            break;
        case TONE_ID_PROTECT:
            buzzerTonePos = MUSIC_PROTECT;
            break;
        case TONE_ID_INIT:
            buzzerTonePos = MUSIC_INIT;
            break;
        case TONE_ID_NORMAL:
            buzzerTonePos = MUSIC_NORMAL;
            break;
        case TONE_ID_SHUTDOWN:
            buzzerTonePos = MUSIC_SHUTDOWN;
            break;
		default:
            toneIsPlay = false;
			break;    
    }

	toneIsPlay = true;
	BuzzerTonePlay();
}

void BuzzerManage(void)
{
	static uint16_t timeCount = 0;

	if(toneIsPlay)
	{
		timeCount += 1;
		if(timeCount >= toneMeter)
		{
			timeCount = 0;
			BuzzerTonePlay();
		}

		if(toneMeter == 0)
		{
			toneIsPlay = false;
			PWM_BUZZER_OFF();
		}
	}
}

void BuzzerInit(void)
{
	toneIsPlay = false;
	toneMeter = 0;
}
#endif

#if 0
#define BLINK1_ON_TIME      50      // ticks N*10ms
#define BLINK1_OFF_TIME     50      // ticks N*10ms
#define BLINK2_ON_TIME      50      // ticks N*10ms
#define BLINK2_OFF_TIME     100      // ticks N*10ms
#define BLINK3_ON_TIME      50      // ticks N*10ms
#define BLINK3_OFF_TIME     150      // ticks N*10ms

#define PLAY_SOC_25         25
#define PLAY_SOC_50         50
#define PLAY_SOC_75         75
#define PLAY_SOC_100        100

typedef enum
{
	LED_MODE_OFF,      
	LED_MODE_ON, 
	LED_MODE_BLINK1,
	LED_MODE_BLINK2,
	LED_MODE_BLINK3,
	LED_MODE_NUM
}_LED_MODE_T;

volatile uint8_t LedIsPlay;
void LedIsPlaySet(uint8_t val)
{
    LedIsPlay = val;
}
void RunLedPlay(_LED_MODE_T val)
{
    static uint16_t blinkCnt = 0;
    
    if(false == LedIsPlay)
    {
        blinkCnt = 0;
        LED_RUN_OFF();
        return;
    }
    blinkCnt++;

    switch(val)
    {
        case LED_MODE_OFF:
            LED_RUN_OFF();
            blinkCnt = 0;
            break;
        case LED_MODE_ON:
            LED_RUN_ON();
            blinkCnt = 0;
            break;
        case LED_MODE_BLINK1:
            if(blinkCnt < BLINK1_ON_TIME)
            {
                LED_RUN_ON();
            }
            else if(blinkCnt < BLINK1_OFF_TIME)
            {
                LED_RUN_OFF();
            }
            else
            {
                blinkCnt = 0;
            }
            break;
        case LED_MODE_BLINK2:
            if(blinkCnt < BLINK2_ON_TIME)
            {
                LED_RUN_ON();
            }
            else if(blinkCnt < BLINK2_OFF_TIME)
            {
                LED_RUN_OFF();
            }
            else
            {
                blinkCnt = 0;
            }
            break ;     
        case LED_MODE_BLINK3:
            if(blinkCnt < BLINK3_ON_TIME)
            {
                LED_RUN_ON();
            }
            else if(blinkCnt < BLINK3_OFF_TIME)
            {
                LED_RUN_OFF();
            }
            else
            {
                blinkCnt = 0;
            }
            break ; 
                
        default:
    	    blinkCnt = 0;
    		break;    
    }
}
void AlarmLedPlay(_LED_MODE_T val)
{
    static uint16_t blinkCnt = 0;
    if(false == LedIsPlay)
    {
        blinkCnt = 0;
        LED_ALARM_OFF();
        return;
    }
    
    blinkCnt++;
    switch(val)
    {
        case LED_MODE_OFF:
            LED_ALARM_OFF();
            blinkCnt = 0;
            break;
        case LED_MODE_ON:
            LED_ALARM_ON();
            blinkCnt = 0;
            break;
        case LED_MODE_BLINK1:
            if(blinkCnt < BLINK1_ON_TIME)
            {
                LED_ALARM_ON();
            }
            else if(blinkCnt < BLINK1_OFF_TIME)
            {
                LED_ALARM_OFF();
            }
            else
            {
                blinkCnt = 0;
            }
            break;
        case LED_MODE_BLINK2:
            if(blinkCnt < BLINK2_ON_TIME)
            {
                LED_ALARM_ON();
            }
            else if(blinkCnt < BLINK2_OFF_TIME)
            {
                LED_ALARM_OFF();
            }
            else
            {
                blinkCnt = 0;
            }
            break;      
        case LED_MODE_BLINK3:
            if(blinkCnt < BLINK3_ON_TIME)
            {
                LED_ALARM_ON();
            }
            else if(blinkCnt < BLINK3_OFF_TIME)
            {
                LED_ALARM_OFF();
            }
            else
            {
                blinkCnt = 0;
            }
            break;  
                
        default:
    	    blinkCnt = 0;
    		break;    
    }
}
#ifdef SOCLED_MODEULE
void SocLedPlay(uint8_t val)
{
    static uint16_t blinkCnt = 0;

    if(false == LedIsPlay)
    {
        blinkCnt = 0;
        LED2_OFF();
        LED3_OFF();
        LED4_OFF();
        LED1_OFF();
        return;
    }

    blinkCnt++;
    if(val == 0)
    {
        LED2_OFF();
        LED3_OFF();
        LED4_OFF();
        LED1_OFF();
    }
    else if(val < PLAY_SOC_25)
    {
        LED2_OFF();
        LED3_OFF();
        LED4_OFF();
        if(blinkCnt < BLINK2_ON_TIME)
        {
            LED1_ON();
        }
        else if(blinkCnt < BLINK2_OFF_TIME)
        {
            LED1_OFF();
        }
        else
        {
            blinkCnt = 0;
        }
    }
    else if(val < PLAY_SOC_50)
    {
        LED1_ON();
        LED3_OFF();
        LED4_OFF();
        if(blinkCnt < BLINK2_ON_TIME)
        {
            LED2_ON();
        }
        else if(blinkCnt < BLINK2_OFF_TIME)
        {
            LED2_OFF();
        }
        else
        {
            blinkCnt = 0;
        }
    }
    else if(val < PLAY_SOC_75)
    {
        LED1_ON();
        LED2_ON();
        LED4_OFF();
        if(blinkCnt < BLINK2_ON_TIME)
        {
            LED3_ON();
        }
        else if(blinkCnt < BLINK2_OFF_TIME)
        {
            LED3_OFF();
        }
        else
        {
            blinkCnt = 0;
        }
    }
    else if(val < PLAY_SOC_100)
    {
        LED1_ON();
        LED2_ON();
        LED3_ON();
        if(blinkCnt < BLINK2_ON_TIME)
        {
            LED4_ON();
        }
        else if(blinkCnt < BLINK2_OFF_TIME)
        {
            LED4_OFF();
        }
        else
        {
            blinkCnt = 0;
        }
    }
    else
    {
        LED1_ON();
        LED2_ON();
        LED3_ON();
        LED4_ON();
        blinkCnt = 0;
    }
}
#endif
void LedDispaly(void)
{
    if(BmsIsFactoryTest())
    {
        return;
    }
    
    switch(BmsGetMode())
    {
        case BMS_MODE_IDLE:
        {
            RunLedPlay(LED_MODE_ON);
#ifdef SOCLED_MODEULE
            SocLedPlay(SocAhCnt.SocDis);
#endif            
            if(((BatStatus.Byte.B0Chg&0xFE) || BatStatus.Byte.B1Dis))
            {
                AlarmLedPlay(LED_MODE_ON);
            }
            else if(BatAlarmStates.CUT || BatAlarmStates.COT
               || BatAlarmStates.COV||BatAlarmStates.POV
               || BatAlarmStates.COC)
            {
                AlarmLedPlay(LED_MODE_BLINK3);
            }
            else if(BatAlarmStates.DOT || BatAlarmStates.DOT
               || BatAlarmStates.DUV || BatAlarmStates.PUV
               || BatAlarmStates.DOC || BatAlarmStates.MOT)
            {
                AlarmLedPlay(LED_MODE_BLINK3);
            }
            else
            {
                AlarmLedPlay(LED_MODE_OFF);
            }
        }
        break;
        case BMS_MODE_CHG:
        {
            RunLedPlay(LED_MODE_ON);
#ifdef SOCLED_MODEULE			
            SocLedPlay(SocAhCnt.SocDis);
#endif
            if(BatStatus.Byte.B0Chg&0xFE)
            {
                AlarmLedPlay(LED_MODE_ON);
            }
            else if(BatAlarmStates.CUT || BatAlarmStates.COT
               || BatAlarmStates.COV||BatAlarmStates.POV
               || BatAlarmStates.COC)
            {
                AlarmLedPlay(LED_MODE_BLINK3);
            }
            else
            {
                AlarmLedPlay(LED_MODE_OFF);
            }        
        }
        break;
        case BMS_MODE_DSG:
        {
#ifdef SOCLED_MODEULE			
            SocLedPlay(SocAhCnt.SocDis);
#endif
            RunLedPlay(LED_MODE_BLINK3);
            if(BatStatus.Byte.B1Dis)
            {
                AlarmLedPlay(LED_MODE_ON);
            }
            else if(BatAlarmStates.DOT || BatAlarmStates.DOT
               || BatAlarmStates.DUV || BatAlarmStates.PUV
               || BatAlarmStates.DOC || BatAlarmStates.MOT)
            {
                AlarmLedPlay(LED_MODE_BLINK3);
            }
            else
            {
                AlarmLedPlay(LED_MODE_OFF);
            }
        }
        break;
        case BMS_MODE_SLEEP:
        {
            RunLedPlay(LED_MODE_OFF);
            AlarmLedPlay(LED_MODE_OFF);
#ifdef SOCLED_MODEULE			
            SocLedPlay(0);
#endif
        }
        break;
        case BMS_MODE_SHUTDOWN:
        {
            RunLedPlay(LED_MODE_BLINK1);
            AlarmLedPlay(LED_MODE_BLINK1);
#ifdef SOCLED_MODEULE
            SocLedPlay(100);
#endif
        }
        break;
        
		default:
			break;    
    }
}


#endif
