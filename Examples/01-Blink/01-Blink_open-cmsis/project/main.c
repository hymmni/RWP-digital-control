/**
  ******************************************************************************
  * file           : main.c
  * brief          : Main program body
  *                  Calls target system initialization then loop in main.
  ******************************************************************************
  *
  * Copyright (c) 2025 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "board.h"
/* Private typedef -----------------------------------------------------------*/
/* Private define ------------------------------------------------------------*/
/* Private macro -------------------------------------------------------------*/
/* Private variables ---------------------------------------------------------*/
/* Private functions prototype -----------------------------------------------*/

/**
  * brief:  The application entry point.
  * retval: none but we specify int to comply with C99 standard
  */
int main(void)
{
  /** System Init: this code placed in targets folder initializes your system.
    * It calls the initialization (and sets the initial configuration) of the peripherals.
    * You can use STM32CubeMX to generate and call this code or not in this project.
    * It also contains the HAL initialization and the initial clock configuration.
    */
  if (mx_system_init() != SYSTEM_OK)
  {
    return (-1);
  }
  else
  {
    /*
      * You can start your application code here
      */
    HAL_Delay(500);

    board_button_init();
    board_led_init();

    // enable BootSelection to boot0 PIN
    if(HAL_FLASH_ITF_OB_GetBootSelection(HAL_FLASH) != HAL_FLASH_ITF_OB_BOOT_PIN)
    {
      if (HAL_FLASH_ITF_Unlock(HAL_FLASH) != HAL_OK)
      {
        goto _app_init_exit;
      }

      /**
        * Unlock the Option Bytes (OB) control.
        * OB_Unlock is required for option bytes access and forces ITF_Unlock if not already done.
        */
      if (HAL_FLASH_ITF_OB_Unlock(HAL_FLASH) != HAL_OK)
      {
        goto _app_init_exit;
      }

      if (HAL_FLASH_ITF_OB_SetBootSelection(HAL_FLASH, HAL_FLASH_ITF_OB_BOOT_PIN) != HAL_OK)
      {
        goto _app_init_exit;
      }

      if (HAL_FLASH_ITF_OB_Program(HAL_FLASH) != HAL_OK)
      {
        goto _app_init_exit;
      }
    }
  
    uint32_t tick,tick_now;
    tick = HAL_GetTick() + 200;
    tick_now = HAL_GetTick();
    while (1) {
      tick_now = HAL_GetTick();
      if(board_button_getstate() || board_boot0_getstate())
      {
        if(tick_now >= tick)
        {
          tick = tick_now + 100;
          board_led_toggle();
        }
      }
      else
      {
        if(tick_now >= tick)
        {
          tick = tick_now + 500;
          board_led_toggle();
        }
      }
    }

    _app_init_exit:
    while (1) {
      board_led_toggle();
      HAL_Delay(30);
    }
  }
} /* end main */

