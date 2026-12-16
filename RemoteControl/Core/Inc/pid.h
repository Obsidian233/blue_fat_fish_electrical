/**
  ******************************************************************************
  * @file    pid.h
  * @brief   通用 PID/PI 算法接口(纯数学, 不依赖 HAL)
  ******************************************************************************
  */
#ifndef __PID_H__
#define __PID_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

typedef struct
{
  int32_t kp;
  int32_t ki;
  int32_t kd;
  int32_t integral;
  int32_t integral_limit;
  int32_t out_limit;
  int32_t prev_measurement;
  uint8_t has_prev;
} PID_t;

void    PID_Init(PID_t *pid, int32_t kp, int32_t ki, int32_t kd,
                 int32_t integral_limit, int32_t out_limit);
/* 固定 10ms 控制周期, 输入/输出都用 counts/10ms 与 PWM 千分比 */
int16_t PID_Update(PID_t *pid, int32_t setpoint, int32_t measurement);
void    PID_Reset(PID_t *pid);

#ifdef __cplusplus
}
#endif

#endif /* __PID_H__ */
