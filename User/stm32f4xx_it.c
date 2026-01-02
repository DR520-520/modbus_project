/**
  ******************************************************************************
  * @file    FMC_SDRAM/stm32f4xx_it.c 
  * @author  MCD Application Team
  * @version V1.0.1
  * @date    11-November-2013
  * @brief   Main Interrupt Service Routines.
  *         This file provides template for all exceptions handler and
  *         peripherals interrupt service routine.
  ******************************************************************************
  * @attention
  *
  * <h2><center>&copy; COPYRIGHT 2013 STMicroelectronics</center></h2>
  *
  * Licensed under MCD-ST Liberty SW License Agreement V2, (the "License");
  * You may not use this file except in compliance with the License.
  * You may obtain a copy of the License at:
  *
  *        http://www.st.com/software_license_agreement_liberty_v2
  *
  * Unless required by applicable law or agreed to in writing, software 
  * distributed under the License is distributed on an "AS IS" BASIS, 
  * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
  * See the License for the specific language governing permissions and
  * limitations under the License.
  *
  ******************************************************************************
  */

/* Includes ------------------------------------------------------------------*/
#include "stm32f4xx_it.h"
#include "bsp_led.h"
#include "usart.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

/*====================================外部引用=============================================*/
extern QueueHandle_t xQueueUsart;

/*====================================中断函数=============================================*/
/** @addtogroup STM32F429I_DISCOVERY_Examples
  * @{
  */

/** @addtogroup FMC_SDRAM
  * @{
  */ 

/* Private typedef -----------------------------------------------------------*/
/* Private define ------------------------------------------------------------*/
/* Private macro -------------------------------------------------------------*/
/* Private variables ---------------------------------------------------------*/
/* Private function prototypes -----------------------------------------------*/
/* Private functions ---------------------------------------------------------*/

/******************************************************************************/
/*            Cortex-M4 Processor Exceptions Handlers                         */
/******************************************************************************/

/**
  * @brief  This function handles NMI exception.
  * @param  None
  * @retval None
  */
void NMI_Handler(void)
{
}

/**
  * @brief  This function handles Hard Fault exception.
  * @param  None
  * @retval None
  */
void HardFault_Handler(void)
{
  /* Go to infinite loop when Hard Fault exception occurs */
  while (1)
  {
		LED_RED;
	}
}

/**
  * @brief  This function handles Memory Manage exception.
  * @param  None
  * @retval None
  */
void MemManage_Handler(void)
{
  /* Go to infinite loop when Memory Manage exception occurs */
  while (1)
  {}
}

/**
  * @brief  This function handles Bus Fault exception.
  * @param  None
  * @retval None
  */
void BusFault_Handler(void)
{
  /* Go to infinite loop when Bus Fault exception occurs */
  while (1)
  {}
}

/**
  * @brief  This function handles Usage Fault exception.
  * @param  None
  * @retval None
  */
void UsageFault_Handler(void)
{
  /* Go to infinite loop when Usage Fault exception occurs */
  while (1)
  {}
}

/**
  * @brief  This function handles Debug Monitor exception.
  * @param  None
  * @retval None
  */
void DebugMon_Handler(void)
{}

/**
  * @brief  This function handles SVCall exception.
  * @param  None
  * @retval None
  */
//void SVC_Handler(void)
//{}

///**
//  * @brief  This function handles PendSV_Handler exception.
//  * @param  None
//  * @retval None
//  */
//void PendSV_Handler(void)
//{}

/**
  * @brief  This function handles SysTick Handler.
  * @param  None
  * @retval None
  */
extern void xPortSysTickHandler(void);
void SysTick_Handler(void)
{
    if(xTaskGetSchedulerState()!=taskSCHEDULER_NOT_STARTED)//系统已经运行
    {
        xPortSysTickHandler();
    }
}

void USART1_IRQHandler(void) {
	BaseType_t xHigherPriorityTaskWoken;
  xHigherPriorityTaskWoken = pdFALSE;
	if(USART_GetITStatus(USART1, USART_IT_IDLE) == SET) {
		volatile uint32_t temp;
		uint8_t nextWrite;
		
		temp = USART1->SR;
		temp = USART1->DR;
		(void)temp;
		
		usart_rxBufferPtr.start = usart_rxBufferPtr.curPos;
		usart_rxBufferPtr.curPos = USART0_RX_BUFSIZE - DMA_GetCurrDataCounter(DMA2_Stream5);
		if(usart_rxBufferPtr.start >= usart_rxBufferPtr.curPos) {
			usart_rxBufferPtr.len = USART0_RX_BUFSIZE - usart_rxBufferPtr.start + usart_rxBufferPtr.curPos;
		}else {
			usart_rxBufferPtr.len = usart_rxBufferPtr.curPos - usart_rxBufferPtr.start;
		}
		
		//长度为0直接返回
		if(usart_rxBufferPtr.len == 0) {
			return ;
		} 
		
		//判断是否需要回卷
		nextWrite = rx_frameQueen.frameWriteIdx + 1;
        if (nextWrite == NUM) {
            nextWrite = 0;
        }
		
		//盘点队列是否满，如果满直接丢弃这一帧
		if (nextWrite == rx_frameQueen.frameReadIdx) {
            return;
        }
				
		rx_frameQueen.framesBuffer[rx_frameQueen.frameWriteIdx].frame_Start = usart_rxBufferPtr.start;
		rx_frameQueen.framesBuffer[rx_frameQueen.frameWriteIdx].frame_Len = usart_rxBufferPtr.len;				
/*====================================队列发送=============================================*/	
		BaseType_t xQueueUsartISR;
		xQueueUsartISR = xQueueSendFromISR(xQueueUsart, &rx_frameQueen.framesBuffer[rx_frameQueen.frameWriteIdx], 
																			&xHigherPriorityTaskWoken);	
		if(xQueueUsartISR != pdTRUE) {
			printf("send xQueueUsart failed!!\n");
		}
/*====================================END=============================================*/
		rx_frameQueen.frameWriteIdx = nextWrite;
		portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
	}
}

/******************************************************************************/
/*                 STM32F4xx Peripherals Interrupt Handlers                   */
/*  Add here the Interrupt Handler for the used peripheral(s) (PPP), for the  */
/*  available peripheral interrupt handler's name please refer to the startup */
/*  file (startup_stm32f429_439xx.s).                         */
/******************************************************************************/

/**
  * @}
  */ 

/**
  * @}
  */ 

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
