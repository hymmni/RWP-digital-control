#ifndef __BOARD_H
#define __BOARD_H

#ifdef __cplusplus
extern "C"
{
#endif

#include "main.h"
#include "stm32c5xx_hal_gpio.h"

#ifndef KEY_Pin
#define KEY_Pin HAL_GPIO_PIN_0
#endif
#ifndef KEY_GPIO_Port
#define KEY_GPIO_Port HAL_GPIOA
#endif
#ifndef LED_Pin
#define LED_Pin HAL_GPIO_PIN_2
#endif
#ifndef LED_GPIO_Port
#define LED_GPIO_Port HAL_GPIOE
#endif

    void board_button_init(void);
    uint8_t board_button_getstate(void);
    uint8_t board_boot0_getstate(void);
    void board_led_init(void);
    void board_led_toggle(void);
    void board_led_set(uint8_t set);

#ifdef __cplusplus
}
#endif

#endif
