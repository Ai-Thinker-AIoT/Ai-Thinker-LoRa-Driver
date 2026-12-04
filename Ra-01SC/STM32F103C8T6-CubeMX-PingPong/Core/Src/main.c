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
#include <stdio.h>
#include <string.h>
#include "radio.h"
#include "LLCC68-board.h"
/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define LORA_FRE                    470500000     // 频率：470.5MHz
#define LORA_TX_OUTPUT_POWER        22            // 发射功率：0~22dBm
#define LORA_BANDWIDTH              0             // 带宽：0=125kHz,1=250kHz,2=500kHz
#define LORA_SPREADING_FACTOR       9             // 扩频因子：7~12
#define LORA_CODINGRATE             1             // 编码率：1=4/5,2=4/6,3=4/7,4=4/8
#define LORA_PREAMBLE_LENGTH        8             // 前导码长度
#define LORA_RX_TIMEOUT_VALUE       5000          // 接收超时(ms)
#define LORA_MODE                   1             // 1=发送模式，0=接收模式

const char *sendData = "TEST";          // 要发送的数据
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
SPI_HandleTypeDef hspi1;    // SPI1句柄，用于与SX1276通信

TIM_HandleTypeDef htim3;    // TIM3定时器句柄，用于LoRa超时计时

UART_HandleTypeDef huart1;  // USART1串口句柄，用于调试输出

/* USER CODE BEGIN PV */
static RadioEvents_t radioEvents;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_SPI1_Init(void);
static void MX_USART1_UART_Init(void);
static void MX_TIM3_Init(void);
/* USER CODE BEGIN PFP */
static void onTxDone(void);
static void onRxDone(uint8_t *payload, uint16_t size, int16_t rssi, int8_t snr);
static void onTxTimeout(void);
static void onRxTimeout(void);
static void onRxError(void);
static void loraInit(void);
#if LORA_MODE == 1
static void loraSend(void);
#endif
#if LORA_MODE == 0
static void loraReceive(void);
#endif
int fputc(int ch, FILE *f)
{
  HAL_UART_Transmit(&huart1, (uint8_t *)&ch, 1, HAL_MAX_DELAY);
  return ch;
}
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
// ========== LoRa事件回调 ==========
static void onTxDone(void)
{
  printf("[TX] Done!\r\n");
  Radio.Standby();

#if LORA_MODE == 1
  HAL_Delay(1000);
  printf("[TX] Sending again: %s\r\n", sendData);
  Radio.Send((uint8_t *)sendData, strlen(sendData) + 1);
#endif
}

static void onRxDone(uint8_t *payload, uint16_t size, int16_t rssi, int8_t snr)
{
  printf("[RX] Done!\r\n");
  printf("[RX] Size: %d\r\n", size);
  printf("[RX] RSSI: %d dBm\r\n", rssi);
  printf("[RX] SNR: %d dB\r\n", snr);
  printf("[RX] Data: %s\r\n", (char*)payload);

  Radio.Standby();

#if LORA_MODE == 0
  Radio.Rx(LORA_RX_TIMEOUT_VALUE);
#endif
}

static void onTxTimeout(void)
{
  printf("[TX] Timeout!\r\n");
  Radio.Standby();

#if LORA_MODE == 1
  Radio.Send((uint8_t *)sendData, strlen(sendData) + 1);
#endif
}

static void onRxTimeout(void)
{
  printf("[RX] Timeout, retrying...\r\n");
  Radio.Standby();

#if LORA_MODE == 0
  Radio.Rx(LORA_RX_TIMEOUT_VALUE);
#endif
}

static void onRxError(void)
{
  printf("[RX] Error, retrying...\r\n");
  Radio.Standby();

#if LORA_MODE == 0
  Radio.Rx(LORA_RX_TIMEOUT_VALUE);
#endif
}

// ========== LoRa初始化 ==========
static void loraInit(void)
{
  printf("Reset LLCC68...\r\n");
  LLCC68ResetInit();

  printf("Init timer...\r\n");
  LLCC68TimerInit();

  radioEvents.TxDone = onTxDone;
  radioEvents.RxDone = onRxDone;
  radioEvents.TxTimeout = onTxTimeout;
  radioEvents.RxTimeout = onRxTimeout;
  radioEvents.RxError = onRxError;

  printf("Init radio...\r\n");
  Radio.Init(&radioEvents);

  printf("Set frequency: %d Hz\r\n", LORA_FRE);
  Radio.SetChannel(LORA_FRE);

  printf("Lora OK\r\n");
}

