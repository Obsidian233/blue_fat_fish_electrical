/**
  ******************************************************************************
  * @file    led.h
  * @brief   板载/外接 LED PWM 调光接口(TIM3_CH1 / PA6,1kHz)
  ******************************************************************************
  */
#ifndef __LED_H__
#define __LED_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/* 亮度满量程:TIM3 ARR = 999,因此 0~1000 对应 0~100% 占空比 */
#define LED_BRIGHTNESS_MAX  1000U

/* 初始化:启动 TIM3 CH1 PWM,默认亮度 0 */
void LED_Init(void);

/* 设置亮度 0 ~ 1000(0=灭,1000=最亮) */
void LED_SetBrightness(uint16_t brightness);

/* 读取当前亮度设定值 */
uint16_t LED_GetBrightness(void);

#ifdef __cplusplus
}
#endif

#endif /* __LED_H__ */
