/******************************************************************************

  Copyright (C), 2017-2018, Blueway Electronics Co., Ltd.

 ******************************************************************************
  File Name     : Buzzer.h
  Version       : Initial Draft
  Author        : Robert Shi (63507)
  Created       : 2022/9/24
  Last Modified :
  Description   : Buzzer.c header file
  Function List :
  History       :
  1.Date        : 2022/9/24
    Author      : Robert Shi (63507)
    Modification: Created file

******************************************************************************/

#ifndef __BUZZER_H__
#define __BUZZER_H__


#ifdef __cplusplus
#if __cplusplus
extern "C"{
#endif
#endif /* __cplusplus */


typedef enum
{
	TONE_ID_ALARM,
	TONE_ID_ERROR,
	TONE_ID_PROTECT,
	TONE_ID_INIT,
	TONE_ID_NORMAL,
	TONE_ID_SHUTDOWN,
	TONE_ID_NUM,
} _TONE_ID_T;

#ifdef BUZZER_MODEULE
extern void BuzzerInit(void);
extern void BuzzerManage(void);
extern void BuzzerTonePlay(void);
extern void BuzzerToneSet(uint8_t toneId);
#endif
extern void LedDispaly(void);
extern void LedIsPlaySet(uint8_t val);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */


#endif /* __BUZZER_H__ */
