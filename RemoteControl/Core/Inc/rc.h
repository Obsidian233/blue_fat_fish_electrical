/**
  ******************************************************************************
  * @file    rc.h
  * @brief   HOTRC DS600 / F-06A 接收机单通道 PWM 解包接口
  *
  * 接线:接收机 CH1 信号 -> PA0(TIM2_CH1),接收机 GND -> 开发板 GND。
  * TIM2 配置为 PWM Input 模式,计数时钟 1MHz,1 tick = 1us。
  ******************************************************************************
  */
#ifndef __RC_H__
#define __RC_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/* DS600 标准 PWM:1000us(-100%) ~ 1500us(中位) ~ 2000us(+100%) */
#define RC_PULSE_MIN_US     1000U
#define RC_PULSE_MAX_US     2000U
#define RC_PULSE_CENTER_US  1500U

/* 超过该时间没有收到有效帧,判定信号丢失 */
#define RC_TIMEOUT_MS       100U

/* 初始化并启动 TIM2 CH1/CH2 的 PWM 输入捕获 */
void RC_Init(void);

/* 主循环周期调用:处理信号超时/失效 */
void RC_Update(void);

/* 最近一次的通道 1 高电平脉宽(us);无效时返回 0 */
uint16_t RC_GetPulseUs(void);

/* 最近一次的 PWM 周期(us),可用于判断 50Hz / 330Hz 模式 */
uint16_t RC_GetPeriodUs(void);

/* 相对中位 1500us 的偏移(us),范围约 -500 ~ +500,适合做"微调" */
int16_t RC_GetOffsetUs(void);

/* 信号是否有效(已收到有效帧且未超时) */
uint8_t RC_IsValid(void);

/* 累计收到的有效帧数,可用于调试/确认接收机是否在输出 */
uint32_t RC_GetFrameCount(void);

#ifdef __cplusplus
}
#endif

#endif /* __RC_H__ */
