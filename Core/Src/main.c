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

#include "main.h"
#include "uart.h"
#include <stdint.h>
#include "os.h"

UART_HandleTypeDef huart2;
void SystemClock_Config(void);
my_uartconfig config;

#define THREAD_STACK_WORDS 256U

static uint32_t stack1[THREAD_STACK_WORDS];
static uint32_t stack2[THREAD_STACK_WORDS];
static uint32_t stack3[THREAD_STACK_WORDS];

uint32_t test = 0;

uint8_t mutex_emulator = 1;

// Task A: reads mutex_emulator → it's 1 (free)
//                                     ← PendSV fires, Task B runs
//                                     Task B: reads mutex_emulator → it's 1 (free)
//                                     Task B: sets mutex_emulator = 0
//                                     Task B: returns 0 (got the mutex)
// Task A resumes
// Task A: sets mutex_emulator = 0   ← already 0, but A doesn't know that
// Task A: returns 0 (got the mutex) ← BOTH tasks think they own it

int mutex_take()
{
  int status = -1;
  __disable_irq(); // Prevent context switch during the check
  if (mutex_emulator)
  {
    mutex_emulator = 0;
    status = 0;
  }
  __enable_irq();
  return status;
}

void mutex_give()
{
  __disable_irq();
  if (mutex_emulator == 0)
  {
    mutex_emulator = 1;
  }
  __enable_irq();
}

void thread1()
{
  while (1)
  {
    if (mutex_take() == 0)
    {
      UART_TRANSMIT(&config, "Thread1 running\r\n");
      mutex_give();
    }
    os_delay(200);
  }
}
void thread2()
{
  while (1)
  {
    if (mutex_take() == 0)
    {
      UART_TRANSMIT(&config, "Thread2 running\r\n");
      mutex_give();
    }
    os_delay(200);
  }
}
void thread3()
{
  while (1)
  {
    if (mutex_take() == 0)
    {
      UART_TRANSMIT(&config, "Thread3 running\r\n");
      mutex_give();
    }
    os_delay(200);
  }
}

int main(void)
{
  HAL_Init();
  SystemClock_Config();
  config.instance = USART2;
  config.baudrate = 115200;
  UART_CONFIG(&config, 0);
  UART_TRANSMIT(&config, "Thread demo\r\n");
  create_task(thread1, stack1, THREAD_STACK_WORDS);
  create_task(thread2, stack2, THREAD_STACK_WORDS);
  create_task(thread3, stack3, THREAD_STACK_WORDS);
  os_start_scheduler();

  while (1)
  {
  }
}

void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
   * in the RCC_OscInitTypeDef structure.
   */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI48;
  RCC_OscInitStruct.HSI48State = RCC_HSI48_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
   */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_PCLK1;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI48;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_1) != HAL_OK)
  {
    Error_Handler();
  }
  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_USART2;
  PeriphClkInit.Usart2ClockSelection = RCC_USART2CLKSOURCE_PCLK1;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
  {
    Error_Handler();
  }
}

void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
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
