/**
  ******************************************************************************
  * @file    encoder.c
  * @brief   左侧 TIM4 / 右侧 TIM1 编码器读取
  ******************************************************************************
  */
#include "encoder.h"
#include "tim.h"

typedef struct
{
  uint16_t last_cnt;
  int16_t  delta;
  int16_t  speed;
  int32_t  position;
} encoder_state_t;

uint32_t c;

static encoder_state_t s_enc[MOTOR_SIDE_COUNT];

static void encoder_clear(void)
{
  uint8_t i;

  TIM4->CNT = 0U;
  TIM1->CNT = 0U;

  for (i = 0U; i < (uint8_t)MOTOR_SIDE_COUNT; i++)
  {
    s_enc[i].last_cnt = 0U;
    s_enc[i].delta = 0;
    s_enc[i].speed = 0;
    s_enc[i].position = 0;
  }
}

void Encoder_Init(void)
{
  if (HAL_TIM_Encoder_Start(&htim4, TIM_CHANNEL_ALL) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_Encoder_Start(&htim1, TIM_CHANNEL_ALL) != HAL_OK)
  {
    Error_Handler();
  }

  /* 强制编码器输入为内部上拉,避免开漏输出被下拉 */
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8 | GPIO_PIN_9, GPIO_PIN_SET);
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_6 | GPIO_PIN_7, GPIO_PIN_SET);

  encoder_clear();
}

void Encoder_Update(void)
{
  uint16_t cnt_left = (uint16_t)__HAL_TIM_GET_COUNTER(&htim4);

  c = (uint32_t)__HAL_TIM_GET_COUNTER(&htim1);

  uint16_t cnt_right = (uint16_t)__HAL_TIM_GET_COUNTER(&htim1);
  int16_t d_left = (int16_t)(cnt_left - s_enc[MOTOR_SIDE_LEFT].last_cnt);
  int16_t d_right = (int16_t)(cnt_right - s_enc[MOTOR_SIDE_RIGHT].last_cnt);

  s_enc[MOTOR_SIDE_LEFT].last_cnt = cnt_left;
  s_enc[MOTOR_SIDE_LEFT].delta = d_left;
  s_enc[MOTOR_SIDE_LEFT].speed = (int16_t)(d_left * ENCODER_SIGN_LEFT);
  s_enc[MOTOR_SIDE_LEFT].position += s_enc[MOTOR_SIDE_LEFT].speed;

  s_enc[MOTOR_SIDE_RIGHT].last_cnt = cnt_right;
  s_enc[MOTOR_SIDE_RIGHT].delta = d_right;
  s_enc[MOTOR_SIDE_RIGHT].speed = (int16_t)(d_right * ENCODER_SIGN_RIGHT);
  s_enc[MOTOR_SIDE_RIGHT].position += s_enc[MOTOR_SIDE_RIGHT].speed;
}

int16_t Encoder_GetDelta(motor_side_t side)
{
  if (side >= MOTOR_SIDE_COUNT)
  {
    return 0;
  }
  return s_enc[side].delta;
}

int16_t Encoder_GetSpeed(motor_side_t side)
{
  if (side >= MOTOR_SIDE_COUNT)
  {
    return 0;
  }
  return s_enc[side].speed;
}

int32_t Encoder_GetPosition(motor_side_t side)
{
  if (side >= MOTOR_SIDE_COUNT)
  {
    return 0;
  }
  return s_enc[side].position;
}

void Encoder_Reset(void)
{
  encoder_clear();
}
