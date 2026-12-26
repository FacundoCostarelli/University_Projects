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
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "queue.h"
#include "semphr.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
typedef struct
{
	uint32_t Tiempo_Encendido;		// xxxx en ms
	uint32_t Tiempo_Apagado;		// yyyy en ms
} Tiempos_LED_t;
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define TAM_BUFFER_RX	25		// tamaño del buffer de recepción (pedido por la consigna)
#define TAM_COLA_RX		32		// cantidad de bytes que puede acumular la cola
#define FIN_MENSAJE		'\r'	// Carriage Return (0x0D): fin de mensaje
#define LARGO_TRAMA		20		// "LEDE xxxx LEDA yyyy\r" = 19 caracteres + \r
#define POS_XXXX		5		// posición del primer dígito de xxxx en la trama
#define POS_YYYY		15		// posición del primer dígito de yyyy en la trama
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
UART_HandleTypeDef huart2;
DMA_HandleTypeDef hdma_usart2_rx;

osThreadId defaultTaskHandle;
/* USER CODE BEGIN PV */
QueueHandle_t Cola_Rx;						// bytes recibidos: interrupción -> Task_Recepcion
SemaphoreHandle_t Semaforo_Trama;			// "hay una trama completa en Buffer_Rx"
SemaphoreHandle_t Semaforo_Buffer_Libre;	// "ya se procesó la trama, se puede reusar el buffer"
QueueHandle_t Cola_LED;						// tiempos ON/OFF: Task_Procesamiento -> Task_LED

uint8_t Dato_Rx_DMA;					// acá el DMA deja cada byte que llega
uint8_t Buffer_Rx [TAM_BUFFER_RX];		// trama recibida
uint32_t Largo_Trama = 0;				// cantidad de bytes guardados en Buffer_Rx (incluye el \r)
uint32_t Trama_Desbordada = 0;			// 1 si llegaron más de 25 bytes antes del \r

// Plantilla de la trama válida: '#' = cualquier dígito '0'..'9', el resto tiene que coincidir exacto
const uint8_t Formato_Trama [] = "LEDE #### LEDA ####\r";
const uint8_t Mensaje_Error [] = "ERROR\r";		// respuesta ante una trama inválida
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_DMA_Init(void);
static void MX_USART2_UART_Init(void);
void StartDefaultTask(void const * argument);

/* USER CODE BEGIN PFP */
void Task_Recepcion (void * pvParameters);
void Task_Procesamiento (void * pvParameters);
void Task_LED (void * pvParameters);
uint32_t Validar_Trama (void);
void Transmitir_UART (const uint8_t * Datos, uint32_t Cantidad);
uint32_t ASCII_a_Numero (const uint8_t * Texto);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
void HAL_UART_RxCpltCallback (UART_HandleTypeDef *huart)
{
	BaseType_t xHigherPriorityTaskWoken = pdFALSE;

	if ( huart->Instance == USART2 )
	{
		// Se manda el byte recibido a la cola (versión para interrupciones)
		xQueueSendFromISR( Cola_Rx, &Dato_Rx_DMA, &xHigherPriorityTaskWoken );
	}

	// Si se despertó una tarea más prioritaria, se cambia de tarea al salir de la interrupción
	portYIELD_FROM_ISR( xHigherPriorityTaskWoken );
}

void Task_Recepcion (void * pvParameters)
{
	uint8_t Dato;

	// Se arranca la recepción acá y no en USER CODE 2: en este punto la cola ya existe.
	// DMA circular de 1 byte: el callback salta con cada byte que llega.
	HAL_UART_Receive_DMA( &huart2, &Dato_Rx_DMA, 1 );

	while (1)
	{
		// Espera bloqueada (sin usar CPU) hasta que llegue un byte a la cola
		xQueueReceive( Cola_Rx, &Dato, portMAX_DELAY );

		if ( Largo_Trama < TAM_BUFFER_RX )		// ¿queda lugar en el buffer?
		{
			Buffer_Rx [Largo_Trama] = Dato;	// sí: se guarda
			Largo_Trama ++;
		}
		else
			Trama_Desbordada = 1;				// no: se descarta y se marca el desborde

		if ( Dato == FIN_MENSAJE )				// llegó el \r: el mensaje terminó
		{
			xSemaphoreGive( Semaforo_Trama );						// aviso a Task_Procesamiento
			xSemaphoreTake( Semaforo_Buffer_Libre, portMAX_DELAY );	// espero que termine de usar el buffer

			Largo_Trama = 0;					// buffer vacío para el próximo mensaje
			Trama_Desbordada = 0;
		}
	}
}

