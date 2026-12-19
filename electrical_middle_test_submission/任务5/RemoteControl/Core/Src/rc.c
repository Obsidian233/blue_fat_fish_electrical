/**
  ******************************************************************************
  * @file    rc.c
  * @brief   HOTRC DS600 / F-06A 两路 PWM 输入解码(TIM2 CH1/CH2)
  *
  * 原理:
  *   TIM2 计数时钟 1MHz(1 tick = 1us), 两路输入捕获都配置为直连。
  *   中断里通过切换捕获极性来测高电平:
  *     上升沿: 记录时间戳, 切到下降沿
  *     下降沿: 计算脉宽 = 当前计数 - 上升沿计数, 再切回上升沿
  ******************************************************************************
  */
#include "rc.h"
#include "tim.h"

typedef struct
{
  volatile uint16_t pulse_us;     /* 高电平脉宽 */
  volatile uint16_t period_us;    /* PWM 周期 */
  volatile uint16_t rise_us;      /* 本次上升沿时间 */
  volatile uint16_t last_rise_us; /* 上一次上升沿时间 */
  volatile uint8_t  have_last_rise;
  volatile uint8_t  edge_rising;  /* 1: 等下升沿(实际等上升沿), 0: 等下下降沿 */
  volatile uint8_t  valid;
  volatile uint32_t last_tick;
  volatile uint32_t frames;
} rc_channel_t;

static volatile rc_channel_t s_rc[RC_CHANNEL_COUNT];

static void rc_reset_channel(uint8_t ch)
{
  s_rc[ch].pulse_us = 0U;
  s_rc[ch].period_us = 0U;
  s_rc[ch].rise_us = 0U;
  s_rc[ch].last_rise_us = 0U;
  s_rc[ch].have_last_rise = 0U;
  s_rc[ch].edge_rising = 1U;
  s_rc[ch].valid = 0U;
  s_rc[ch].last_tick = 0U;
  s_rc[ch].frames = 0U;
}

