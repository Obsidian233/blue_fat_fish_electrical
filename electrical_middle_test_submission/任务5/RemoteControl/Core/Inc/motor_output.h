/**
  ******************************************************************************
  * @file    motor_output.h
  * @brief   BTS7960 电机输出接口(TIM3 四路 PWM)
  *
  * 左侧: PA6=RPWM(CH1), PA7=LPWM(CH2)
  * 右侧: PB0=RPWM(CH3), PB1=LPWM(CH4)
  ******************************************************************************
  */
#ifndef __MOTOR_OUTPUT_H__
#define __MOTOR_OUTPUT_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include "app_config.h"

void MotorOut_Init(void);
/* duty: -999 ~ +999; 正=正转(开 RPWM), 负=反转(开 LPWM), 0=停止 */
void MotorOut_SetDuty(motor_side_t side, int16_t duty);
void MotorOut_StopAll(void);

#ifdef __cplusplus
}
#endif

#endif /* __MOTOR_OUTPUT_H__ */
