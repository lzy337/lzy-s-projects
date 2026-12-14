/**
  ******************************************************************************
  * @file    Project/STM32F10x_StdPeriph_Template/stm32f10x_it.c 
  * @author  MCD Application Team
  * @version V3.5.0
  * @date    08-April-2011
  * @brief   Main Interrupt Service Routines.
  *          This file provides template for all exceptions handler and 
  *          peripherals interrupt service routine.
  ******************************************************************************
  * @attention
  *
  * THE PRESENT FIRMWARE WHICH IS FOR GUIDANCE ONLY AIMS AT PROVIDING CUSTOMERS
  * WITH CODING INFORMATION REGARDING THEIR PRODUCTS IN ORDER FOR THEM TO SAVE
  * TIME. AS A RESULT, STMICROELECTRONICS SHALL NOT BE HELD LIABLE FOR ANY
  * DIRECT, INDIRECT OR CONSEQUENTIAL DAMAGES WITH RESPECT TO ANY CLAIMS ARISING
  * FROM THE CONTENT OF SUCH FIRMWARE AND/OR THE USE MADE BY CUSTOMERS OF THE
  * CODING INFORMATION CONTAINED HEREIN IN CONNECTION WITH THEIR PRODUCTS.
  *
  * <h2><center>&copy; COPYRIGHT 2011 STMicroelectronics</center></h2>
  ******************************************************************************
  */

/* Includes ------------------------------------------------------------------*/
#include "stm32f10x_it.h"

/** @addtogroup STM32F10x_StdPeriph_Template
  * @{
  */

/* Private typedef -----------------------------------------------------------*/
/* Private define ------------------------------------------------------------*/
/* Private macro -------------------------------------------------------------*/
/* Private variables ---------------------------------------------------------*/
/* Private function prototypes -----------------------------------------------*/
/* Private functions ---------------------------------------------------------*/

/******************************************************************************/
/*            Cortex-M3 Processor Exceptions Handlers                         */
/******************************************************************************/

/**
  * @brief  处理不可屏蔽中断，当前预留。
  * @param  None
  * @retval None
  */
void NMI_Handler(void)
{
  /* 当前没有为不可屏蔽中断安排业务处理，执行到函数末尾即返回。 */
}

/**
  * @brief  发生硬件故障时停在循环中，便于调试定位。
  * @param  None
  * @retval None
  */
void HardFault_Handler(void)
{
  /* Go to infinite loop when Hard Fault exception occurs */
  /* 硬件故障发生后停留在此处，便于调试时查看故障寄存器和调用栈。 */
  while (1)
  {
  }
}

/**
  * @brief  发生内存访问保护异常时停在循环中。
  * @param  None
  * @retval None
  */
void MemManage_Handler(void)
{
  /* Go to infinite loop when Memory Manage exception occurs */
  /* 内存保护异常后停止执行主循环，可检查触发异常的访问地址。 */
  while (1)
  {
  }
}

/**
  * @brief  发生总线访问错误时停在循环中。
  * @param  None
  * @retval None
  */
void BusFault_Handler(void)
{
  /* Go to infinite loop when Bus Fault exception occurs */
  /* 总线访问异常后在此等待调试，检查外设或存储器访问是否有效。 */
  while (1)
  {
  }
}

/**
  * @brief  发生非法指令等使用错误时停在循环中。
  * @param  None
  * @retval None
  */
void UsageFault_Handler(void)
{
  /* Go to infinite loop when Usage Fault exception occurs */
  /* 指令使用异常后停在此处，可查看出错指令和处理器状态。 */
  while (1)
  {
  }
}

/**
  * @brief  处理系统服务调用，当前预留。
  * @param  None
  * @retval None
  */
void SVC_Handler(void)
{
  /* 当前程序没有通过 */
}

/**
  * @brief  处理调试监视器异常，当前预留。
  * @param  None
  * @retval None
  */
void DebugMon_Handler(void)
{
  /* 当前没有使用调试监视器处理调试事件，保留空入口。 */
}

/**
  * @brief  处理挂起的系统服务请求，当前预留。
  * @param  None
  * @retval None
  */
void PendSV_Handler(void)
{
  /* 当前主循环直接调度各模块，无需在 */
}

/**
  * @brief  处理系统滴答中断，当前预留。
  * @param  None
  * @retval None
  */
void SysTick_Handler(void)
{
  /* 延时函数轮询 */
}

/******************************************************************************/
/*                 STM32F10x Peripherals Interrupt Handlers                   */
/*  Add here the Interrupt Handler for the used peripheral(s) (PPP), for the  */
/*  available peripheral interrupt handler's name please refer to the startup */
/*  file (startup_stm32f10x_xx.s).                                            */
/******************************************************************************/

/**
  * @brief  This function handles PPP interrupt request.
  * @param  None
  * @retval None
  */
/*void PPP_IRQHandler(void)
{
}*/

/**
  * @}
  */ 


/******************* (C) COPYRIGHT 2011 STMicroelectronics *****END OF FILE****/
