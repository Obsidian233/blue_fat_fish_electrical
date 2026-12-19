/**
  ******************************************************************************
  * @file    motor_output.c
  * @brief   BTS7960 电机输出实现(TIM3 四路 PWM)
  ******************************************************************************
  */
#include "motor_output.h"
#include "tim.h"

static void motor_set_side(motor_side_t side, int16_t duty)
{
  uint32_t ch_rpwm;
  uint32_t ch_lpwm;

  if (side == MOTOR_SIDE_LEFT)
  {
    ch_rpwm = TIM_CHANNEL_1;
    ch_lpwm = TIM_CHANNEL_2;
  }
  else
  {
    ch_rpwm = TIM_CHANNEL_3;
    ch_lpwm = TIM_CHANNEL_4;
  }

  /* 先两路都关, 再打开目标方向, 避免换向瞬间两路同时为高 */
  __HAL_TIM_SET_COMPARE(&htim3, ch_rpwm, 0U);
  __HAL_TIM_SET_COMPARE(&htim3, ch_lpwm, 0U);

  if (duty > 0)
  {
    __HAL_TIM_SET_COMPARE(&htim3, ch_rpwm, (uint32_t)duty);
  }
  else if (duty < 0)
  {
    __HAL_TIM_SET_COMPARE(&htim3, ch_lpwm, (uint32_t)(-duty));
  }
}

void MotorOut_Init(void)
{
  MotorOut_StopAll();

  if (HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_2) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_3) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_4) != HAL_OK)
  {
    Error_Handler();
  }
}

void MotorOut_SetDuty(motor_side_t side, int16_t duty)
{
  if (side >= MOTOR_SIDE_COUNT)
  {
    return;
  }
  if (duty > MOTOR_PWM_MAX)
  {
    duty = MOTOR_PWM_MAX;
  }
  if (duty < -MOTOR_PWM_MAX)
  {
    duty = -MOTOR_PWM_MAX;
  }
  motor_set_side(side, duty);
}

void MotorOut_StopAll(void)
{
  __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, 0U);
  __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_2, 0U);
  __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_3, 0U);
  __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_4, 0U);
}
