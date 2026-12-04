/**
  ******************************************************************************
  * @file    led.c
  * @brief   LED PWM 调光实现(TIM3_CH1 / PA6,1kHz)
  ******************************************************************************
  */
#include "led.h"
#include "tim.h"

static uint16_t s_brightness = 0U;

void LED_Init(void)
{
  s_brightness = 0U;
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
  s_brightness = brightness;
  /* PWM 模式 1:CCR > ARR 时输出恒高,因此 1000 即 100% 占空比 */
  __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, brightness);
}

uint16_t LED_GetBrightness(void)
{
  return s_brightness;
}
