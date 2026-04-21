// MSP := MCU support package. defines initialization (and de-init) functions
// to configure peripherals and their associated hardware pins used in the main
// app. usually configured via cubeMX.

/**
 ******************************************************************************
 * @file         stm32f3xx_hal_msp.c
 * @brief        This file provides code for the MSP Initialization
 *               and de-Initialization codes.
 ******************************************************************************
 * @attention
 *
 * Copyright (c) 2026 STMicroelectronics.
 * All rights reserved.
 *
 * This software is licensed under terms that can be found in the LICENSE file
 * in the root directory of this software component.
 * If no LICENSE file comes with this software, it is provided AS-IS.
 *
 ******************************************************************************
 */

#include "stm32f303x8.h"
#include "stm32f3xx_hal.h"
// #include "stm32f3xx_hal_cortex.h"

/**
 * Initializes the Global MSP. called from HAL_Init()
 */
void
HAL_MspInit(void)
{
    __HAL_RCC_SYSCFG_CLK_ENABLE();
    __HAL_RCC_PWR_CLK_ENABLE();

    // TODO: my guess is that maybe this is causing some interrupt-related
    // issues. idk why tho...
#if 0
    // NEW: below lines are new from the book
    //
    // here, we set the priority of the SysTick_Handler() isr to be the highest
    // available priority (lower number is higher priority)
    HAL_NVIC_SetPriorityGrouping(NVIC_PRIORITYGROUP_0);

    /* System interrupt init*/
    HAL_NVIC_SetPriority(SysTick_IRQn, 0, 0);
#endif
}
