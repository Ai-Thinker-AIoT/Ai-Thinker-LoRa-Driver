/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file         main.c
  * @brief        LoRa Ping-Pong 测试主程序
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
#include "main.h"       // 主头文件，包含STM32 HAL库相关定义
#include <stdio.h>      // 标准输入输出库，用于printf
#include <string.h>     // 字符串操作库，用于strncmp、memcpy等
#include "radio.h"      // LoRa无线驱动头文件
#include "sx1276.h"    // SX1276芯片专用头文件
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
SPI_HandleTypeDef hspi1;    // SPI1句柄，用于与SX1276通信

TIM_HandleTypeDef htim3;     // TIM3定时器句柄，用于LoRa超时计时

UART_HandleTypeDef huart1;  // USART1串口句柄，用于调试输出

/* USER CODE BEGIN PV */
 
// 状态枚举定义，用于标记LoRa的工作状态
typedef enum { LOWPOWER, RX, RX_TIMEOUT, RX_ERROR, TX, TX_TIMEOUT } States_t;

// 无线事件回调结构体，LoRa芯片会在不同事件发生时调用对应的函数
static RadioEvents_t RadioEvents;

// 全局状态变量，记录当前LoRa的工作状态
States_t State = LOWPOWER;
bool isMaster = false;  // 主从设备标志：一个设为true(主机)，一个设为false(从机)
int8_t RssiValue = 0;   // 接收信号强度指示值(RSSI)，单位dBm
int8_t SnrValue = 0;    // 信噪比(SNR)，单位dB
uint8_t Buffer[64];    // 接收/发送数据缓冲区，最大64字节
uint16_t BufferSize = 64; // 缓冲区大小

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);     // 系统时钟配置函数声明
static void MX_GPIO_Init(void);      // GPIO初始化函数声明
static void MX_SPI1_Init(void);      // SPI1初始化函数声明
static void MX_USART1_UART_Init(void); // USART1初始化函数声明
static void MX_TIM3_Init(void);   // TIM3初始化函数声明
/* USER CODE BEGIN PFP */

// 发送完成回调函数声明
void OnTxDone(void);
// 接收完成回调函数声明
void OnRxDone(uint8_t *payload, uint16_t size, int16_t rssi, int8_t snr);
// 发送超时回调函数声明
void OnTxTimeout(void);
// 接收超时回调函数声明
void OnRxTimeout(void);
// 接收错误回调函数声明
void OnRxError(void);

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

// 将printf重定向到串口输出，注意：在工程设置中需要勾选Use MicroLIB
int fputc(int ch, FILE *f)
{
    // 通过串口1发送一个字符，等待发送完成
    HAL_UART_Transmit(&huart1, (uint8_t *)&ch, 1, HAL_MAX_DELAY);
    // 返回发送的字符
    return ch;
}

/* USER CODE END 0 */

/**
  * @brief  主程序入口点
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* 复位所有外设，初始化Flash接口和系统滴答定时器 */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* 配置系统时钟 */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* 初始化所有配置的外设 */
  MX_GPIO_Init();       // 初始化GPIO引脚
  MX_SPI1_Init();       // 初始化SPI1
  MX_USART1_UART_Init(); // 初始化串口1
  MX_TIM3_Init();       // 初始化定时器3
/* USER CODE BEGIN 2 */

  // 串口输出初始化信息
  printf("LoRa Init...\r\n");

  // 1. 配置无线事件回调函数
  RadioEvents.TxDone = OnTxDone;      // 发送完成时调用OnTxDone
  RadioEvents.RxDone = OnRxDone;      // 接收完成时调用OnRxDone
  RadioEvents.TxTimeout = OnTxTimeout;    // 发送超时时调用OnTxTimeout
  RadioEvents.RxTimeout = OnRxTimeout;  // 接收超时时调用OnRxTimeout
  RadioEvents.RxError = OnRxError;    // 接收错误时调用OnRxError

  // 2. 初始化LoRa无线模块
  Radio.Init(&RadioEvents);

  // 3. 设置通信频率（470MHz）
  Radio.SetChannel(470000000);  // 频率设为470MHz

  // 4. 配置发送参数
  Radio.SetTxConfig(
      MODEM_LORA,       // 使用LoRa调制模式
      20,               // 发射功率20dBm（最大）
      0,
      0,                // 带宽0（0=125kHz）
      7,                // 扩频因子SF7
      1,                // 编码率1（1=4/5）
      8,                // 前导码长度8
      false,            // 不使用固定长度负载
      true,             // 启用CRC校验
      false,            // 不使用跳频
      0,
      false,            // IQ不反转
      3000              // 超时时间3000ms
  );

  // 5. 配置接收参数
  Radio.SetRxConfig(
      MODEM_LORA,       // 使用LoRa调制模式
      0,                // 带宽125kHz
      7,                // 扩频因子SF7
      1,                // 编码率4/5
      0,
      8,                // 前导码长度8
      5,                // 符号超时时间5
      false,            // 不使用固定长度
      0,
      true,             // 启用CRC校验
      false,            // 不使用跳频
      0,
      false,            // IQ不反转
      true              // 持续接收模式
  );

  // 串口输出初始化完成信息
  printf("LoRa OK!\r\n");
  // 打印当前设备角色
  if(isMaster) {
      printf("Master mode (send PING)\r\n");
  } else {
      printf("Slave mode (reply PONG)\r\n");
  }

  // 6. 开始接收模式，等待1000ms
  Radio.Rx(1000);

