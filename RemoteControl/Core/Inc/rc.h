/**
  ******************************************************************************
  * @file    rc.h
  * @brief   HOTRC DS600 / F-06A 两路 PWM 输入接口
  *
  * 接线:
  *   接收机 CH1 信号 -> PA0 (TIM2_CH1)
  *   接收机 CH2 信号 -> PA1 (TIM2_CH2)
  *   接收机 GND      -> 开发板 GND
  *
  * TIM2: 1MHz 计数, 两路 Input Capture Direct, 中断中切换上升/下降沿极性,
  *       分别测量高电平脉宽。
  ******************************************************************************
  */
#ifndef __RC_H__
#define __RC_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include "app_config.h"

void     RC_Init(void);
void     RC_Update(void);

/* 返回最近一次高电平脉宽(us); 无效时返回 0 */
uint16_t RC_GetPulseUs(uint8_t ch);
/* 返回 PWM 周期(us) */
uint16_t RC_GetPeriodUs(uint8_t ch);
/* 返回标准化值 -1000 ~ +1000, 中位 0, 带死区 */
int16_t  RC_GetValue(uint8_t ch);
/* 信号是否有效 */
uint8_t  RC_IsValid(uint8_t ch);
/* 累计有效帧数 */
uint32_t RC_GetFrameCount(uint8_t ch);

#ifdef __cplusplus
}
#endif

#endif /* __RC_H__ */
