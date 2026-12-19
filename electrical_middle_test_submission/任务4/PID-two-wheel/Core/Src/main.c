/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "tim.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
#define MOTOR_PWM_MAX      999
#define CTRL_PERIOD_MS     10
#define TARGET_SPEED       30  // 目标速度：脉冲数/10ms，先设100测试

#define LEFT_KP            100.0f
#define LEFT_KI            5.0f
#define RIGHT_KP           100.0f
#define RIGHT_KI           5.0f

#define LEFT_ENCODER_SIGN  1     // 若正转时 left_delta 为负，改成 -1
#define RIGHT_ENCODER_SIGN 1     // 若正转时 right_delta 为负，改成 -1

// 以下变量全部加 volatile，方便 Live Watches 实时监视
volatile int16_t left_delta = 0;
volatile int16_t right_delta = 0;
volatile int16_t left_speed = 0;
volatile int16_t right_speed = 0;
volatile int16_t left_out = 0;
volatile int16_t right_out = 0;
volatile int32_t left_err = 0;
volatile int32_t right_err = 0;

static uint16_t last_left_cnt = 0;
static uint16_t last_right_cnt = 0;
static float left_integral = 0.0f;
static float right_integral = 0.0f;
static uint32_t last_tick = 0;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
static void Motor_SetPwm(int16_t left_duty, int16_t right_duty)
{
  // 限幅
  if (left_duty > MOTOR_PWM_MAX)   left_duty = MOTOR_PWM_MAX;
  if (left_duty < -MOTOR_PWM_MAX)  left_duty = -MOTOR_PWM_MAX;
  if (right_duty > MOTOR_PWM_MAX)  right_duty = MOTOR_PWM_MAX;
  if (right_duty < -MOTOR_PWM_MAX) right_duty = -MOTOR_PWM_MAX;

  // 左轮 TIM2：先两路清零，再按方向输出
  __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, 0);
  __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, 0);
  if (left_duty > 0)
    __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, (uint32_t)left_duty);
  else if (left_duty < 0)
    __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, (uint32_t)(-left_duty));

  // 右轮 TIM1：先两路清零，再按方向输出
  __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, 0);
  __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_2, 0);
  if (right_duty > 0)
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, (uint32_t)right_duty);
  else if (right_duty < 0)
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_2, (uint32_t)(-right_duty));
}
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void) {
  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_TIM1_Init();
  MX_TIM2_Init();
  MX_TIM3_Init();
  MX_TIM4_Init();
  /* USER CODE BEGIN 2 */
  // 初始占空比 0
  __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, 0);
  __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, 0);
  __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, 0);
  __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_2, 0);

  // 启动 PWM
  HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_1);
  HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_2);
  HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1);
  HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_2);
  __HAL_TIM_MOE_ENABLE(&htim1);

  // 启动编码器 TIM3(左) / TIM4(右)
  HAL_TIM_Encoder_Start(&htim3, TIM_CHANNEL_ALL);
  HAL_TIM_Encoder_Start(&htim4, TIM_CHANNEL_ALL);

  // 清零并初始化快照
  __HAL_TIM_SET_COUNTER(&htim3, 0);
  __HAL_TIM_SET_COUNTER(&htim4, 0);
  last_left_cnt  = (uint16_t)TIM3->CNT;
  last_right_cnt = (uint16_t)TIM4->CNT;
  last_tick = HAL_GetTick();
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    uint32_t now = HAL_GetTick();
    if ((now - last_tick) >= CTRL_PERIOD_MS)
    {
      last_tick += CTRL_PERIOD_MS;
      if ((now - last_tick) > 50U) {
        last_tick = now; // 防止长时间阻塞后积分猛冲
      }

      // 1. 读编码器：无符号相减再转有符号，解决溢出问题
      uint16_t now_left  = (uint16_t)TIM3->CNT;
      uint16_t now_right = (uint16_t)TIM4->CNT;

      left_delta  = (int16_t)(now_left  - last_left_cnt);
      right_delta = (int16_t)(now_right - last_right_cnt);

      last_left_cnt  = now_left;
      last_right_cnt = now_right;

      // 2. 实际速度（含方向修正）
      left_speed  = (int16_t)(left_delta  * LEFT_ENCODER_SIGN);
      right_speed = (int16_t)(right_delta * RIGHT_ENCODER_SIGN);

      // 3. 左轮 PI 计算
      left_err = (int32_t)TARGET_SPEED - (int32_t)left_speed;
      left_integral += LEFT_KI * (float)left_err;
      if (left_integral > 500.0f)  left_integral = 500.0f;
      if (left_integral < -500.0f) left_integral = -500.0f;

      float l_calc = LEFT_KP * (float)left_err + left_integral;
      if (l_calc > MOTOR_PWM_MAX)   l_calc = MOTOR_PWM_MAX;
      if (l_calc < -MOTOR_PWM_MAX)  l_calc = -MOTOR_PWM_MAX;
      left_out = (int16_t)l_calc;

      // 4. 右轮 PI 计算
      right_err = (int32_t)TARGET_SPEED - (int32_t)right_speed;
      right_integral += RIGHT_KI * (float)right_err;
      if (right_integral > 500.0f)  right_integral = 500.0f;
      if (right_integral < -500.0f) right_integral = -500.0f;

      float r_calc = RIGHT_KP * (float)right_err + right_integral;
      if (r_calc > MOTOR_PWM_MAX)   r_calc = MOTOR_PWM_MAX;
      if (r_calc < -MOTOR_PWM_MAX)  r_calc = -MOTOR_PWM_MAX;
      right_out = (int16_t)r_calc;

      // 5. 输出 PWM
      Motor_SetPwm(left_out, right_out);
    }
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}
/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