uint32_t Validar_Trama (void)
{
	uint32_t i;

	if ( Trama_Desbordada == 1 )			// llegaron más de 25 bytes: inválida
		return 0;

	if ( Largo_Trama != LARGO_TRAMA )		// tiene que medir exactamente 20 bytes (con el \r)
		return 0;

	for ( i = 0; i < LARGO_TRAMA; i ++ )	// se compara posición por posición con la plantilla
	{
		if ( Formato_Trama [i] == '#' )		// en esta posición va un número
		{
			if ( Buffer_Rx [i] < '0' || Buffer_Rx [i] > '9' )
				return 0;
		}
		else if ( Buffer_Rx [i] != Formato_Trama [i] )	// letra, espacio o \r: tiene que ser igual
			return 0;
	}

	return 1;								// pasó todos los controles: trama válida
}

uint32_t ASCII_a_Numero (const uint8_t * Texto)
{
	uint32_t i;
	uint32_t Valor = 0;

	// Convierte 4 caracteres ASCII en número. Ej: "0750" -> 0*1000 + 7*100 + 5*10 + 0*1 = 750
	for ( i = 0; i < 4; i ++ )
		Valor = Valor * 10 + ( Texto [i] - '0' );	// '7' - '0' = 0x37 - 0x30 = 7

	return Valor;
}

void Task_Procesamiento (void * pvParameters)
{
	Tiempos_LED_t Tiempos;

	while (1)
	{
		// Espera bloqueada hasta que haya una trama completa
		xSemaphoreTake( Semaforo_Trama, portMAX_DELAY );

		if ( Validar_Trama() == 1 )
		{
			// Recién con la trama validada se extraen los tiempos y se cambia el LED
			Tiempos.Tiempo_Encendido = ASCII_a_Numero( &Buffer_Rx [POS_XXXX] );
			Tiempos.Tiempo_Apagado   = ASCII_a_Numero( &Buffer_Rx [POS_YYYY] );
			xQueueOverwrite( Cola_LED, &Tiempos );	// cola de 1 lugar: siempre queda el último comando

			Transmitir_UART( Buffer_Rx, Largo_Trama );						// válida: eco del mensaje
		}
		else
			Transmitir_UART( Mensaje_Error, sizeof(Mensaje_Error) - 1 );	// inválida: "ERROR\r" (sin el '\0')

		// Se libera el buffer para que Task_Recepcion arme el próximo mensaje
		xSemaphoreGive( Semaforo_Buffer_Libre );
	}
}

void Transmitir_UART (const uint8_t * Datos, uint32_t Cantidad)
{
	uint32_t i;

	// Byte a byte y sin DMA: una llamada a HAL_UART_Transmit por cada carácter
	for ( i = 0; i < Cantidad; i ++ )
		HAL_UART_Transmit( &huart2, (uint8_t *) &Datos [i], 1, HAL_MAX_DELAY );
}

