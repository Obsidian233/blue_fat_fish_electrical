/**
  ******************************************************************************
  * @file    led.c
  * @brief   LED PWM 调光实现(TIM3_CH1 / PA6,1kHz)
  ******************************************************************************
  */
#include "led.h"
#include "tim.h"

void LED_Init(void)
{
  __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, 0U);
  if (HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
}

void LED_SetBrightness(uint16_t brightness)
{
  if (brightness > LED_BRIGHTNESS_MAX)
  {
    brightness = LED_BRIGHTNESS_MAX;
  }
  /* PWM 模式 1:CCR > ARR 时输出恒高,所以 1000 就是 100% 占空比 */
  __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, brightness);
}
