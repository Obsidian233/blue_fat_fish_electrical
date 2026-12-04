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

/* 自动量程:记录 CH1 已观测到的最小/最大脉宽,把实际行程(微调或摇杆)
   映射到 0~100% 亮度。至少观测到 RC_CAL_MIN_SPAN_US 的行程才算校准完成。 */
#define RC_CAL_MIN_SPAN_US  10U

/* 初始化并启动 TIM2 CH1/CH2 的 PWM 输入捕获 */
void RC_Init(void);

/* 主循环周期调用:中值滤波、自动量程更新、信号超时处理 */
void RC_Update(void);

/* 最近一次高电平脉宽(us),已做 5 点中值滤波;无效时返回 0 */
uint16_t RC_GetPulseUs(void);

/* 最近一帧的原始脉宽(us),未滤波,便于调试 */
uint16_t RC_GetRawPulseUs(void);

/* 最近一次的 PWM 周期(us),可用于判断 50Hz / 330Hz 模式 */
uint16_t RC_GetPeriodUs(void);

/* 相对中位 1500us 的偏移(us),范围约 -500 ~ +500 */
int16_t RC_GetOffsetUs(void);

/* 信号是否有效(已收到有效帧且未超时) */
uint8_t RC_IsValid(void);

/* 自动量程:已观测到的最小/最大脉宽(us) */
uint16_t RC_GetMinPulseUs(void);
uint16_t RC_GetMaxPulseUs(void);

/* 是否已完成量程校准(已走过一段足够大的行程) */
uint8_t RC_IsCalibrated(void);

/* 累计收到的有效帧数,可用于调试/确认接收机是否在输出 */
uint32_t RC_GetFrameCount(void);

#ifdef __cplusplus
}
#endif

#endif /* __RC_H__ */
