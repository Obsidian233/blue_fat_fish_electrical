/**
  ******************************************************************************
  * @file    encoder.h
  * @brief   左右两侧编码器读取接口(TIM4 左 / TIM1 右, 4 倍频)
  ******************************************************************************
  */
#ifndef __ENCODER_H__
#define __ENCODER_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include "app_config.h"

void     Encoder_Init(void);
void     Encoder_Update(void);                     /* 10ms 调用 */
int16_t  Encoder_GetDelta(motor_side_t side);      /* 原始带符号增量 */
int16_t  Encoder_GetSpeed(motor_side_t side);      /* 乘方向符号后的速度 counts/10ms */
int32_t  Encoder_GetPosition(motor_side_t side);   /* 累计计数 */
void     Encoder_Reset(void);

#ifdef __cplusplus
}
#endif

#endif /* __ENCODER_H__ */
