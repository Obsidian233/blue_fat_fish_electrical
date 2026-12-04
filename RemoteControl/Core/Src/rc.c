/**
  ******************************************************************************
  * @file    rc.c
  * @brief   HOTRC DS600 / F-06A 接收机单通道 PWM 解包
  *
  * 原理:
  *   TIM2 PWM Input 模式。CH1 直接捕获上升沿(并复位计数器),CH2 间接捕获
  *   下降沿。因此在 CH1 中断中:
  *     CCR1 = 本次上升沿到上次上升沿的计数值 = PWM 周期(us)
  *     CCR2 = 高电平持续时间 = 脉宽(us)
  ******************************************************************************
  */
#include "rc.h"
#include "tim.h"

typedef struct
{
  volatile uint16_t pulse_us;   /* 高电平脉宽 */
  volatile uint16_t period_us;  /* PWM 周期 */
  volatile uint8_t  valid;      /* 1: 有效 */
  volatile uint32_t last_tick;  /* 最近一次有效帧的 HAL tick */
  volatile uint32_t frames;     /* 累计有效帧数 */
} rc_state_t;

static volatile rc_state_t s_rc;

void RC_Init(void)
{
  s_rc.pulse_us  = 0U;
  s_rc.period_us = 0U;
  s_rc.valid     = 0U;
  s_rc.last_tick = 0U;
  s_rc.frames    = 0U;

  /* 先开启 CH2 的间接捕获(下降沿),再开启 CH1 捕获中断(上升沿 + 周期) */
  if (HAL_TIM_IC_Start(&htim2, TIM_CHANNEL_2) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_IC_Start_IT(&htim2, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
}

void RC_Update(void)
{
  if ((s_rc.valid != 0U) && ((HAL_GetTick() - s_rc.last_tick) > RC_TIMEOUT_MS))
  {
    s_rc.valid = 0U;
    s_rc.pulse_us = 0U;
  }
}

uint16_t RC_GetPulseUs(void)
{
  return s_rc.pulse_us;
}

uint16_t RC_GetPeriodUs(void)
{
  return s_rc.period_us;
}

int16_t RC_GetOffsetUs(void)
{
  if (s_rc.valid == 0U)
  {
    return 0;
  }
  return (int16_t)s_rc.pulse_us - (int16_t)RC_PULSE_CENTER_US;
}

uint8_t RC_IsValid(void)
{
  return s_rc.valid;
}

uint32_t RC_GetFrameCount(void)
{
  return s_rc.frames;
}

/**
  * @brief  TIM 输入捕获回调(HAL TIM2 中断调用)
  *
  * PWM Input 模式下,一个完整周期会在 CH1(上升沿)产生一次捕获中断,
  * 此时读取 CCR1(周期)与 CCR2(上一周期高电平时间)。
  */
void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim)
{
  if ((htim->Instance == TIM2) && (htim->Channel == HAL_TIM_ACTIVE_CHANNEL_1))
  {
    uint32_t period = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_1);
    uint32_t pulse  = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_2);

    /* 合法性检查:标准舵机信号 1000~2000us,周期 50Hz(20ms)或 330Hz(约 3ms)。
       放宽容差以兼容不同接收机/微调偏移,同时过滤毛刺与错误捕获。 */
    if ((period >= 1000U) && (period <= 30000U) &&
        (pulse >= 500U) && (pulse <= 2500U) &&
        (pulse < period))
    {
      s_rc.period_us = (uint16_t)period;
      s_rc.pulse_us  = (uint16_t)pulse;
      s_rc.valid     = 1U;
      s_rc.last_tick = HAL_GetTick();
      s_rc.frames++;
    }
  }
}
