/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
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
#include "spi.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "AT24C02.h"
#include "Bootloder.h"
#include "stm32f4xx_ll_gpio.h"
#include "Debug.h"
#include "DWT_delay.h"
#include "Flash.h"
#include "Ymodem.h"
#include "W24Q64xxx_driver.h"
#include "elog.h"
#include "stdint.h"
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

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
// sfud_flash* W24Q64_Handle = NULL;
// 外部Flash句柄（在Flash.c中定义）
extern BSP_W24Q64xx_Handle_t W24Q64xx_Handle;
#ifdef LOG_TAG
#undef LOG_TAG
#define LOG_TAG "main"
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
  EEPROM_Init();
  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_SPI1_Init();
  MX_USART1_UART_Init();
  /* USER CODE BEGIN 2 */
  DWT_Delay_Init();
  user_debug_init();
  
  // ==================== Flash初始化与Ymodem接收流程 ====================
  log_i("============ Flash & Ymodem Test Start ============");
  
  // 1. Flash初始化
  log_i("Step 1: Initializing Flash...");
  uint8_t flash_ret = Flash_init();
  if (flash_ret != FLASH_OK) {
    log_e("Flash initialization failed! Error code: %d", flash_ret);
    Error_Handler();
  }
  log_i("Flash initialization SUCCESS");
  
  // 2. 擦除Flash区域（从0x000000开始擦除128KB空间，即4个32KB块）
  log_i("Step 2: Erasing Flash region...");
  uint32_t erase_start_addr = 0x000000;  // 起始地址
  uint32_t erase_size = 128 * 1024;      // 擦除128KB（4个32KB块）
  
  // 擦除4个连续的32KB块
  for (uint32_t i = 0; i < 4; i++) {
    uint32_t block_addr = erase_start_addr + (i * 0x8000);  // 32KB = 0x8000
    log_i("Erasing 32KB block at address: 0x%06lX", block_addr);
    flash_status_t erase_ret = W25Qx_Erase_32KBlock(W24Q64xx_Handle, block_addr);
    if (erase_ret != FLASH_OK) {
      log_e("Flash erase failed at 0x%06lX! Error code: %d", block_addr, erase_ret);
      Error_Handler();
    }
  }
  log_i("Flash erase SUCCESS - Total erased: %lu bytes", erase_size);
  
  // 3. 设置Flash读写位置（Ymodem内部会从FLASH_START_ADDR开始写入）
  log_i("Step 3: Flash write position set to: 0x%06X", FLASH_START_ADDR);
  log_i("Ready to receive data via Ymodem protocol...");
  
  // 4. 进入Ymodem接收状态
  log_i("Step 4: Starting Ymodem receive...");
  log_w("Please send file via Ymodem protocol now!");
  
  int32_t received_size = Ymodem_Receive(erase_size);
  
  // 5. 打印接收结果
  log_i("============ Ymodem Receive Complete ============");
  if (received_size > 0) {
    log_i("SUCCESS! Received %ld bytes (%.2f KB)", 
          received_size, (float)received_size / 1024.0f);
    log_i("Data written to Flash address: 0x%06X - 0x%06lX", 
          FLASH_START_ADDR, FLASH_START_ADDR + received_size - 1);
  } else {
    // 错误码处理（参考Ymodem.h中的YmodemResult_t枚举）
    log_e("Ymodem receive FAILED! Error code: %ld", received_size);
    switch (received_size) {
      case -1:  // YMODEM_ERROR_TIMEOUT
        log_e("Error: Timeout or reception error");
        break;
      case -2:  // YMODEM_ERROR_FLASH_ERASE_FAILED
        log_e("Error: Flash erase failed");
        break;
      case -3:  // YMODEM_USER_ABORT
        log_e("Error: User aborted transmission");
        break;
      case -4:  // YMODEM_ERROR_FLASH_WRITE_FAILED
        log_e("Error: Flash write failed");
        break;
      case -5:  // YMODEM_ERROR_FILE_TOO_LARGE
        log_e("Error: File size exceeds erased space");
        break;
      case -6:  // YMODEM_ERROR_SENDER_ABORT
        log_e("Error: Sender aborted transmission");
        break;
      case -7:  // YMODEM_ERROR_FILE_SIZE_EXCEEDS_FLASH
        log_e("Error: File size exceeds total Flash capacity");
        break;
      case -8:  // YMODEM_ERROR_CRC
        log_e("Error: CRC check failed");
        break;
      case 0:
        log_w("No data received or transmission cancelled");
        break;
      default:
        log_e("Unknown error code");
        break;
    }
  }
  log_i("====================================================\n");
  
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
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

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 12;
  RCC_OscInitStruct.PLL.PLLN = 96;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 4;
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

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_3) != HAL_OK)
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
