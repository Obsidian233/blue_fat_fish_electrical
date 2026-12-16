/**
  ******************************************************************************
  * @file    app_config.h
  * @brief   全局配置:引脚/通道映射、机械参数、PID 参数、保护参数
  *
  * 引脚分配:
  *   TIM1  PA8/PA9   : 右侧编码器 A/B
  *   TIM2  PA0/PA1   : 遥控输入 CH1/CH2
  *   TIM3  PA6/PA7   : 左侧 BTS7960 RPWM/LPWM
  *   TIM3  PB0/PB1   : 右侧 BTS7960 RPWM/LPWM
  *   TIM4  PB6/PB7   : 左侧编码器 A/B
  ******************************************************************************
  */
#ifndef __APP_CONFIG_H__
#define __APP_CONFIG_H__

#include <stdint.h>

/* ---------------- 底盘电机侧 ---------------- */
typedef enum
{
  MOTOR_SIDE_LEFT  = 0,
  MOTOR_SIDE_RIGHT = 1,
  MOTOR_SIDE_COUNT = 2
} motor_side_t;

/* ---------------- 遥控通道映射 ---------------- */
#define RC_CHANNEL_COUNT     2U
/* PA0/TIM2_CH1 接接收机 CH1 = 油门; PA1/TIM2_CH2 接接收机 CH2 = 转向。
   如果实际接线相反, 对调这两个数字即可。 */
#define RC_CH_THROTTLE       0U
#define RC_CH_STEER          1U

#define RC_PULSE_MIN_US      1000U
#define RC_PULSE_CENTER_US   1500U
#define RC_PULSE_MAX_US      2000U
#define RC_DEADZONE_US       15U
#define RC_TIMEOUT_MS        100U

/* ---------------- 电流/电机机械参数 ---------------- */
#define MOTOR_ENCODER_PPR     11U
#define MOTOR_GEAR_RATIO      169U
#define MOTOR_ENCODER_QUAD    4U
#define MOTOR_COUNTS_PER_REV  (MOTOR_ENCODER_PPR * MOTOR_GEAR_RATIO * MOTOR_ENCODER_QUAD)
#define MOTOR_MAX_RPM         100U
/* 10ms 内最大计数 = 7436 * 100 / 6000 ~= 124 */
#define MOTOR_TARGET_MAX_COUNTS \
  ((int32_t)((uint32_t)MOTOR_COUNTS_PER_REV * MOTOR_MAX_RPM / 6000U))

/* 编码器方向:如果某侧正转时计数为负, 把对应值改成 -1 或 +1 */
#define ENCODER_SIGN_LEFT     (-1)
#define ENCODER_SIGN_RIGHT    (-1)

/* ---------------- 控制参数 ---------------- */
#define MOTOR_CTRL_PERIOD_MS  10U
#define MOTOR_PWM_MAX         999
#define CHASSIS_KP            8
#define CHASSIS_KI            1
#define CHASSIS_INTEGRAL_LIMIT MOTOR_PWM_MAX

/* 目标不为 0 但连续 500ms 测不到计数 -> 该侧认为编码器故障并停机 */
#define MOTOR_ENCODER_FAULT_MS    500U
#define MOTOR_ENCODER_FAULT_TICKS (MOTOR_ENCODER_FAULT_MS / MOTOR_CTRL_PERIOD_MS)

#endif /* __APP_CONFIG_H__ */
