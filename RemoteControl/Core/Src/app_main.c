/**
  ******************************************************************************
  * @file    app_main.c
  * @brief   应用层: 1ms 遥控更新 / 10ms 编码器+底盘控制调度
  ******************************************************************************
  */
#include "app_main.h"
#include "app_config.h"
#include "rc.h"
#include "encoder.h"
#include "motor_output.h"
#include "chassis.h"
#include "main.h"

static uint32_t s_last_1ms;
static uint32_t s_last_10ms;

void App_Init(void)
{
  RC_Init();
  Encoder_Init();
  MotorOut_Init();
  Chassis_Init();

  s_last_1ms = HAL_GetTick();
  s_last_10ms = s_last_1ms;
}

void App_Loop(void)
{
  uint32_t now = HAL_GetTick();

  /* 1ms: 遥控超时/信号更新 */
  if ((now - s_last_1ms) >= 1U)
  {
    s_last_1ms = now;
    RC_Update();
  }

  /* 10ms: 编码器测速 + 左右侧速度闭环 */
  if ((now - s_last_10ms) >= MOTOR_CTRL_PERIOD_MS)
  {
    s_last_10ms = now;
    Encoder_Update();

    if ((RC_IsValid(RC_CH_THROTTLE) != 0U) &&
        (RC_IsValid(RC_CH_STEER) != 0U))
    {
      Chassis_SetCommand(RC_GetValue(RC_CH_THROTTLE),
                         RC_GetValue(RC_CH_STEER));
      Chassis_Update();
    }
    else
    {
      Chassis_Stop();
    }
  }
}
