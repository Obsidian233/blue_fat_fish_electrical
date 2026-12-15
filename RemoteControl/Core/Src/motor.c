/**
  ******************************************************************************
  * @file    motor.c
  * @brief   单电机闭环控制(BTS7960 + JGB37-520 编码器电机)
  *
  * 方向:
  *   target > 0:RPWM = PWM,LPWM = 0(正转)
  *   target < 0:RPWM = 0,LPWM = PWM(反转)
  *   target = 0:两路都 0(停止)
  ******************************************************************************
  */
#include "motor.h"
#include "tim.h"
#include "rc.h"

static TIM_HandleTypeDef s_htim4;
static int16_t  s_target = 0;
static int16_t  s_speed = 0;
static int32_t  s_integral = 0;
static int32_t  s_position = 0;
static uint16_t s_last_cnt = 0;
static uint32_t s_last_tick = 0;

/* TIM4 编码器模式初始化(PB6/PB7,TIM4_CH1/CH2) */
static void Motor_EncoderInit(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  TIM_Encoder_InitTypeDef sConfig = {0};

  __HAL_RCC_GPIOB_CLK_ENABLE();
  GPIO_InitStruct.Pin = GPIO_PIN_6 | GPIO_PIN_7;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  __HAL_RCC_TIM4_CLK_ENABLE();
  s_htim4.Instance = TIM4;
  s_htim4.Init.Prescaler = 0;
  s_htim4.Init.CounterMode = TIM_COUNTERMODE_UP;
  s_htim4.Init.Period = 65535;
  s_htim4.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  s_htim4.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;

  sConfig.EncoderMode = TIM_ENCODERMODE_TI12;
  sConfig.IC1Polarity = TIM_INPUTCHANNELPOLARITY_RISING;
  sConfig.IC1Selection = TIM_ICSELECTION_DIRECTTI;
  sConfig.IC1Prescaler = TIM_ICPSC_DIV1;
  sConfig.IC1Filter = 0;
  sConfig.IC2Polarity = TIM_INPUTCHANNELPOLARITY_RISING;
  sConfig.IC2Selection = TIM_ICSELECTION_DIRECTTI;
  sConfig.IC2Prescaler = TIM_ICPSC_DIV1;
  sConfig.IC2Filter = 0;

  if (HAL_TIM_Encoder_Init(&s_htim4, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_Encoder_Start(&s_htim4, TIM_CHANNEL_ALL) != HAL_OK)
  {
    Error_Handler();
  }
  TIM4->CNT = 0;
  s_last_cnt = (uint16_t)TIM4->CNT;
  s_position = 0;
}

/* 设置带符号的 PWM 输出:-999~+999 */
static void Motor_SetDuty(int16_t duty)
{
  if (duty > MOTOR_PWM_MAX)
  {
    duty = MOTOR_PWM_MAX;
  }
  if (duty < -MOTOR_PWM_MAX)
  {
    duty = -MOTOR_PWM_MAX;
  }

  /* 先两路都关,再打开目标方向,避免换向瞬间两路同时为高 */
  __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, 0U);
  __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_2, 0U);

  if (duty > 0)
  {
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, (uint32_t)duty);
  }
  else if (duty < 0)
  {
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_2, (uint32_t)(-duty));
  }
}

void Motor_Stop(void)
{
  s_target = 0;
  s_integral = 0;
  Motor_SetDuty(0);
}

/* 遥控脉宽 -> 带符号目标速度:1000us=-MAX,1500us=0,2000us=+MAX */
static int16_t Motor_RcToTarget(uint16_t pulse)
{
  int32_t max = MOTOR_TARGET_MAX_COUNTS;

  if (pulse <= RC_PULSE_MIN_US)
  {
    return (int16_t)(-max);
  }
  if (pulse >= RC_PULSE_MAX_US)
  {
    return (int16_t)max;
  }
  if (pulse >= RC_PULSE_CENTER_US)
  {
    return (int16_t)(((int32_t)(pulse - RC_PULSE_CENTER_US) * max) /
                     (RC_PULSE_MAX_US - RC_PULSE_CENTER_US));
  }
  return (int16_t)(-(((int32_t)(RC_PULSE_CENTER_US - pulse) * max) /
                     (RC_PULSE_CENTER_US - RC_PULSE_MIN_US)));
}

void Motor_Init(void)
{
  s_target = 0;
  s_speed = 0;
  s_integral = 0;
  s_position = 0;

  /* 先保证两路 PWM 为 0,再启动输出 */
  __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, 0U);
  __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_2, 0U);
  if (HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_2) != HAL_OK)
  {
    Error_Handler();
  }

  Motor_EncoderInit();
  s_last_tick = HAL_GetTick();
}

void Motor_Update(void)
{
  uint32_t now = HAL_GetTick();
  uint16_t cnt;
  int16_t delta;
  int32_t error;
  int32_t out;

  if ((now - s_last_tick) < MOTOR_CTRL_PERIOD_MS)
  {
    return;
  }
  s_last_tick += MOTOR_CTRL_PERIOD_MS;
  if ((now - s_last_tick) > 50U)
  {
    s_last_tick = now;   /* 防止长时间阻塞后连续积分 */
  }

  /* 每 10ms 读取 TIM4 计数增量:带符号,正/反转由 AB 相位决定 */
  cnt = (uint16_t)TIM4->CNT;
  delta = (int16_t)(cnt - s_last_cnt);
  s_last_cnt = cnt;
  s_speed = (int16_t)(delta * MOTOR_ENCODER_SIGN);
  s_position += s_speed;

  /* 遥控失效:立即停止 */
  if (RC_IsValid() == 0U)
  {
    Motor_Stop();
    return;
  }

  s_target = Motor_RcToTarget(RC_GetPulseUs());

  error = (int32_t)s_target - (int32_t)s_speed;
  s_integral += error;
  if (s_integral > MOTOR_INTEGRAL_LIMIT)
  {
    s_integral = MOTOR_INTEGRAL_LIMIT;
  }
  if (s_integral < -MOTOR_INTEGRAL_LIMIT)
  {
    s_integral = -MOTOR_INTEGRAL_LIMIT;
  }

  out = (int32_t)MOTOR_KP * error + (int32_t)MOTOR_KI * s_integral / MOTOR_INTEGRAL_DIV;

  /* 输出限幅 + 简单抗积分饱和 */
  if (out > MOTOR_PWM_MAX)
  {
    out = MOTOR_PWM_MAX;
    if (error > 0)
    {
      s_integral -= error;
    }
  }
  else if (out < -MOTOR_PWM_MAX)
  {
    out = -MOTOR_PWM_MAX;
    if (error < 0)
    {
      s_integral += -error;
    }
  }

  Motor_SetDuty((int16_t)out);
}

int16_t Motor_GetTarget(void)
{
  return s_target;
}

int16_t Motor_GetSpeed(void)
{
  return s_speed;
}

int32_t Motor_GetPosition(void)
{
  return s_position;
}