/* USER CODE END 2 */

  /* 无限循环 */
  /* USER CODE BEGIN WHILE */

  while(1)
  {
    /* USER CODE END WHILE */
    /* USER CODE BEGIN 3 */

    // 根据当前状态进行处理
    switch(State) {
      case RX:  // 接收到数据的情况
        // 打印接收到的信息，包括信号强度和信噪比
        printf("Received! RSSI:%d SNR:%d\r\n", RssiValue, SnrValue);

        // 如果是主机，判断接收到的是PING还是PONG，然后做出反应
        if(isMaster) {
          // 如果接收到的数据长度大于0
          if(BufferSize > 0) {
            // 如果接收到的是"PING"
            if(strncmp((char*)Buffer, "PING", 4) == 0) {
              // 有另一个主机存在，把自己切换为从机
              printf("Another master detected, switch to slave\r\n");
              isMaster = false;
              // 继续接收
              Radio.Rx(1000);
            }
            // 如果接收到的是"PONG"
            else if(strncmp((char*)Buffer, "PONG", 4) == 0) {
              // 收到PONG回复，延迟1秒后再发送PING
              printf("PONG received, send PING in 1s\r\n");
              // 准备PING数据
              Buffer[0] = 'P';
              Buffer[1] = 'I';
              Buffer[2] = 'N';
              Buffer[3] = 'G';
              // 延时1000ms
              HAL_Delay(1000);
              // 发送数据
              Radio.Send(Buffer, 4);
            }
          }
        }
        // 如果是从机
        else {
          // 如果接收到的是"PING"
          if(strncmp((char*)Buffer, "PING", 4) == 0) {
            // 准备回复PONG
            printf("PING received, reply PONG\r\n");
            Buffer[0] = 'P';
            Buffer[1] = 'O';
            Buffer[2] = 'N';
            Buffer[3] = 'G';
            // 延时10ms
            HAL_Delay(10);
            // 发送PONG回复
            Radio.Send(Buffer, 4);
          }
        }
        // 处理完成，回到低功耗状态
        State = LOWPOWER;
        break;

      case TX:  // 发送完成的情况
        printf("Sent OK!\r\n");
        // 发送完成后切换到接收模式
        Radio.Rx(1000);
        // 回到低功耗状态
        State = LOWPOWER;
        break;

      case RX_TIMEOUT:  // 接收超时的情况
      case RX_ERROR:   // 接收错误的情况
        printf("RX Timeout/Error!\r\n");
        // 如果是主机，超时后主动发送PING
        if(isMaster) {
          printf("Master send PING...\r\n");
          // 准备PING数据
          Buffer[0] = 'P';
          Buffer[1] = 'I';
          Buffer[2] = 'N';
          Buffer[3] = 'G';
          // 延时1000ms
          HAL_Delay(1000);
          // 发送数据
          Radio.Send(Buffer, 4);
        }
        // 如果是从机，继续接收
        else {
          Radio.Rx(1000);
        }
        // 回到低功耗状态
        State = LOWPOWER;
        break;

      case TX_TIMEOUT:  // 发送超时的情况
        printf("TX Timeout!\r\n");
        // 发送超时后切换到接收模式
        Radio.Rx(1000);
        // 回到低功耗状态
        State = LOWPOWER;
        break;

      case LOWPOWER:    // 低功耗状态
      default:          // 默认状态
        // 什么都不做，等待事件
        break;
    }

  }
  /* USER CODE END 3 */
}

/**
  * @brief 系统时钟配置函数
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};  // 振荡器配置结构体
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};  // 时钟配置结构体

  /** 根据RCC_OscInitTypeDef结构体中的参数初始化振荡器
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;  // 选择HSE外部晶振
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;                    // 开启HSE
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;  // HSE不分频
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;                   // 同时开启HSI内部时钟
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;                // 开启PLL锁相环
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;       // PLL时钟源选择HSE
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL4;                // PLL倍频系数x4（假设HSE=8MHz，则SYSCLK=32MHz）
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)       // 应用配置
  {
    Error_Handler();  // 如果配置失败，调用错误处理函数
  }

  /** 初始化CPU、AHB和APB总线时钟
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;  // 配置所有时钟
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;  // 系统时钟源选择PLL
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;     // AHB不分频
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;       // APB1不分频
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;       // APB2不分频

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_1) != HAL_OK)  // 应用时钟配置
  {
    Error_Handler();  // 如果配置失败，调用错误处理函数
  }
}

/**
  * @brief SPI1初始化函数
  * @param None
  * @retval None
  */
