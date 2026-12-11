#ifndef LOGGER_H
#define LOGGER_H

#include "stm32l4xx_hal.h"

HAL_StatusTypeDef logger_init(ADC_HandleTypeDef *adc, RTC_HandleTypeDef *rtc, UART_HandleTypeDef *uart, void (*clock_config)(void));
void logger_step(void);

#endif
