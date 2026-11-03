/*---------------------------------------
- WeAct Studio Official Link
- taobao: weactstudio.taobao.com
- aliexpress: weactstudio.aliexpress.com
- github: github.com/WeActStudio
- gitee: gitee.com/WeActStudio
- blog: blog.weactstudio.com
---------------------------------------*/

#include "board.h"

void board_button_init(void)
{
  hal_gpio_config_t GPIO_InitStruct = {0};

  /* GPIO Ports Clock Enable */
  HAL_RCC_GPIOA_EnableClock();

  /*Configure GPIO pin : PtPin */
  GPIO_InitStruct.mode = HAL_GPIO_MODE_INPUT;
  GPIO_InitStruct.pull = HAL_GPIO_PULL_UP;
  HAL_GPIO_Init(KEY_GPIO_Port, KEY_Pin, &GPIO_InitStruct);

  // boot0
  HAL_RCC_GPIOH_EnableClock();
  GPIO_InitStruct.mode = HAL_GPIO_MODE_INPUT;
  GPIO_InitStruct.pull = HAL_GPIO_PULL_DOWN;
  HAL_GPIO_Init(HAL_GPIOH, HAL_GPIO_PIN_2, &GPIO_InitStruct);
}

uint8_t board_button_getstate(void)
{
  return HAL_GPIO_ReadPin(KEY_GPIO_Port, KEY_Pin) == HAL_GPIO_PIN_SET ? 0 : 1;
}

uint8_t board_boot0_getstate(void)
{
  return HAL_GPIO_ReadPin(HAL_GPIOH, HAL_GPIO_PIN_2) == HAL_GPIO_PIN_RESET ? 0 : 1;
}

void board_led_init(void)
{
  hal_gpio_config_t GPIO_InitStruct = {0};

  /* GPIO Ports Clock Enable */
  HAL_RCC_GPIOE_EnableClock();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(LED_GPIO_Port, LED_Pin, HAL_GPIO_PIN_SET);

  /*Configure GPIO pin : PtPin */
  GPIO_InitStruct.mode = HAL_GPIO_MODE_OUTPUT;
  GPIO_InitStruct.output_type = HAL_GPIO_OUTPUT_OPENDRAIN;
  GPIO_InitStruct.pull = HAL_GPIO_PULL_NO;
  GPIO_InitStruct.speed = HAL_GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(LED_GPIO_Port, LED_Pin, &GPIO_InitStruct);
}

void board_led_toggle(void)
{
  HAL_GPIO_TogglePin(LED_GPIO_Port, LED_Pin);
}

void board_led_set(uint8_t set)
{
  if (set)
    HAL_GPIO_WritePin(LED_GPIO_Port, LED_Pin, HAL_GPIO_PIN_RESET);
  else
    HAL_GPIO_WritePin(LED_GPIO_Port, LED_Pin, HAL_GPIO_PIN_SET);
}