static void MX_SPI1_Init(void)
{

  /* USER CODE BEGIN SPI1_Init 0 */

  /* USER CODE END SPI1_Init 0 */

  /* USER CODE BEGIN SPI1_Init 1 */

  /* USER CODE END SPI1_Init 1 */
  /* SPI1参数配置 */
  hspi1.Instance = SPI1;                      // 选择SPI1
  hspi1.Init.Mode = SPI_MODE_MASTER;       // 设为主机模式
  hspi1.Init.Direction = SPI_DIRECTION_2LINES;  // 双线全双工模式
  hspi1.Init.DataSize = SPI_DATASIZE_8BIT;    // 数据宽度8位
  hspi1.Init.CLKPolarity = SPI_POLARITY_HIGH;  // 时钟极性：空闲时为高电平
  hspi1.Init.CLKPhase = SPI_PHASE_2EDGE;       // 时钟相位：第二个边沿采样
  hspi1.Init.NSS = SPI_NSS_SOFT;              // 软件控制NSS片选
  hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_32;  // 波特率预分频32
  hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;    // 高位先传输
  hspi1.Init.TIMode = SPI_TIMODE_DISABLE; // 禁用TI模式
  hspi1.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE; // 禁用CRC校验
  hspi1.Init.CRCPolynomial = 10;             // CRC多项式（禁用时无效）
  if (HAL_SPI_Init(&hspi1) != HAL_OK)         // 初始化SPI1
  {
    Error_Handler();  // 初始化失败调用错误处理
  }
  /* USER CODE BEGIN SPI1_Init 2 */

  /* USER CODE END SPI1_Init 2 */

}

/**
  * @brief TIM3初始化函数
  * @param None
  * @retval None
  */
