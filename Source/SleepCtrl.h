/*******************************************************************************

  Copyright (C), 2017-2027, Blueway Electronics Co., Ltd.

 *******************************************************************************
  File Name     : SleepCtr.h
  Version       : Initial Draft
  Author        : 60994
  Created       : 2022/10/28
  Last Modified :
  Description   : 
  Function List :
  History       :
  1.Date        : 2022/10/28
    Author      : 60994
    Modification: Created file

*******************************************************************************/

#ifndef __SLEEPCTRL_H__
#define __SLEEPCTRL_H__


#ifdef __cplusplus
#if __cplusplus
extern "C"{
#endif
#endif /* __cplusplus */

#define SLEEP_MAX_COUNT					10*60//120					// 休眠最大时长:120Min
#define SLEEP_DELAY		                6048000             //7*24*60*60*10 //3000				// 3000*0.1S = 300S
#define WAKEUP_TIME		                300					// 300*0.1S = 30S		


extern volatile uint32_t EnterSleepDelay;
extern void Callback_EXTI1_IRQn(void);
extern void Callback_EXTI5_IRQn(void);
extern void Callback_EXTI6_IRQn(void);
extern void Callback_EXTI7_IRQn(void);
extern void Callback_EXTI8_IRQn(void);
extern void Callback_EXTI9_IRQn(void);
extern void Callback_EXTI10_IRQn(void);
extern void Callback_EXTI11_IRQn(void);
extern void Callback_EXTI15_IRQn(void);
extern void Callback_LPTIM_WKUP_IRQn(void);

extern void Sleep_Schedule(void);
extern void SleepStateSet(uint8_t state);
extern uint8_t SleepStateIs(void);
#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */


#endif /* __SLEEPCTR_H__ */


/************************ (C) Blueway Electronics Co. *****END OF FILE*********/