void Task_LED (void * pvParameters)
{
	Tiempos_LED_t Tiempos;

	// Hasta recibir el primer comando válido, el LED queda apagado
	HAL_GPIO_WritePin( LD2_GPIO_Port, LD2_Pin, GPIO_PIN_RESET );
	xQueueReceive( Cola_LED, &Tiempos, portMAX_DELAY );

	while (1)
	{
		if ( Tiempos.Tiempo_Encendido == 0 && Tiempos.Tiempo_Apagado == 0 )
		{
			// "LEDE 0000 LEDA 0000": no hay ciclo posible, LED apagado hasta un nuevo comando
			HAL_GPIO_WritePin( LD2_GPIO_Port, LD2_Pin, GPIO_PIN_RESET );
			xQueueReceive( Cola_LED, &Tiempos, portMAX_DELAY );
		}
		else
		{
			// Fase ENCENDIDO: se espera en la cola con timeout = tiempo encendido.
			// pdPASS = llegó un comando nuevo antes de tiempo (Tiempos ya quedó actualizado).
			HAL_GPIO_WritePin( LD2_GPIO_Port, LD2_Pin, GPIO_PIN_SET );

			if ( xQueueReceive( Cola_LED, &Tiempos, pdMS_TO_TICKS( Tiempos.Tiempo_Encendido ) ) != pdPASS )
			{
				// No llegó nada: venció el tiempo encendido -> fase APAGADO, misma idea.
				// Si en esta espera llega un comando, Tiempos se actualiza y el while arranca de nuevo.
				HAL_GPIO_WritePin( LD2_GPIO_Port, LD2_Pin, GPIO_PIN_RESET );
				xQueueReceive( Cola_LED, &Tiempos, pdMS_TO_TICKS( Tiempos.Tiempo_Apagado ) );
			}
		}
	}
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

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_USART2_UART_Init();
  /* USER CODE BEGIN 2 */

  /* USER CODE END 2 */

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  Semaforo_Trama = xSemaphoreCreateBinary();
  Semaforo_Buffer_Libre = xSemaphoreCreateBinary();
  xSemaphoreTake( Semaforo_Trama, 0 );			// arrancan "vacíos", igual que en el ejemplo del profe
  xSemaphoreTake( Semaforo_Buffer_Libre, 0 );
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* USER CODE BEGIN RTOS_QUEUES */
  Cola_Rx = xQueueCreate( TAM_COLA_RX, sizeof(uint8_t) );	// 32 lugares de 1 byte
  Cola_LED = xQueueCreate( 1, sizeof(Tiempos_LED_t) );		// 1 lugar (necesario para xQueueOverwrite)
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* definition and creation of defaultTask */
  osThreadDef(defaultTask, StartDefaultTask, osPriorityNormal, 0, 128);
  defaultTaskHandle = osThreadCreate(osThread(defaultTask), NULL);

  /* USER CODE BEGIN RTOS_THREADS */
  xTaskCreate( Task_Recepcion, "Recepcion", configMINIMAL_STACK_SIZE, NULL, tskIDLE_PRIORITY + 2, NULL );
  xTaskCreate( Task_Procesamiento, "Procesamiento", configMINIMAL_STACK_SIZE, NULL, tskIDLE_PRIORITY + 1, NULL );
  xTaskCreate( Task_LED, "LED", configMINIMAL_STACK_SIZE, NULL, tskIDLE_PRIORITY + 2, NULL );
  vTaskStartScheduler();
  /* USER CODE END RTOS_THREADS */

  /* Start scheduler */
  osKernelStart();

  /* We should never get here as control is now taken by the scheduler */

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
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE3);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 16;
  RCC_OscInitStruct.PLL.PLLN = 336;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV4;
  RCC_OscInitStruct.PLL.PLLQ = 2;
  RCC_OscInitStruct.PLL.PLLR = 2;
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
  huart2.Init.BaudRate = 9600;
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
  * Enable DMA controller clock
  */
static void MX_DMA_Init(void)
{

  /* DMA controller clock enable */
  __HAL_RCC_DMA1_CLK_ENABLE();

  /* DMA interrupt init */
  /* DMA1_Stream5_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Stream5_IRQn, 5, 0);
  HAL_NVIC_EnableIRQ(DMA1_Stream5_IRQn);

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
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(LD2_GPIO_Port, LD2_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin : B1_Pin */
  GPIO_InitStruct.Pin = B1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(B1_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : LD2_Pin */
  GPIO_InitStruct.Pin = LD2_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(LD2_GPIO_Port, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/* USER CODE BEGIN Header_StartDefaultTask */
/**
  * @brief  Function implementing the defaultTask thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_StartDefaultTask */
void StartDefaultTask(void const * argument)
{
  /* USER CODE BEGIN 5 */
	 /* Infinite loop */
	  for(;;)
	  {
	    osDelay(1);		// sin uso: el LED ahora lo maneja Task_LED
	  }
  /* USER CODE END 5 */
}

/**
  * @brief  Period elapsed callback in non blocking mode
  * @note   This function is called  when TIM1 interrupt took place, inside
  * HAL_TIM_IRQHandler(). It makes a direct call to HAL_IncTick() to increment
  * a global variable "uwTick" used as application time base.
  * @param  htim : TIM handle
  * @retval None
  */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  /* USER CODE BEGIN Callback 0 */

  /* USER CODE END Callback 0 */
  if (htim->Instance == TIM1)
  {
    HAL_IncTick();
  }
  /* USER CODE BEGIN Callback 1 */

  /* USER CODE END Callback 1 */
}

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
