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
  *
  * 自动量程:
  *   微调按键的总行程往往只有几十 us,若按 1000~2000us 全行程映射,亮度
  *   几乎不变。这里用 5 点中值滤波后的脉宽持续记录 CH1 实际走过的最小/
  *   最大脉宽,把整段实际行程拉伸到 0~100% 亮度。
  *   为防止上电毛刺污染量程:前 30 帧不学习,且只学习 900~2100us 内的值。
  ******************************************************************************
  */
#include "rc.h"
#include "tim.h"

#define RC_FILTER_LEN          5U
#define RC_LEARN_DELAY_FRAMES  30U
#define RC_LEARN_MIN_US        900U
#define RC_LEARN_MAX_US        2100U

typedef struct
{
  volatile uint16_t pulse_us;   /* 最近一帧原始脉宽 */
  volatile uint16_t period_us;  /* PWM 周期 */
  volatile uint8_t  valid;      /* 1: 有效 */
  volatile uint32_t last_tick;  /* 最近一次有效帧的 HAL tick */
  volatile uint32_t frames;     /* 累计有效帧数 */
} rc_state_t;

static volatile rc_state_t s_rc;

/* 5 点中值滤波环形缓冲 */
static volatile uint16_t s_buf[RC_FILTER_LEN];
static volatile uint8_t  s_buf_head;
static volatile uint8_t  s_buf_count;
static volatile uint16_t s_pulse_med;

/* 自动量程:CH1 实际走过的最小/最大脉宽 */
static volatile uint16_t s_pulse_min = 0xFFFFU;
static volatile uint16_t s_pulse_max = 0U;

void RC_Init(void)
{
  s_rc.pulse_us  = 0U;
  s_rc.period_us = 0U;
  s_rc.valid     = 0U;
  s_rc.last_tick = 0U;
  s_rc.frames    = 0U;

  s_buf_head = 0U;
  s_buf_count = 0U;
  s_pulse_med = 0U;
  s_pulse_min = 0xFFFFU;
  s_pulse_max = 0U;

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
  if (s_rc.valid == 0U)
  {
    return;
  }

  if ((HAL_GetTick() - s_rc.last_tick) > RC_TIMEOUT_MS)
  {
    s_rc.valid = 0U;
    s_rc.pulse_us = 0U;
    s_buf_count = 0U;
    s_buf_head = 0U;
    s_pulse_med = 0U;
    return;
  }

  if (s_buf_count >= 3U)
  {
    uint16_t tmp[RC_FILTER_LEN];
    uint8_t n = (s_buf_count > RC_FILTER_LEN) ? (uint8_t)RC_FILTER_LEN : s_buf_count;
    uint8_t i, j;

    for (i = 0U; i < n; i++)
    {
      tmp[i] = s_buf[i];
    }
    /* 插入排序 */
    for (i = 1U; i < n; i++)
    {
      uint16_t key = tmp[i];
      j = i;
      while ((j > 0U) && (tmp[j - 1U] > key))
      {
        tmp[j] = tmp[j - 1U];
        j--;
      }
      tmp[j] = key;
    }
    s_pulse_med = tmp[n / 2U];

    /* 前 30 帧用于稳定,不上量程;只接受合理范围内的脉宽,过滤上电毛刺 */
    if ((s_rc.frames > RC_LEARN_DELAY_FRAMES) &&
        (s_pulse_med >= RC_LEARN_MIN_US) &&
        (s_pulse_med <= RC_LEARN_MAX_US))
    {
      if (s_pulse_med < s_pulse_min)
      {
        s_pulse_min = s_pulse_med;
      }
      if (s_pulse_med > s_pulse_max)
      {
        s_pulse_max = s_pulse_med;
      }
    }
  }
}

uint16_t RC_GetPulseUs(void)
{
  if (s_pulse_med != 0U)
  {
    return s_pulse_med;
  }
  return s_rc.pulse_us;
}

uint16_t RC_GetRawPulseUs(void)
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
  return (int16_t)RC_GetPulseUs() - (int16_t)RC_PULSE_CENTER_US;
}

uint8_t RC_IsValid(void)
{
  return s_rc.valid;
}

uint16_t RC_GetMinPulseUs(void)
{
  return (s_pulse_min == 0xFFFFU) ? 0U : s_pulse_min;
}

uint16_t RC_GetMaxPulseUs(void)
{
  return s_pulse_max;
}

uint8_t RC_IsCalibrated(void)
{
  if (s_pulse_min == 0xFFFFU)
  {
    return 0U;
  }
  return ((uint16_t)(s_pulse_max - s_pulse_min) >= RC_CAL_MIN_SPAN_US) ? 1U : 0U;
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

      /* 写入 5 点中值滤波缓冲 */
      s_buf[s_buf_head] = s_rc.pulse_us;
      s_buf_head++;
      if (s_buf_head >= RC_FILTER_LEN)
      {
        s_buf_head = 0U;
      }
      if (s_buf_count < RC_FILTER_LEN)
      {
        s_buf_count++;
      }
    }
  }
}
