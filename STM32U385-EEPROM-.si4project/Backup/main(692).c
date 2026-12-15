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
#include "crc.h"
#include "usart.h"
#include "usb.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "FlashEPROM.h"
#include <string.h>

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
  MX_LPUART1_UART_Init();
  MX_USART1_UART_Init();
  MX_USB_PCD_Init();
  MX_CRC_Init();
  /* USER CODE BEGIN 2 */

  printf("stm32u385 flash test \r\n");

  // Make data union
  union
  {
	  uint32_t data[3];
	  struct
	  {
		  uint16_t val_1;
		  uint16_t val_2;
		  uint32_t val_3;
		  float val_4;
	  };
  }EEPROM;
  memset(&EEPROM, 0, sizeof(EEPROM));

  // make FlashEEPROM structure
  FLASH_EEPROM_h flash_h;
  // Init FlashEEPROM at Bank 1 top pages 123..127 (0x0807B000..0x0807FFFF, away from firmware in sectors 0..5)
  FlashEEPROM_init(&flash_h, 123, 5, (uint32_t *)EEPROM.data, sizeof(EEPROM.data), CRC_CONTROL_ACTIVE);
  // Read data from flash
  uint32_t status = read_data_from_FlashEEPROM(&flash_h);
  if(status == 0 || status == 1)
  {
    printf("EEPROM.val_1 = %d\r\n",EEPROM.val_1);
    printf("EEPROM.val_2 = %d\r\n",EEPROM.val_2);
    printf("EEPROM.val_3 = %lu\r\n",(unsigned long)EEPROM.val_3);
    printf("EEPROM.val_4 = %f\r\n",EEPROM.val_4);

	//printf("flash_h.START_SECTOR		  = %d\r\n",flash_h.START_SECTOR);
	//printf("flash_h.SECTORS_AMOUNT		  = %d\r\n",flash_h.SECTORS_AMOUNT);
	//printf("flash_h.CRC_control_flag	  = %d\r\n",flash_h.CRC_control_flag);
	printf("flash_h._last_seq 		= %d\r\n",flash_h._last_seq);
	printf("flash_h._start_addr			= 0x%08x\r\n",flash_h._start_addr);
	printf("flash_h._start_addr_2nd_page	= 0x%08x\r\n",flash_h._start_addr_2nd_page);
	printf("flash_h.data_regs_size		= %d\r\n",flash_h.data_regs_size);
	printf("flash_h._end_addr 			= 0x%08x\r\n",flash_h._end_addr);
	printf("flash_h._last_valid_add		= 0x%08x\r\n",flash_h._last_valid_addr);
	printf("flash_h._res_addr 			= 0x%08x\r\n",flash_h._res_addr);
	//printf("flash_h._write_width		  = %d\r\n",flash_h._write_width);
	//printf("flash_h._payload_aligned_size = %d\r\n",flash_h._payload_aligned_size);
	//printf("flash_h._record_size		  = %d\r\n",flash_h._record_size);
	//printf("flash_h._sector_size		  = %d\r\n",flash_h._sector_size);




	
  }
  else
  {
    memset(&EEPROM, 0, sizeof(EEPROM));
    printf("EEPROM flash blank, initialized defaults\r\n");
  }


  uint32_t i = 0;

  
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
		
	if (i % 1 == 0)
	{
		// Change data every 10 cycle (about 2 sec)
		EEPROM.val_1 += 1;
		EEPROM.val_2 += 2;
		EEPROM.val_3 += 3;
		EEPROM.val_4 += 0.55;
    }

	write_to_FlashEEPROM_if_new_data(&flash_h);		// write if any data has changed
	// write_to_FlashEEPROM(&flash_h); 				// Forced writing of data without checking for new values ​​(if required for some reason)*
	HAL_Delay(1000);
	i++;
	printf("EEPROM.val_1 = %d\r\n",EEPROM.val_1);
	printf("EEPROM.val_2 = %d\r\n",EEPROM.val_2);
	printf("EEPROM.val_3 = %d\r\n",EEPROM.val_3);
	printf("EEPROM.val_4 = %f\r\n",EEPROM.val_4);

	//printf("flash_h.START_SECTOR          = %d\r\n",flash_h.START_SECTOR);
	//printf("flash_h.SECTORS_AMOUNT        = %d\r\n",flash_h.SECTORS_AMOUNT);
	//printf("flash_h.CRC_control_flag      = %d\r\n",flash_h.CRC_control_flag);
	printf("flash_h._last_seq	      = %d\r\n",flash_h._last_seq);
	printf("flash_h._start_addr           = 0x%08x\r\n",flash_h._start_addr);
	printf("flash_h._start_addr_2nd_page  = 0x%08x\r\n",flash_h._start_addr_2nd_page);
	printf("flash_h.data_regs_size        = %d\r\n",flash_h.data_regs_size);
	printf("flash_h._end_addr             = 0x%08x\r\n",flash_h._end_addr);
	printf("flash_h._last_valid_add       = 0x%08x\r\n",flash_h._last_valid_addr);
	printf("flash_h._res_addr             = 0x%08x\r\n",flash_h._res_addr);
	//printf("flash_h._write_width          = %d\r\n",flash_h._write_width);
	//printf("flash_h._payload_aligned_size = %d\r\n",flash_h._payload_aligned_size);
	//printf("flash_h._record_size          = %d\r\n",flash_h._record_size);
	//printf("flash_h._sector_size          = %d\r\n",flash_h._sector_size);
	
	
	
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

  /** Configure the System Power Supply
  */
  if (HAL_PWREx_ConfigSupply(PWR_SMPS_SUPPLY) != HAL_OK)
  {
    Error_Handler();
  }

  /** Enable Epod Booster
  */
  if (HAL_RCCEx_EpodBoosterClkConfig(RCC_EPODBOOSTER_SOURCE_MSIS, RCC_EPODBOOSTER_DIV1) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_PWREx_EnableEpodBooster() != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure the main internal regulator output voltage
  */
  if (HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Set Flash latency before increasing MSIS
  */
  __HAL_FLASH_SET_LATENCY(FLASH_LATENCY_2);

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_MSIS;
  RCC_OscInitStruct.MSISState = RCC_MSI_ON;
  RCC_OscInitStruct.MSISSource = RCC_MSI_RC0;
  RCC_OscInitStruct.MSISDiv = RCC_MSI_DIV1;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2
                              |RCC_CLOCKTYPE_PCLK3;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_MSIS;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB3CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @param None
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
