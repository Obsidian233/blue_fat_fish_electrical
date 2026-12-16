/**
  ******************************************************************************
  * @file    pid.c
  * @brief   通用 PID/PI 算法实现
  ******************************************************************************
  */
#include "pid.h"

static int32_t clamp_i32(int32_t value, int32_t limit)
{
  if (value > limit)
  {
    return limit;
  }
  if (value < -limit)
  {
    return -limit;
  }
  return value;
}

void PID_Init(PID_t *pid, int32_t kp, int32_t ki, int32_t kd,
              int32_t integral_limit, int32_t out_limit)
{
  pid->kp = kp;
  pid->ki = ki;
  pid->kd = kd;
  pid->integral = 0;
  pid->integral_limit = integral_limit;
  pid->out_limit = out_limit;
  pid->prev_measurement = 0;
  pid->has_prev = 0U;
}

int16_t PID_Update(PID_t *pid, int32_t setpoint, int32_t measurement)
{
  int32_t error = setpoint - measurement;
  int32_t derivative = 0;
  int32_t integral_next;
  int32_t out;

  if ((pid->kd != 0) && (pid->has_prev != 0U))
  {
    derivative = -pid->kd * (measurement - pid->prev_measurement);
  }
  pid->prev_measurement = measurement;
  pid->has_prev = 1U;

  integral_next = pid->integral + pid->ki * error;
  integral_next = clamp_i32(integral_next, pid->integral_limit);

  out = pid->kp * error + integral_next + derivative;

  if (out > pid->out_limit)
  {
    out = pid->out_limit;
    if (error > 0)
    {
      integral_next -= pid->ki * error;
      integral_next = clamp_i32(integral_next, pid->integral_limit);
    }
  }
  else if (out < -pid->out_limit)
  {
    out = -pid->out_limit;
    if (error < 0)
    {
      integral_next -= pid->ki * error;
      integral_next = clamp_i32(integral_next, pid->integral_limit);
    }
  }

  pid->integral = integral_next;
  return (int16_t)out;
}

void PID_Reset(PID_t *pid)
{
  pid->integral = 0;
  pid->prev_measurement = 0;
  pid->has_prev = 0U;
}
