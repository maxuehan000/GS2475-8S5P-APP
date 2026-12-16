/*****************************************************************************
 * Copyright (c) 2019, Nations Technologies Inc.
 *
 * All rights reserved.
 * ****************************************************************************
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * - Redistributions of source code must retain the above copyright notice,
 * this list of conditions and the disclaimer below.
 *
 * Nations' name may not be used to endorse or promote products derived from
 * this software without specific prior written permission.
 *
 * DISCLAIMER: THIS SOFTWARE IS PROVIDED BY NATIONS "AS IS" AND ANY EXPRESS OR
 * IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
 * MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NON-INFRINGEMENT ARE
 * DISCLAIMED. IN NO EVENT SHALL NATIONS BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA,
 * OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
 * LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
 * NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE,
 * EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 * ****************************************************************************/

/**
 * @file n32l40x_it.c
 * @author Nations
 * @version v1.0.0
 *
 * @copyright Copyright (c) 2019, Nations Technologies Inc. All rights reserved.
 */

#include "n32l40x.h"
#include "SystemDefs.h"
#include "UartDebug.h"
#include "AdcConvert.h"
#include "N32L40x_it.h"
#include "Board.h"
#include "n32l40x_lptim.h"
#include "SleepCtrl.h"
//#include "CanConfig.h"
//#include "UartHostCom.h"
//#include "UartBmsCom.h"
//#include "UartLcdCom.h"



/** @addtogroup N32L40x_StdPeriph_Template
 * @{
 */

/******************************************************************************/
/*            Cortex-M4 Processor Exceptions Handlers                         */
/******************************************************************************/

/**
 * @brief  This function handles NMI exception.
 */
void NMI_Handler(void)
{
}

/**
 * @brief  This function handles Hard Fault exception.
 */
void HardFault_Handler(void)
{
	/* Go to infinite loop when Hard Fault exception occurs */
	while(1)
	{
	}
}

/**
 * @brief  This function handles Memory Manage exception.
 */
void MemManage_Handler(void)
{
	/* Go to infinite loop when Memory Manage exception occurs */
	while(1)
	{
	}
}

/**
 * @brief  This function handles Bus Fault exception.
 */
void BusFault_Handler(void)
{
	/* Go to infinite loop when Bus Fault exception occurs */
	while(1)
	{
	}
}

/**
 * @brief  This function handles Usage Fault exception.
 */
void UsageFault_Handler(void)
{
	/* Go to infinite loop when Usage Fault exception occurs */
	while(1)
	{
	}
}

/**
 * @brief  This function handles SVCall exception.
 */
void SVC_Handler(void)
{
}

/**
 * @brief  This function handles Debug Monitor exception.
 */
void DebugMon_Handler(void)
{
}

/**
 * @brief  This function handles SysTick Handler.
 */
void SysTick_Handler(void)
{
	TimeBaseManager();
}

/**
 * @brief  This function handles DMA interrupt request defined in main.h .
 */
void DMA_IRQ_HANDLER(void)
{
}
#if(MUL_BAG_ENABLE == 1)
void CompIntCallBack(void);
void COMP_1_2_IRQHandler(void)
{
	if(RESET != COMP_GetIntStsOneComp(COMP2))
	{ /*200mv压差才能保证普通干扰不误触发*/
//		ProtectShortCallback();
       CompIntCallBack();
		EXTI_ClrITPendBit(EXTI_LINE22);
	}
   COMP->INTSTS=0; 
}
#endif
/**
 * @brief  This function handles USART1 global interrupt request.
 */
void USART1_IRQHandler(void)
{
	if(USART_GetIntStatus(USART1, USART_INT_RXDNE) != RESET)
	{
//		UartReceive();
	}
	if(USART_GetIntStatus(USART1, USART_INT_IDLEF) != RESET)
	{
		USART_ClrFlag(USART1, USART_FLAG_IDLEF);
	}
	if(USART_GetIntStatus(USART1, USART_INT_TXC) != RESET)
	{
		UartSend();
		USART_ClrFlag(USART1, USART_FLAG_TXC);
	}
	USART_ClrFlag(USART1, USART_FLAG_OREF);
	USART_ClrFlag(USART1, USART_FLAG_NEF);
	USART_ClrFlag(USART1, USART_FLAG_FEF);
	USART_ClrFlag(USART1, USART_FLAG_PEF);
}
#ifdef LCDPLAY_MODEULE
/**
 * @brief  This function handles USART2 global interrupt request.
 */
