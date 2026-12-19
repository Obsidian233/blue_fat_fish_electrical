/**
  ******************************************************************************
  * @file    chassis.h
  * @brief   左右两侧差速底盘控制接口
  ******************************************************************************
  */
#ifndef __CHASSIS_H__
#define __CHASSIS_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include "app_config.h"

void    Chassis_Init(void);
/* throttle/steer: -1000 ~ +1000 */
void    Chassis_SetCommand(int16_t throttle, int16_t steer);
/* 10ms 调用: 读编码器速度 -> 左右 PI -> 电机输出 */
void    Chassis_Update(void);
void    Chassis_Stop(void);

int16_t Chassis_GetSpeed(motor_side_t side);
int16_t Chassis_GetTarget(motor_side_t side);

#ifdef __cplusplus
}
#endif

#endif /* __CHASSIS_H__ */
