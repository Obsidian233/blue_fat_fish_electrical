/**
  ******************************************************************************
  * @file    chassis.c
  * @brief   左右两侧差速控制: 混控 + 左右 PI + 编码器故障保护
  ******************************************************************************
  */
#include "chassis.h"
#include "encoder.h"
#include "pid.h"
#include "motor_output.h"

static PID_t s_pid[MOTOR_SIDE_COUNT];
static int16_t s_target[MOTOR_SIDE_COUNT];
static int16_t s_speed[MOTOR_SIDE_COUNT];
static uint16_t s_fault_ticks[MOTOR_SIDE_COUNT];
static uint8_t s_fault[MOTOR_SIDE_COUNT];

static int16_t s_throttle = 0;
static int16_t s_steer = 0;

static int16_t clamp_1000(int32_t v)
{
  if (v > 1000)
  {
    return 1000;
  }
  if (v < -1000)
  {
    return -1000;
  }
  return (int16_t)v;
}

void Chassis_Init(void)
{
  uint8_t i;

  s_throttle = 0;
  s_steer = 0;
  for (i = 0U; i < (uint8_t)MOTOR_SIDE_COUNT; i++)
  {
    PID_Init(&s_pid[i], CHASSIS_KP, CHASSIS_KI, 0,
             CHASSIS_INTEGRAL_LIMIT, MOTOR_PWM_MAX);
    s_target[i] = 0;
    s_speed[i] = 0;
    s_fault_ticks[i] = 0U;
    s_fault[i] = 0U;
  }
}

void Chassis_SetCommand(int16_t throttle, int16_t steer)
{
  s_throttle = clamp_1000(throttle);
  s_steer = clamp_1000(steer);
}

void Chassis_Update(void)
{
  uint8_t i;

  for (i = 0U; i < (uint8_t)MOTOR_SIDE_COUNT; i++)
  {
    int32_t cmd;
    int32_t target;
    int16_t speed;
    int16_t out;

    speed = Encoder_GetSpeed((motor_side_t)i);
    if ((motor_side_t)i == MOTOR_SIDE_LEFT)
    {
      cmd = (int32_t)s_throttle + (int32_t)s_steer;
    }
    else
    {
      cmd = (int32_t)s_throttle - (int32_t)s_steer;
    }
    cmd = clamp_1000(cmd);
    target = (cmd * MOTOR_TARGET_MAX_COUNTS) / 1000;

    s_speed[i] = speed;
    s_target[i] = (int16_t)target;

    /* 目标为 0 时直接停止并清 PI 积分,避免摇杆回中后残留占空比 */
    if (target == 0)
    {
      PID_Reset(&s_pid[i]);
      s_fault_ticks[i] = 0U;
      s_fault[i] = 0U;
      MotorOut_SetDuty((motor_side_t)i, 0);
      continue;
    }

    /* 编码器故障保护: 有目标但 500ms 无计数 -> 该侧停机 */
    if (speed == 0)
    {
      if (s_fault_ticks[i] < MOTOR_ENCODER_FAULT_TICKS)
      {
        s_fault_ticks[i]++;
      }
      if (s_fault_ticks[i] >= MOTOR_ENCODER_FAULT_TICKS)
      {
        s_fault[i] = 1U;
      }
    }
    else
    {
      s_fault_ticks[i] = 0U;
    }

    if (s_fault[i] != 0U)
    {
      MotorOut_SetDuty((motor_side_t)i, 0);
      continue;
    }

    out = PID_Update(&s_pid[i], target, speed);
    MotorOut_SetDuty((motor_side_t)i, out);
  }
}

void Chassis_Stop(void)
{
  uint8_t i;

  s_throttle = 0;
  s_steer = 0;
  for (i = 0U; i < (uint8_t)MOTOR_SIDE_COUNT; i++)
  {
    PID_Reset(&s_pid[i]);
    s_target[i] = 0;
    s_speed[i] = 0;
    s_fault_ticks[i] = 0U;
    s_fault[i] = 0U;
  }
  MotorOut_StopAll();
}

int16_t Chassis_GetSpeed(motor_side_t side)
{
  if (side >= MOTOR_SIDE_COUNT)
  {
    return 0;
  }
  return s_speed[side];
}

int16_t Chassis_GetTarget(motor_side_t side)
{
  if (side >= MOTOR_SIDE_COUNT)
  {
    return 0;
  }
  return s_target[side];
}