void RC_Init(void)
{
  uint8_t ch;

  for (ch = 0U; ch < RC_CHANNEL_COUNT; ch++)
  {
    rc_reset_channel(ch);
  }

  /* 两路都从上升沿开始 */
  __HAL_TIM_SET_CAPTUREPOLARITY(&htim2, TIM_CHANNEL_1, TIM_INPUTCHANNELPOLARITY_RISING);
  __HAL_TIM_SET_CAPTUREPOLARITY(&htim2, TIM_CHANNEL_2, TIM_INPUTCHANNELPOLARITY_RISING);

  if (HAL_TIM_IC_Start_IT(&htim2, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_IC_Start_IT(&htim2, TIM_CHANNEL_2) != HAL_OK)
  {
    Error_Handler();
  }
}

void RC_Update(void)
{
  uint8_t ch;
  uint32_t now = HAL_GetTick();

  for (ch = 0U; ch < RC_CHANNEL_COUNT; ch++)
  {
    if ((s_rc[ch].valid != 0U) && ((now - s_rc[ch].last_tick) > RC_TIMEOUT_MS))
    {
      s_rc[ch].valid = 0U;
      s_rc[ch].pulse_us = 0U;
      s_rc[ch].period_us = 0U;
      s_rc[ch].edge_rising = 1U;
      s_rc[ch].have_last_rise = 0U;
      if (ch == 0U)
      {
        __HAL_TIM_SET_CAPTUREPOLARITY(&htim2, TIM_CHANNEL_1, TIM_INPUTCHANNELPOLARITY_RISING);
      }
      else
      {
        __HAL_TIM_SET_CAPTUREPOLARITY(&htim2, TIM_CHANNEL_2, TIM_INPUTCHANNELPOLARITY_RISING);
      }
    }
  }
}

uint16_t RC_GetPulseUs(uint8_t ch)
{
  if (ch >= RC_CHANNEL_COUNT)
  {
    return 0U;
  }
  return (s_rc[ch].valid != 0U) ? s_rc[ch].pulse_us : 0U;
}

uint16_t RC_GetPeriodUs(uint8_t ch)
{
  if (ch >= RC_CHANNEL_COUNT)
  {
    return 0U;
  }
  return s_rc[ch].period_us;
}

int16_t RC_GetValue(uint8_t ch)
{
  int32_t delta;

  if ((ch >= RC_CHANNEL_COUNT) || (s_rc[ch].valid == 0U))
  {
    return 0;
  }

  delta = (int32_t)s_rc[ch].pulse_us - (int32_t)RC_PULSE_CENTER_US;
  if ((delta > -(int32_t)RC_DEADZONE_US) && (delta < (int32_t)RC_DEADZONE_US))
  {
    return 0;
  }
  if (delta > 0)
  {
    if (delta > (int32_t)(RC_PULSE_MAX_US - RC_PULSE_CENTER_US))
    {
      delta = (int32_t)(RC_PULSE_MAX_US - RC_PULSE_CENTER_US);
    }
    return (int16_t)(delta * 1000 / (int32_t)(RC_PULSE_MAX_US - RC_PULSE_CENTER_US));
  }
  else
  {
    if (delta < -(int32_t)(RC_PULSE_CENTER_US - RC_PULSE_MIN_US))
    {
      delta = -(int32_t)(RC_PULSE_CENTER_US - RC_PULSE_MIN_US);
    }
    return (int16_t)(delta * 1000 / (int32_t)(RC_PULSE_CENTER_US - RC_PULSE_MIN_US));
  }
}

uint8_t RC_IsValid(uint8_t ch)
{
  if (ch >= RC_CHANNEL_COUNT)
  {
    return 0U;
  }
  return s_rc[ch].valid;
}

uint32_t RC_GetFrameCount(uint8_t ch)
{
  if (ch >= RC_CHANNEL_COUNT)
  {
    return 0U;
  }
  return s_rc[ch].frames;
}

void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim)
{
  uint8_t ch;
  uint32_t tim_ch;

  if (htim->Instance != TIM2)
  {
    return;
  }

  if (htim->Channel == HAL_TIM_ACTIVE_CHANNEL_1)
  {
    ch = 0U;
    tim_ch = TIM_CHANNEL_1;
  }
  else if (htim->Channel == HAL_TIM_ACTIVE_CHANNEL_2)
  {
    ch = 1U;
    tim_ch = TIM_CHANNEL_2;
  }
  else
  {
    return;
  }

  if (s_rc[ch].edge_rising != 0U)
  {
    uint16_t cap = (uint16_t)HAL_TIM_ReadCapturedValue(htim, tim_ch);

    if (s_rc[ch].have_last_rise != 0U)
    {
      uint16_t period = (uint16_t)(cap - s_rc[ch].last_rise_us);
      if ((period >= 1000U) && (period <= 30000U))
      {
        s_rc[ch].period_us = period;
      }
    }
    s_rc[ch].rise_us = cap;
    s_rc[ch].last_rise_us = cap;
    s_rc[ch].have_last_rise = 1U;
    s_rc[ch].edge_rising = 0U;
    __HAL_TIM_SET_CAPTUREPOLARITY(htim, tim_ch, TIM_INPUTCHANNELPOLARITY_FALLING);
  }
  else
  {
    uint16_t cap = (uint16_t)HAL_TIM_ReadCapturedValue(htim, tim_ch);
    uint16_t pulse = (uint16_t)(cap - s_rc[ch].rise_us);
    uint16_t period = s_rc[ch].period_us;

    if ((pulse >= 500U) && (pulse <= 2500U) &&
        ((period == 0U) || (pulse < period)))
    {
      s_rc[ch].pulse_us = pulse;
      s_rc[ch].valid = 1U;
      s_rc[ch].last_tick = HAL_GetTick();
      s_rc[ch].frames++;
    }
    s_rc[ch].edge_rising = 1U;
    __HAL_TIM_SET_CAPTUREPOLARITY(htim, tim_ch, TIM_INPUTCHANNELPOLARITY_RISING);
  }
}
