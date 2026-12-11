# STM32 RTC Low-Power Logger

NUCLEO-L432KC | STM32 HAL | RTC, STOP2, ADC1 and USART2

The MCU sleeps in STOP2 and wakes using the RTC wake-up interrupt approximately
every five seconds. On each wake it reads the internal temperature sensor and
VREFINT, calculates VDDA and die temperature using the factory calibration,
and stores a record in RAM. Four records are sent together over UART.

No external sensor or power supply is needed for the first test.

## STM32CubeIDE setup

Create a HAL project for NUCLEO-L432KC.

| Peripheral | Configuration |
|---|---|
| Clock | MSI 4 MHz, no PLL, APB clocks undivided; STOP wake-up clock MSI |
| RTC | LSI as clock source; asynchronous prescaler 127, synchronous 249 |
| RTC wake-up | Internal WakeUp; RTC wake-up interrupt enabled in NVIC |
| ADC1 | 12-bit, software trigger, one conversion, scan/continuous/DMA disabled |
| ADC channels | Enable VREFINT and internal temperature sensor; logger selects rank 1 |
| ADC sampling | 640.5 cycles, synchronous clock /1 |
| USART2 | 115200, 8N1; PA2 TX, PA15 RX (ST-LINK VCP) |

Use LSI to avoid requiring an external crystal. Its nominal 32 kHz gives an
approximate 5-second interval; use LSE if fitted and change the synchronous
prescaler to 255 for accurate seconds. Disable debug in STOP mode when measuring
power. Leave SWD available for initial debugging.

Copy logger.c into Core/Src and logger.h into Core/Inc. Include logger.h in
generated main.c, and after initialization call:

```c
if (logger_init(&hadc1, &hrtc, &huart2, SystemClock_Config) != HAL_OK)
    Error_Handler();
```

In the while loop:

```c
logger_step();
```

CubeMX generates RTC_WKUP_IRQHandler and calls the HAL handler. The firmware
restores the system clock after STOP2. In PuTTY, use 115200 baud and expect a batch
of four CSV records about every 20 seconds:

```text
wake_number,vdda_mV,die_temperature_C
```

The temperature is the MCU die temperature, not calibrated ambient temperature.
A USB-powered board includes ST-LINK and regulator current, so chip-level current
must not be inferred from USB current. The records remain in volatile RAM during
STOP2, not after a reset or power loss.

## Status

Fresh HAL application for the L432KC. CubeIDE integration, on-board testing and
current measurements are pending. No measured battery life or current is claimed.

Idea reference: [MindModules RTC Low-Power Logger](https://github.com/themindmodules/mindmodules-demo-projects/tree/main/06-stm32-rtc-low-power-logger).
Independent implementation; no reference source files redistributed.