static void MX_TIM3_Init(void)
{

  /* USER CODE BEGIN TIM3_Init 0 */

  /* USER CODE END TIM3_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};  // 定时器时钟配置
  TIM_MasterConfigTypeDef sMasterConfig = {0};      // 主模式配置

  /* USER CODE BEGIN TIM3_Init 1 */

  /* USER CODE END TIM3_Init 1 */
  htim3.Instance = TIM3;                      // 选择定时器3
  htim3.Init.Prescaler = 7199;              // 预分频值7199
  htim3.Init.CounterMode = TIM_COUNTERMODE_UP; // 向上计数模式
  htim3.Init.Period = 65535;                // 自动重装载值65535
  htim3.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1; // 时钟不分频
  htim3.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE; // 不预装载
  if (HAL_TIM_Base_Init(&htim3) != HAL_OK)    // 初始化定时器基础
  {
    Error_Handler();  // 初始化失败调用错误处理
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL; // 内部时钟源
  if (HAL_TIM_ConfigClockSource(&htim3, &sClockSourceConfig) != HAL_OK)  // 配置时钟源
  {
    Error_Handler();  // 配置失败调用错误处理
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET; // 主输出触发复位
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE; // 禁用主从模式
  if (HAL_TIMEx_MasterConfigSynchronization(&htim3, &sMasterConfig) != HAL_OK)  // 配置主模式
  {
    Error_Handler();  // 配置失败调用错误处理
  }
  /* USER CODE BEGIN TIM3_Init 2 */

  /* USER CODE END TIM3_Init 2 */

}

/**
  * @brief USART1初始化函数
  * @param None
  * @retval None
  */
static void MX_USART1_UART_Init(void)
{

  /* USER CODE BEGIN USART1_Init 0 */

  /* USER CODE END USART1_Init 0 */

  /* USER CODE BEGIN USART1_Init 1 */

  /* USER CODE END USART1_Init 1 */
  huart1.Instance = USART1;                    // 选择USART1
  huart1.Init.BaudRate = 115200;             // 波特率115200
  huart1.Init.WordLength = UART_WORDLENGTH_8B; // 数据位8位
  huart1.Init.StopBits = UART_STOPBITS_1;      // 停止位1位
  huart1.Init.Parity = UART_PARITY_NONE;       // 无校验位
  huart1.Init.Mode = UART_MODE_TX_RX;           // 收发模式
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;  // 无硬件流控
  huart1.Init.OverSampling = UART_OVERSAMPLING_16; // 16倍过采样
  if (HAL_UART_Init(&huart1) != HAL_OK)         // 初始化USART1
  {
    Error_Handler();  // 初始化失败调用错误处理
  }
  /* USER CODE BEGIN USART1_Init 2 */

  /* USER CODE END USART1_Init 2 */

}

/**
  * @brief GPIO初始化函数
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};  // GPIO配置结构体
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* 使能GPIO端口时钟 */
  __HAL_RCC_GPIOD_CLK_ENABLE();  // 使能GPIOD时钟
  __HAL_RCC_GPIOA_CLK_ENABLE();  // 使能GPIOA时钟
  __HAL_RCC_GPIOB_CLK_ENABLE();  // 使能GPIOB时钟

  /* 配置SX1278_NSS引脚输出电平 */
  HAL_GPIO_WritePin(SX1278_NSS_GPIO_Port, SX1278_NSS_Pin, GPIO_PIN_SET);  // 默认高电平（不选中）

  /* 配置SX1278_RST引脚输出电平 */
  HAL_GPIO_WritePin(SX1278_RST_GPIO_Port, SX1278_RST_Pin, GPIO_PIN_SET);  // 默认高电平（不复位）

  /* 配置SX1278_NSS引脚 */
  GPIO_InitStruct.Pin = SX1278_NSS_Pin;      // 选择NSS引脚
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP; // 推挽输出模式
  GPIO_InitStruct.Pull = GPIO_PULLUP;        // 上拉
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH; // 高速
  HAL_GPIO_Init(SX1278_NSS_GPIO_Port, &GPIO_InitStruct); // 初始化

  /* 配置SX1278_DIO0和SX1278_DIO1引脚 */
  GPIO_InitStruct.Pin = SX1278_DIO0_Pin|SX1278_DIO1_Pin; // 选择DIO0和DIO1
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING; // 上升沿触发中断
  GPIO_InitStruct.Pull = GPIO_PULLDOWN;      // 下拉
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);    // 初始化

  /* 配置SX1278_RST引脚 */
  GPIO_InitStruct.Pin = SX1278_RST_Pin;       // 选择RST引脚
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP; // 推挽输出模式
  GPIO_InitStruct.Pull = GPIO_PULLUP;          // 上拉
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH; // 高速
  HAL_GPIO_Init(SX1278_RST_GPIO_Port, &GPIO_InitStruct); // 初始化

  /* EXTI中断初始化 */
  HAL_NVIC_SetPriority(EXTI0_IRQn, 0, 0);   // 设置EXTI0（DIO0）中断优先级
  HAL_NVIC_EnableIRQ(EXTI0_IRQn);            // 使能EXTI0中断

  HAL_NVIC_SetPriority(EXTI1_IRQn, 0, 0);   // 设置EXTI1（DIO1）中断优先级
  HAL_NVIC_EnableIRQ(EXTI1_IRQn);            // 使能EXTI1中断

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

// 发送完成回调函数，LoRa发送完成后自动调用
void OnTxDone(void) {
  Radio.Sleep();  // LoRa进入睡眠模式
  State = TX;       // 更新状态为发送完成
}

// 接收完成回调函数，LoRa接收到数据后自动调用
void OnRxDone(uint8_t *payload, uint16_t size, int16_t rssi, int8_t snr) {
  Radio.Sleep();                        // LoRa进入睡眠模式
  BufferSize = size;                  // 保存接收到的数据长度
  // 复制接收到的数据到缓冲区，防止溢出
  memcpy(Buffer, payload, size > 64 ? 64 : size);
  RssiValue = rssi;                  // 保存信号强度
  SnrValue = snr;                    // 保存信噪比
  State = RX;                         // 更新状态为接收完成
}

// 发送超时回调函数
void OnTxTimeout(void) {
  Radio.Sleep();  // LoRa进入睡眠模式
  State = TX_TIMEOUT;  // 更新状态为发送超时
}

// 接收超时回调函数
void OnRxTimeout(void) {
  Radio.Sleep();  // LoRa进入睡眠模式
  State = RX_TIMEOUT;  // 更新状态为接收超时
}

// 接收错误回调函数
void OnRxError(void) {
  Radio.Sleep();  // LoRa进入睡眠模式
  State = RX_ERROR;  // 更新状态为接收错误
}

// 定时器中断回调函数
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim) {
  // 判断是否是TIM3触发的中断
  if(htim->Instance == TIM3) {
    // 用户代码：定时器超时调用LoRa超时处理函数
    SX1276OnTimeoutIrq();
  }
}

/* USER CODE END 4 */

/**
  * @brief  错误发生时执行此函数
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* 用户可以添加自己的实现来报告HAL错误返回状态 */
  __disable_irq();  // 关闭所有中断
  while(1)  // 死循环，等待复位
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef USE_FULL_ASSERT
/**
  * @brief  报告发生assert_param错误的源文件名和行号
  * @param  file: 指向源文件名的指针
  * @param  line: assert_param错误行号
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* 用户可以添加自己的实现来报告文件名和行号，
     例如：printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