void USART2_IRQHandler(void)
{
	uint8_t rxData;

	if(USART_GetIntStatus(USART2, USART_INT_RXDNE) != RESET)
	{
		rxData = USART_ReceiveData(USART2);		
		UartLcdReceive(rxData);
	}
	if(USART_GetIntStatus(USART2, USART_INT_IDLEF) != RESET)
	{
		USART_ClrFlag(USART2, USART_FLAG_IDLEF);
	}
	if(USART_GetIntStatus(USART2, USART_INT_TXC) != RESET)
	{	
		UartLcdTxCallback();
		USART_ClrFlag(USART2, USART_FLAG_TXC);
	}
	USART_ClrFlag(USART2, USART_FLAG_OREF);
	USART_ClrFlag(USART2, USART_FLAG_NEF);
	USART_ClrFlag(USART2, USART_FLAG_FEF);
	USART_ClrFlag(USART2, USART_FLAG_PEF);
}
#endif
/**
 * @brief  This function handles USART3 global interrupt request.
 */
 
void LPUART_IRQHandler(void)
{
    if (LPUART_GetIntStatus(LPUART_INT_FIFO_NE) != RESET)
    {
        /* Read one byte from the receive data register */
		UartHosReceive();
    }

    if (LPUART_GetIntStatus(LPUART_INT_TXC) != RESET)
    {
        /* Clear TXC Pending Bit */
        LPUART_ClrIntPendingBit(LPUART_INT_TXC);  
		    UartLPSend();
    }        
}
void USART3_IRQHandler(void)
{
	//uint8_t rxData;

	if(USART_GetIntStatus(USART3, USART_INT_RXDNE) != RESET)
	{
    	//rxData = USART_ReceiveData(USART3);
    	//UartHostReceive(rxData);
//    	UartReceive();
	}
	if(USART_GetIntStatus(USART3, USART_INT_IDLEF) != RESET)
	{
		USART_ClrFlag(USART3, USART_FLAG_IDLEF);
	}
	if(USART_GetIntStatus(USART3, USART_INT_TXC) != RESET)
	{
	    //UartHostTxCallback();
	    UartSend();
		USART_ClrFlag(USART3, USART_FLAG_TXC);
	}
	USART_ClrFlag(USART3, USART_FLAG_OREF);
	USART_ClrFlag(USART3, USART_FLAG_NEF);
	USART_ClrFlag(USART3, USART_FLAG_FEF);
	USART_ClrFlag(USART3, USART_FLAG_PEF);
}
#ifdef UARTBMS_MODEULE
/**
 * @brief  This function handles UART4 global interrupt request.
 */
void UART4_IRQHandler(void)
{
	uint8_t rxData;
	
	if(USART_GetIntStatus(UART4, USART_INT_RXDNE) != RESET)
	{
    	rxData = USART_ReceiveData(UART4);
    	UartBmsReceive(rxData);
	}
	if(USART_GetIntStatus(UART4, USART_INT_IDLEF) != RESET)
	{
		USART_ClrFlag(UART4, USART_FLAG_IDLEF);
	}
	if(USART_GetIntStatus(UART4, USART_INT_TXC) != RESET)
	{
	    UartBmsTxCallback();
		USART_ClrFlag(UART4, USART_FLAG_TXC);
	}
//	USART_ClrFlag(UART4, USART_FLAG_OREF);
//	USART_ClrFlag(UART4, USART_FLAG_NEF);
//	USART_ClrFlag(UART4, USART_FLAG_FEF);
//	USART_ClrFlag(UART4, USART_FLAG_PEF);
}
#endif

