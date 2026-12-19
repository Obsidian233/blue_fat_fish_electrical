/**
  ******************************************************************************
  * @file    motor.h
  * @brief   单电机闭环控制接口(BTS7960 + JGB37-520 编码器电机)
  *
  * 接线:
  *   BTS7960 RPWM -> PA6(TIM3_CH1)
  *   BTS7960 LPWM -> PA7(TIM3_CH2)
  *   BTS7960 R_EN/L_EN -> 高电平(可接 5V/3.3V,或自行用 GPIO 控制)
  *   编码器 A -> PB6(TIM4_CH1),编码器 B -> PB7(TIM4_CH2),编码器 VCC/GND
  *   遥控 CH1 -> PA0(TIM2_CH1)
  *
  * 说明:
  *   TIM3 两路 PWM 频率 18kHz(72MHz/(3+1)/(999+1)),0~999。
  *   TIM4 编码器模式 TI1+TI2(4 倍频),主循环每 10ms 采样一次计数差值,
  *   用 PI 控制目标转速(单位为 counts/10ms)。
  ******************************************************************************
  */
#ifndef __MOTOR_H__
#define __MOTOR_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/* ---- 编码器/机械参数:按实物修改 ---- */
#define MOTOR_ENCODER_PPR        11U     /* JGB37-520 常见 11 线 AB 编码器 */
#define MOTOR_GEAR_RATIO         169U    /* 减速比 */
#define MOTOR_ENCODER_QUAD       4U      /* TIM4 编码器模式 TI1+TI2 = 4 倍频 */
#define MOTOR_COUNTS_PER_REV     (MOTOR_ENCODER_PPR * MOTOR_GEAR_RATIO * MOTOR_ENCODER_QUAD)
#define MOTOR_MAX_RPM            100     /* 12V 100RPM 型号,按实际修改 */
#define MOTOR_TARGET_MAX_COUNTS  ((int32_t)((int64_t)MOTOR_COUNTS_PER_REV * MOTOR_MAX_RPM / 6000))

/* 控制周期 ms */
#define MOTOR_CTRL_PERIOD_MS     10U
/* PWM 满量程:ARR=999 */
#define MOTOR_PWM_MAX            999

/* PI 参数:输出=PWM,误差=counts/10ms。积分项直接以 PWM 为单位,
   限幅到整个 PWM 范围,避免稳态需要积分但积分被限幅导致掉速。 */
#define MOTOR_KP                 8
#define MOTOR_KI                 1
#define MOTOR_INTEGRAL_LIMIT     MOTOR_PWM_MAX

/* 编码器无信号保护:目标不为 0 但连续这么久没有计数变化,认为编码器故障并停机 */
#define MOTOR_ENCODER_FAULT_MS   50000U
#define MOTOR_ENCODER_FAULT_TICKS (MOTOR_ENCODER_FAULT_MS / MOTOR_CTRL_PERIOD_MS)

/* 若电机正转时编码器读数为负,把这里改成 -1 */
#define MOTOR_ENCODER_SIGN       -1

void Motor_Init(void);

/* 主循环调用:内部按 10ms 周期执行测速和 PI */
void Motor_Update(void);

/* 立即停止输出(两路 PWM=0) */
void Motor_Stop(void);

int16_t Motor_GetTarget(void);    /* 目标速度 counts/10ms */
int16_t Motor_GetSpeed(void);     /* 实测速度 counts/10ms */
int32_t Motor_GetPosition(void);  /* 累计编码器计数 */

#ifdef __cplusplus
}
#endif

#endif /* __MOTOR_H__ */
