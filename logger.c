#include "logger.h"
#include <stdio.h>

#define PERIOD_SECONDS 5U
#define RECORDS 4U

typedef struct {
    uint32_t number;
    uint32_t voltage;
    int32_t temperature;
} Record;

static ADC_HandleTypeDef *adc1;
static RTC_HandleTypeDef *rtc1;
static UART_HandleTypeDef *uart2;
static void (*restore_clock)(void);
static volatile uint32_t wakeups;
static Record log_data[RECORDS];
static uint8_t count;

static int adc_read(uint32_t channel, uint32_t *value)
{
    ADC_ChannelConfTypeDef cfg = {0};
    cfg.Channel = channel;
    cfg.Rank = ADC_REGULAR_RANK_1;
    cfg.SamplingTime = ADC_SAMPLETIME_640CYCLES_5;
    cfg.SingleDiff = ADC_SINGLE_ENDED;
    cfg.OffsetNumber = ADC_OFFSET_NONE;

    if (HAL_ADC_ConfigChannel(adc1, &cfg) != HAL_OK)
        return 0;

    if (HAL_ADC_Start(adc1) != HAL_OK)
        return 0;

    int ok = HAL_ADC_PollForConversion(adc1, 10) == HAL_OK;
    if (ok) *value = HAL_ADC_GetValue(adc1);
    HAL_ADC_Stop(adc1);
    return ok;
}

HAL_StatusTypeDef logger_init(ADC_HandleTypeDef *adc, RTC_HandleTypeDef *rtc, UART_HandleTypeDef *uart, void (*clock_config)(void))
{
    adc1 = adc;
    rtc1 = rtc;
    uart2 = uart;
    restore_clock = clock_config;
    wakeups = 0;
    count = 0;

    if (HAL_ADCEx_Calibration_Start(adc1, ADC_SINGLE_ENDED) != HAL_OK)
        return HAL_ERROR;

    if (HAL_RTCEx_DeactivateWakeUpTimer(rtc1) != HAL_OK)
        return HAL_ERROR;

    return HAL_RTCEx_SetWakeUpTimer_IT(rtc1, PERIOD_SECONDS - 1, RTC_WAKEUPCLOCK_CK_SPRE_16BITS);
}

void HAL_RTCEx_WakeUpTimerEventCallback(RTC_HandleTypeDef *rtc)
{
    if (rtc == rtc1) wakeups++;
}

static void wait_for_rtc(uint32_t previous)
{
    while (wakeups == previous) {
        HAL_SuspendTick();
        __disable_irq();

        if (wakeups == previous)
            HAL_PWREx_EnterSTOP2Mode(PWR_STOPENTRY_WFI);

        __enable_irq();
        HAL_ResumeTick();
        restore_clock();
    }
}

static void print_log(void)
{
    char line[70];

    for (uint8_t i = 0; i < count; i++) {
        int n = snprintf(line, sizeof(line), "%lu,%lu,%ld\r\n",
                         (unsigned long)log_data[i].number,
                         (unsigned long)log_data[i].voltage,
                         (long)log_data[i].temperature);
        if (n > 0 && n < (int)sizeof(line))
            HAL_UART_Transmit(uart2, (uint8_t *)line, (uint16_t)n, 100);
    }

    count = 0;
}

void logger_step(void)
{
    uint32_t previous = wakeups;
    uint32_t vref, temp;

    wait_for_rtc(previous);

    if (adc_read(ADC_CHANNEL_VREFINT, &vref) &&
        adc_read(ADC_CHANNEL_TEMPSENSOR, &temp) && vref != 0) {

        uint32_t voltage = __HAL_ADC_CALC_VREFANALOG_VOLTAGE(vref, ADC_RESOLUTION_12B);
        int32_t temperature = __HAL_ADC_CALC_TEMPERATURE(voltage, temp, ADC_RESOLUTION_12B);

        log_data[count].number = wakeups;
        log_data[count].voltage = voltage;
        log_data[count].temperature = temperature;
        count++;
    }

    if (count == RECORDS)
        print_log();
}