void UART5_IRQHandler(void)
{
//	uint8_t rxData;

	if(USART_GetIntStatus(UART5, USART_INT_RXDNE) != RESET)
	{
//    	rxData = USART_ReceiveData(UART5);
    	//UartHostReceive(rxData);
    	UartReceive();
	}
	if(USART_GetIntStatus(UART5, USART_INT_IDLEF) != RESET)
	{
		USART_ClrFlag(UART5, USART_FLAG_IDLEF);
	}
	if(USART_GetIntStatus(UART5, USART_INT_TXC) != RESET)
	{
	    //UartHostTxCallback();
	    UartSend();
		USART_ClrFlag(UART5, USART_FLAG_TXC);
	}
	USART_ClrFlag(UART5, USART_FLAG_OREF);
	USART_ClrFlag(UART5, USART_FLAG_NEF);
	USART_ClrFlag(UART5, USART_FLAG_FEF);
	USART_ClrFlag(UART5, USART_FLAG_PEF);
}
/**
 * @brief  This function handles ADC global interrupts requests.
 */
void ADC_IRQHandler(void)
{
	/* Clear ADC End of conversion interrupt */
	ADC_ClearIntPendingBit(ADC, ADC_INT_ENDC);
	AdcConvertStart();
}

/**
 * @brief  This function handles TIM2 global interrupt request.
 */
void TIM2_IRQHandler(void)
{
	if(RESET != TIM_GetIntStatus(TIM2, TIM_INT_UPDATE))
	{
		TIM_ClrIntPendingBit(TIM2, TIM_INT_UPDATE);
	}

	if(RESET != TIM_GetIntStatus(TIM2, TIM_INT_CC1))
	{
	    /* Clear TIM2 Capture compare interrupt pending bit */
	    TIM_ClrIntPendingBit(TIM2, TIM_INT_CC1);
	}
}

/**
 * @brief  This function handles LPTIM_WKUP global interrupts requests.
 */
void LPTIM_WKUP_IRQHandler(void)
{
    if (LPTIM_IsActiveFlag_CMPM(LPTIM) != RESET)
    {
        Callback_LPTIM_WKUP_IRQn();
        LPTIM_ClearFLAG_CMPM(LPTIM);
        EXTI_ClrITPendBit(EXTI_LINE24);
    }
}

/**
 * @brief  This function handles CAN RX0 Handler.
 */
void EXTI1_IRQHandler(void)
{
    if(RESET != EXTI_GetITStatus(EXTI_LINE1))
    {
        Callback_EXTI1_IRQn();
        EXTI_ClrITPendBit(EXTI_LINE1);  
    }
}		
void EXTI9_5_IRQHandler(void)
{
    if(RESET != EXTI_GetITStatus(EXTI_LINE5))
    {
        Callback_EXTI5_IRQn();
        EXTI_ClrITPendBit(EXTI_LINE5);  
    }
    if(RESET != EXTI_GetITStatus(EXTI_LINE6))
    {
        Callback_EXTI6_IRQn();
        EXTI_ClrITPendBit(EXTI_LINE6);  
    }	
    if(RESET != EXTI_GetITStatus(EXTI_LINE7))
    {
        Callback_EXTI7_IRQn();
        EXTI_ClrITPendBit(EXTI_LINE7);  
    }
    if(RESET != EXTI_GetITStatus(EXTI_LINE8))
    {
        Callback_EXTI8_IRQn();
        EXTI_ClrITPendBit(EXTI_LINE8);  
    }    
    if(RESET != EXTI_GetITStatus(EXTI_LINE9))
    {
        Callback_EXTI9_IRQn();
        EXTI_ClrITPendBit(EXTI_LINE9);  
    }   
    
}

void EXTI15_10_IRQHandler(void)
{
    if(RESET != EXTI_GetITStatus(EXTI_LINE10))
    {
        Callback_EXTI10_IRQn();
        EXTI_ClrITPendBit(EXTI_LINE10);  
    }       
    if(RESET != EXTI_GetITStatus(EXTI_LINE11))
    {
        Callback_EXTI11_IRQn();
        EXTI_ClrITPendBit(EXTI_LINE11);  
    }       
    if(RESET != EXTI_GetITStatus(EXTI_LINE15))
    {
        Callback_EXTI15_IRQn();
        EXTI_ClrITPendBit(EXTI_LINE15);  
    }   
}