// ========== 发送模式配置 ==========
#if LORA_MODE == 1
static void loraSend(void)
{
  Radio.SetTxConfig(
    MODEM_LORA,
    LORA_TX_OUTPUT_POWER,
    0,
    LORA_BANDWIDTH,
    LORA_SPREADING_FACTOR,
    LORA_CODINGRATE,
    LORA_PREAMBLE_LENGTH,
    0,
    true,
    0, 0,
    0,
    3000
  );

  printf("TX Power: %d dBm\r\n", LORA_TX_OUTPUT_POWER);
  printf("SF: %d\r\n", LORA_SPREADING_FACTOR);
  printf("BW: %d\r\n", LORA_BANDWIDTH);
  printf("Sending: %s\r\n", sendData);

  Radio.Send((uint8_t *)sendData, strlen(sendData) + 1);
}
#endif
// ========== 接收模式配置 ==========
#if LORA_MODE == 0
static void loraReceive(void)
{
  Radio.SetRxConfig(
    MODEM_LORA,
    LORA_BANDWIDTH,
    LORA_SPREADING_FACTOR,
    LORA_CODINGRATE,
    0,
    LORA_PREAMBLE_LENGTH,
    0,
    0,
    0,
    true,
    0, 0,
    0,
    false
  );

  printf("SF: %d\r\n", LORA_SPREADING_FACTOR);
  printf("BW: %d\r\n", LORA_BANDWIDTH);
  printf("Waiting for data...\r\n");

  Radio.Rx(LORA_RX_TIMEOUT_VALUE);
}
#endif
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

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_SPI1_Init();
  MX_USART1_UART_Init();
  MX_TIM3_Init();
  /* USER CODE BEGIN 2 */
printf("LoRa Init...\r\n");
loraInit();

#if LORA_MODE == 1
loraSend();
printf("Send mode\r\n");
#else
loraReceive();
printf("Receive mode\r\n");
#endif

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
		Radio.IrqProcess();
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
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL4;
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
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_1) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief SPI1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_SPI1_Init(void)
{

  /* USER CODE BEGIN SPI1_Init 0 */

  /* USER CODE END SPI1_Init 0 */

  /* USER CODE BEGIN SPI1_Init 1 */

  /* USER CODE END SPI1_Init 1 */
  /* SPI1 parameter configuration*/
  hspi1.Instance = SPI1;
  hspi1.Init.Mode = SPI_MODE_MASTER;
  hspi1.Init.Direction = SPI_DIRECTION_2LINES;
  hspi1.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi1.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi1.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi1.Init.NSS = SPI_NSS_SOFT;
  hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_32;
  hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi1.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi1.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi1.Init.CRCPolynomial = 10;
  if (HAL_SPI_Init(&hspi1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SPI1_Init 2 */

  /* USER CODE END SPI1_Init 2 */

}

/**
  * @brief TIM3 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM3_Init(void)
{

  /* USER CODE BEGIN TIM3_Init 0 */

  /* USER CODE END TIM3_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};

  /* USER CODE BEGIN TIM3_Init 1 */

  /* USER CODE END TIM3_Init 1 */
  htim3.Instance = TIM3;
  htim3.Init.Prescaler = 7199;
  htim3.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim3.Init.Period = 65535;
  htim3.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim3.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim3) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim3, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim3, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM3_Init 2 */

  /* USER CODE END TIM3_Init 2 */

}

/**
  * @brief USART1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART1_UART_Init(void)
{

  /* USER CODE BEGIN USART1_Init 0 */

  /* USER CODE END USART1_Init 0 */

  /* USER CODE BEGIN USART1_Init 1 */

  /* USER CODE END USART1_Init 1 */
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 115200;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART1_Init 2 */

  /* USER CODE END USART1_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(LLCC68_NSS_GPIO_Port, LLCC68_NSS_Pin, GPIO_PIN_SET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(LLCC68_RST_GPIO_Port, LLCC68_RST_Pin, GPIO_PIN_SET);

  /*Configure GPIO pin : LLCC68_BUSY_Pin */
  GPIO_InitStruct.Pin = LLCC68_BUSY_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(LLCC68_BUSY_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : LLCC68_NSS_Pin */
  GPIO_InitStruct.Pin = LLCC68_NSS_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(LLCC68_NSS_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : LLCC68_DIO1_Pin */
  GPIO_InitStruct.Pin = LLCC68_DIO1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
  GPIO_InitStruct.Pull = GPIO_PULLDOWN;
  HAL_GPIO_Init(LLCC68_DIO1_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : LLCC68_RST_Pin */
  GPIO_InitStruct.Pin = LLCC68_RST_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(LLCC68_RST_GPIO_Port, &GPIO_InitStruct);

  /* EXTI interrupt init*/
  HAL_NVIC_SetPriority(EXTI1_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(EXTI1_IRQn);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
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
