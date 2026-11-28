/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * <h2><center>&copy; Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.</center></h2>
  *
  * This software component is licensed by ST under BSD 3-Clause license,
  * the "License"; You may not use this file except in compliance with the
  * License. You may obtain a copy of the License at:
  *                        opensource.org/licenses/BSD-3-Clause
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
#include "scheduler.h"
#include "software_timer.h"
#include "traffic_light.h"
#include "button.h"
#include "i2c_scan.h"
#include "dht20.h"
#include "lcd.h"
#include "global.h"
#include "fsm_manual.h"
#include "fsm_tuning.h"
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
I2C_HandleTypeDef hi2c1;

TIM_HandleTypeDef htim2;

UART_HandleTypeDef huart2;

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART2_UART_Init(void);
static void MX_I2C1_Init(void);
static void MX_TIM2_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
/* Redirect printf() to USART2 (ST-Link Virtual COM Port, 115200 8N1) */
int __io_putchar(int ch)
{
    uint8_t c = (uint8_t)ch;
    (void)HAL_UART_Transmit(&huart2, &c, 1U, 10U);
    return ch;
}

static void auto_enter_phase(int next_status)
{
    status = next_status;
    g_system_mode = MODE_AUTO;
    g_auto_reset_req = 0U;

    switch (next_status)
    {
        case AUTO_RED1_GREEN2:
            g_road1_color = RED;
            g_road2_color = GREEN;
            g_road1_countdown = g_time_red;
            g_road2_countdown = g_time_green;
            traffic_set(ROAD_1, RED);
            traffic_set(ROAD_2, GREEN);
            setTimer(TIMER_TRAFFIC_PHASE, (uint32_t)g_time_green * 1000U);
            setTimer(TIMER_COUNTDOWN_1S, 1000U);
            break;

        case AUTO_RED1_AMBER2:
            g_road1_color = RED;
            g_road2_color = AMBER;
            g_road1_countdown = g_time_amber;
            g_road2_countdown = g_time_amber;
            traffic_set(ROAD_1, RED);
            traffic_set(ROAD_2, AMBER);
            setTimer(TIMER_TRAFFIC_PHASE, (uint32_t)g_time_amber * 1000U);
            setTimer(TIMER_COUNTDOWN_1S, 1000U);
            break;

        case AUTO_GREEN1_RED2:
            g_road1_color = GREEN;
            g_road2_color = RED;
            g_road1_countdown = g_time_green;
            g_road2_countdown = g_time_red;
            traffic_set(ROAD_1, GREEN);
            traffic_set(ROAD_2, RED);
            setTimer(TIMER_TRAFFIC_PHASE, (uint32_t)g_time_green * 1000U);
            setTimer(TIMER_COUNTDOWN_1S, 1000U);
            break;

        case AUTO_AMBER1_RED2:
        default:
            g_road1_color = AMBER;
            g_road2_color = RED;
            g_road1_countdown = g_time_amber;
            g_road2_countdown = g_time_amber;
            traffic_set(ROAD_1, AMBER);
            traffic_set(ROAD_2, RED);
            setTimer(TIMER_TRAFFIC_PHASE, (uint32_t)g_time_amber * 1000U);
            setTimer(TIMER_COUNTDOWN_1S, 1000U);
            break;
    }
}

static void auto_mode_reset_cycle(void)
{
    /* If returning from Manual where Road 1 was already GREEN, resume smoothly at GREEN1_RED2 */
    if (g_road1_color == GREEN && g_road2_color == RED)
    {
        auto_enter_phase(AUTO_GREEN1_RED2);
    }
    else
    {
        auto_enter_phase(AUTO_RED1_GREEN2);
    }
}

/* Periodic 500ms Heartbeat LED task on PA5 */
static void heartbeat_led_task(void)
{
    HAL_GPIO_TogglePin(LD2_GPIO_Port, LD2_Pin);
}

/* Automatic Mode FSM runner */
static void fsm_automatic_run(void)
{
    if (status < AUTO_INIT || status > AUTO_AMBER1_RED2)
    {
        return;
    }

    /* BTN_1 (Board 1 Left) or Nucleo B1: Transition safely AUTO -> MANUAL */
    if (isButtonPressed(BTN_1) || isButtonPressed(BTN_USER))
    {
        button_clear_flags();
        status = MAN_INIT;
        return;
    }

    if (status == AUTO_INIT || g_auto_reset_req != 0U)
    {
        auto_mode_reset_cycle();
        return;
    }

    /* 1-second countdown update for LCD Row 0 */
    if (timer_flag[TIMER_COUNTDOWN_1S] == 1U)
    {
        if (g_road1_countdown > 1U) g_road1_countdown--;
        if (g_road2_countdown > 1U) g_road2_countdown--;
        setTimer(TIMER_COUNTDOWN_1S, 1000U);
    }

    /* Automatic 4-phase cycle transitions */
    if (timer_flag[TIMER_TRAFFIC_PHASE] == 1U)
    {
        switch (status)
        {
            case AUTO_RED1_GREEN2:
                auto_enter_phase(AUTO_RED1_AMBER2);
                break;
            case AUTO_RED1_AMBER2:
                auto_enter_phase(AUTO_GREEN1_RED2);
                break;
            case AUTO_GREEN1_RED2:
                auto_enter_phase(AUTO_AMBER1_RED2);
                break;
            case AUTO_AMBER1_RED2:
            default:
                auto_enter_phase(AUTO_RED1_GREEN2);
                break;
        }
    }
}

/* Top-level Traffic System Dispatcher scheduled every 20ms (2 ticks) */
static void traffic_controller_task(void)
{
    fsm_automatic_run();
    fsm_manual_run();
    fsm_tuning_run();
}
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{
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
  __HAL_RCC_AFIO_CLK_ENABLE();
  __HAL_AFIO_REMAP_SWJ_NOJTAG();
  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_USART2_UART_Init();
  MX_I2C1_Init();
  MX_TIM2_Init();
  /* USER CODE BEGIN 2 */
  /* Ensure internal pull-ups on active-LOW button inputs so floating pins never false-trigger */
  {
    GPIO_InitTypeDef btnPullStruct = {0};
    btnPullStruct.Mode = GPIO_MODE_INPUT;
    btnPullStruct.Pull = GPIO_PULLUP;
    btnPullStruct.Pin = BTN_1_Pin | BTN_2_Pin;
    HAL_GPIO_Init(GPIOA, &btnPullStruct);
    btnPullStruct.Pin = BTN_3_Pin;
    HAL_GPIO_Init(BTN_3_GPIO_Port, &btnPullStruct);
    btnPullStruct.Pin = BTN_4_Pin;
    HAL_GPIO_Init(BTN_4_GPIO_Port, &btnPullStruct);
  }

  global_init();
  button_init();
  fsm_tuning_init();

  /* Step 3.4: Scan I2C1 bus (PB8=SCL, PB9=SDA) and identify DHT20 & LCD */
  g_i2c_scan = I2C_Scan_Bus(&hi2c1);

  /* Step 5: Initialize I2C LCD (auto-detects 0x27 / 0x3F / 0x3E) */
  if (lcd_init(&hi2c1, g_i2c_scan.lcd_address))
  {
    lcd_print_line(0U, "CO3009 TRAFFIC");
    lcd_print_line(1U, "INIT DHT20...");
  }

  /* Step 5: Initialize DHT20 sensor and take initial reading */
  if (DHT20_Init(&hi2c1) == DHT20_OK)
  {
    float init_temp = 0.0f;
    float init_hum  = 0.0f;
    (void)DHT20_Read(&init_temp, &init_hum);
  }

  /* Step 4-6: Register all periodic tasks on O(1) Scheduler (1 tick = 10ms) */
  SCH_Init();
  auto_mode_reset_cycle();

  (void)SCH_Add_Task(timerRun,                0U, 1U);                      /* 10ms  */
  (void)SCH_Add_Task(button_reading,          0U, 1U);                      /* 10ms  */
  (void)SCH_Add_Task(traffic_controller_task, 1U, 2U);                      /* 20ms  */
  (void)SCH_Add_Task(lcd_display_update_task, 5U, 25U);                     /* 250ms */
  (void)SCH_Add_Task(dht20_read,              10U, DHT20_READ_PERIOD_TICKS);/* 2.5s  */
  (void)SCH_Add_Task(heartbeat_led_task,      0U, 50U);                     /* 500ms */

  HAL_TIM_Base_Start_IT(&htim2);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
    SCH_Dispatch_Tasks();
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
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI_DIV2;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL2;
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

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief I2C1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C1_Init(void)
{

  /* USER CODE BEGIN I2C1_Init 0 */

  /* USER CODE END I2C1_Init 0 */

  /* USER CODE BEGIN I2C1_Init 1 */

  /* USER CODE END I2C1_Init 1 */
  hi2c1.Instance = I2C1;
  hi2c1.Init.ClockSpeed = 100000;
  hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C1_Init 2 */

  /* USER CODE END I2C1_Init 2 */

}

/**
  * @brief TIM2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM2_Init(void)
{

  /* USER CODE BEGIN TIM2_Init 0 */

  /* USER CODE END TIM2_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};

  /* USER CODE BEGIN TIM2_Init 1 */

  /* USER CODE END TIM2_Init 1 */
  htim2.Instance = TIM2;
  htim2.Init.Prescaler = 7999;
  htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim2.Init.Period = 9;
  htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim2) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim2, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim2, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM2_Init 2 */

  /* USER CODE END TIM2_Init 2 */

}

/**
  * @brief USART2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART2_UART_Init(void)
{

  /* USER CODE BEGIN USART2_Init 0 */

  /* USER CODE END USART2_Init 0 */

  /* USER CODE BEGIN USART2_Init 1 */

  /* USER CODE END USART2_Init 1 */
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 115200;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART2_Init 2 */

  /* USER CODE END USART2_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(LD2_GPIO_Port, LD2_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, TL2_B_Pin|TL1_A_Pin|TL2_A_Pin|TL1_B_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(LD2C9_GPIO_Port, LD2C9_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin : B1_Pin */
  GPIO_InitStruct.Pin = B1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(B1_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : LD2_Pin */
  GPIO_InitStruct.Pin = LD2_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(LD2_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : TL2_B_Pin TL1_A_Pin TL2_A_Pin TL1_B_Pin */
  GPIO_InitStruct.Pin = TL2_B_Pin|TL1_A_Pin|TL2_A_Pin|TL1_B_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pin : BTN_3_Pin */
  GPIO_InitStruct.Pin = BTN_3_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(BTN_3_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : LD2C9_Pin */
  GPIO_InitStruct.Pin = LD2C9_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(LD2C9_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : BTN_1_Pin BTN_2_Pin */
  GPIO_InitStruct.Pin = BTN_1_Pin|BTN_2_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pin : BTN_4_Pin */
  GPIO_InitStruct.Pin = BTN_4_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(BTN_4_GPIO_Port, &GPIO_InitStruct);

  /* EXTI interrupt init*/
  HAL_NVIC_SetPriority(EXTI15_10_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(EXTI15_10_IRQn);

}

/* USER CODE BEGIN 4 */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim){
	if (htim->Instance == TIM2){
		SCH_Update();
	}
}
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

#ifdef  USE_FULL_ASSERT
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

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
