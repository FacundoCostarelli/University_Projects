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
/* ESP
 * Intérprete de comandos por UART (9600 8N1) con FreeRTOS.
 * Comando: "LEDE xxxx LEDA yyyy" + Enter (\r). xxxx = ms encendido, yyyy = ms apagado.
 * Si es válido devuelve el mismo texto; si no, responde "ERROR" y el LED no cambia.
 * Interrupción DMA -> Cola_Rx -> Task_Recepcion -> Task_Procesamiento -> Cola_LED -> Task_LED
 */
/* ENG
 * UART command interpreter (9600 8N1) with FreeRTOS.
 * Command: "LEDE xxxx LEDA yyyy" + Enter (\r). xxxx = ms on, yyyy = ms off.
 * If valid, it returns the same text; if not, it replies "ERROR" and the LED does not change.
 * DMA interrupt -> Cola_Rx -> Task_Recepcion -> Task_Procesamiento -> Cola_LED -> Task_LED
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
	uint32_t Tiempo_Encendido;		//ESP: xxxx en ms //ENG: xxxx in ms
	uint32_t Tiempo_Apagado;		//ESP: yyyy en ms //ENG: yyyy in ms
} Tiempos_LED_t;
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define TAM_BUFFER_RX	25		//ESP: tamaño del buffer de recepción (pedido por la consigna) //ENG: reception buffer size (required by the assignment)
#define TAM_COLA_RX		32		//ESP: cantidad de bytes que puede acumular la cola //ENG: number of bytes the queue can hold
#define FIN_MENSAJE		'\r'	//ESP: Carriage Return (0x0D): fin de mensaje //ENG: end of message
#define LARGO_TRAMA		20		//ESP: "LEDE xxxx LEDA yyyy\r" = 19 caracteres + \r //ENG: 19 characters + \r
#define POS_XXXX		5		//ESP: posición del primer dígito de xxxx en la trama //ENG: position of the first digit of xxxx in the frame
#define POS_YYYY		15		//ESP: posición del primer dígito de yyyy en la trama //ENG: position of the first digit of yyyy in the frame
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
UART_HandleTypeDef huart2;
DMA_HandleTypeDef hdma_usart2_rx;

osThreadId defaultTaskHandle;
/* USER CODE BEGIN PV */
QueueHandle_t Cola_Rx;						//ESP: bytes recibidos: interrupción -> Task_Recepcion //ENG: received bytes: interrupt -> Task_Recepcion
SemaphoreHandle_t Semaforo_Trama;			//ESP: "hay una trama completa en Buffer_Rx" //ENG: "there is a complete frame in Buffer_Rx"
SemaphoreHandle_t Semaforo_Buffer_Libre;	//ESP: "ya se procesó la trama, se puede reusar el buffer" //ENG: "the frame was processed, the buffer can be reused"
QueueHandle_t Cola_LED;						//ESP: tiempos ON/OFF: Task_Procesamiento -> Task_LED //ENG: ON/OFF times: Task_Procesamiento -> Task_LED

uint8_t Dato_Rx_DMA;					//ESP: acá el DMA deja cada byte que llega //ENG: the DMA leaves each incoming byte here
uint8_t Buffer_Rx [TAM_BUFFER_RX];		//ESP: trama recibida //ENG: received frame
uint32_t Largo_Trama = 0;				//ESP: cantidad de bytes guardados en Buffer_Rx (incluye el \r) //ENG: number of bytes stored in Buffer_Rx (including the \r)
uint32_t Trama_Desbordada = 0;			//ESP: 1 si llegaron más de 25 bytes antes del \r //ENG: 1 if more than 25 bytes arrived before the \r

//ESP: Plantilla de la trama válida: '#' = cualquier dígito '0'..'9', el resto tiene que coincidir exacto
//ENG: Template of a valid frame: '#' = any digit '0'..'9', everything else must match exactly
const uint8_t Formato_Trama [] = "LEDE #### LEDA ####\r";
const uint8_t Mensaje_Error [] = "ERROR\r";		//ESP: respuesta ante una trama inválida //ENG: reply to an invalid frame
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
//ESP: Interrupción: llegó un byte por la UART
//ENG: Interrupt: a byte arrived through the UART
void HAL_UART_RxCpltCallback (UART_HandleTypeDef *huart)
{
	BaseType_t xHigherPriorityTaskWoken = pdFALSE;

	if ( huart->Instance == USART2 )
	{
		//ESP: Se manda el byte recibido a la cola (versión para interrupciones)
		//ENG: Send the received byte to the queue (interrupt-safe version)
		xQueueSendFromISR( Cola_Rx, &Dato_Rx_DMA, &xHigherPriorityTaskWoken );
	}

	//ESP: Si se despertó una tarea más prioritaria, se cambia de tarea al salir de la interrupción
	//ENG: If a higher priority task was woken, switch to it when leaving the interrupt
	portYIELD_FROM_ISR( xHigherPriorityTaskWoken );
}

//ESP: Tarea que arma la trama byte a byte y avisa cuando llega el \r final
//ENG: Task that builds the frame byte by byte and notifies when the final \r arrives
void Task_Recepcion (void * pvParameters)
{
	uint8_t Dato;

	//ESP: Se arranca la recepción acá y no en USER CODE 2: en este punto la cola ya existe.
	// DMA circular de 1 byte: el callback salta con cada byte que llega.
	//ENG: Reception starts here and not in USER CODE 2: at this point the queue already exists.
	// 1-byte circular DMA: the callback fires with every incoming byte.
	HAL_UART_Receive_DMA( &huart2, &Dato_Rx_DMA, 1 );

	while (1)
	{
		//ESP: Espera bloqueada (sin usar CPU) hasta que llegue un byte a la cola
		//ENG: Blocked wait (no CPU use) until a byte arrives in the queue
		xQueueReceive( Cola_Rx, &Dato, portMAX_DELAY );

		if ( Largo_Trama < TAM_BUFFER_RX )		//ESP: ¿queda lugar en el buffer? //ENG: is there room left in the buffer?
		{
			Buffer_Rx [Largo_Trama] = Dato;	//ESP: sí: se guarda //ENG: yes: store it
			Largo_Trama ++;
		}
		else
			Trama_Desbordada = 1;				//ESP: no: se descarta y se marca el desborde //ENG: no: discard it and flag the overflow

		if ( Dato == FIN_MENSAJE )				//ESP: llegó el \r: el mensaje terminó //ENG: the \r arrived: end of message
		{
			xSemaphoreGive( Semaforo_Trama );						//ESP: aviso a Task_Procesamiento //ENG: notify Task_Procesamiento
			xSemaphoreTake( Semaforo_Buffer_Libre, portMAX_DELAY );	//ESP: espero que termine de usar el buffer //ENG: wait until it finishes using the buffer

			Largo_Trama = 0;					//ESP: buffer vacío para el próximo mensaje //ENG: empty buffer for the next message
			Trama_Desbordada = 0;
		}
	}
}

//ESP: Devuelve 1 si la trama recibida cumple el formato, 0 si no
//ENG: Returns 1 if the received frame matches the format, 0 otherwise
uint32_t Validar_Trama (void)
{
	uint32_t i;

	if ( Trama_Desbordada == 1 )			//ESP: llegaron más de 25 bytes: inválida //ENG: more than 25 bytes arrived: invalid
		return 0;

	if ( Largo_Trama != LARGO_TRAMA )		//ESP: tiene que medir exactamente 20 bytes (con el \r) //ENG: it must be exactly 20 bytes long (with the \r)
		return 0;

	for ( i = 0; i < LARGO_TRAMA; i ++ )	//ESP: se compara posición por posición con la plantilla //ENG: compare with the template, position by position
	{
		if ( Formato_Trama [i] == '#' )		//ESP: en esta posición va un número //ENG: a digit goes in this position
		{
			if ( Buffer_Rx [i] < '0' || Buffer_Rx [i] > '9' )
				return 0;
		}
		else if ( Buffer_Rx [i] != Formato_Trama [i] )	//ESP: letra, espacio o \r: tiene que ser igual //ENG: letter, space or \r: it must be the same
			return 0;
	}

	return 1;								//ESP: pasó todos los controles: trama válida //ENG: it passed every check: valid frame
}

//ESP: Pasa los 4 dígitos ASCII a un número entero
//ENG: Turns the 4 ASCII digits into an integer
uint32_t ASCII_a_Numero (const uint8_t * Texto)
{
	uint32_t i;
	uint32_t Valor = 0;

	//ESP: Convierte 4 caracteres ASCII en número. Ej: "0750" -> 0*1000 + 7*100 + 5*10 + 0*1 = 750
	//ENG: Converts 4 ASCII characters into a number. E.g. "0750" -> 0*1000 + 7*100 + 5*10 + 0*1 =
	// 750
	for ( i = 0; i < 4; i ++ )
		Valor = Valor * 10 + ( Texto [i] - '0' );	// '7' - '0' = 0x37 - 0x30 = 7

	return Valor;
}

//ESP: Tarea que valida la trama, responde por UART y envía los tiempos al LED
//ENG: Task that validates the frame, replies by UART and sends the times to the LED
void Task_Procesamiento (void * pvParameters)
{
	Tiempos_LED_t Tiempos;

	while (1)
	{
		//ESP: Espera bloqueada hasta que haya una trama completa
		//ENG: Blocked wait until there is a complete frame
		xSemaphoreTake( Semaforo_Trama, portMAX_DELAY );

		if ( Validar_Trama() == 1 )
		{
			//ESP: Recién con la trama validada se extraen los tiempos y se cambia el LED
			//ENG: Only after validating the frame are the times extracted and the LED changed
			Tiempos.Tiempo_Encendido = ASCII_a_Numero( &Buffer_Rx [POS_XXXX] );
			Tiempos.Tiempo_Apagado   = ASCII_a_Numero( &Buffer_Rx [POS_YYYY] );
			xQueueOverwrite( Cola_LED, &Tiempos );	//ESP: cola de 1 lugar: siempre queda el último comando //ENG: 1-slot queue: it always keeps the latest command

			Transmitir_UART( Buffer_Rx, Largo_Trama );						//ESP: válida: eco del mensaje //ENG: valid: echo the message
		}
		else
			Transmitir_UART( Mensaje_Error, sizeof(Mensaje_Error) - 1 );	//ESP: inválida: "ERROR\r" (sin el '\0') //ENG: invalid: "ERROR\r" (without the '\0')

		//ESP: Se libera el buffer para que Task_Recepcion arme el próximo mensaje
		//ENG: Release the buffer so that Task_Recepcion can build the next message
		xSemaphoreGive( Semaforo_Buffer_Libre );
	}
}

//ESP: Envía la respuesta a la PC
//ENG: Sends the reply to the PC
void Transmitir_UART (const uint8_t * Datos, uint32_t Cantidad)
{
	uint32_t i;

	//ESP: Byte a byte y sin DMA: una llamada a HAL_UART_Transmit por cada carácter
	//ENG: Byte by byte and without DMA: one call to HAL_UART_Transmit per character
	for ( i = 0; i < Cantidad; i ++ )
		HAL_UART_Transmit( &huart2, (uint8_t *) &Datos [i], 1, HAL_MAX_DELAY );
}

//ESP: Tarea que hace parpadear el LED con los últimos tiempos válidos
//ENG: Task that blinks the LED with the latest valid times
void Task_LED (void * pvParameters)
{
	Tiempos_LED_t Tiempos;

	//ESP: Hasta recibir el primer comando válido, el LED queda apagado
	//ENG: The LED stays off until the first valid command is received
	HAL_GPIO_WritePin( LD2_GPIO_Port, LD2_Pin, GPIO_PIN_RESET );
	xQueueReceive( Cola_LED, &Tiempos, portMAX_DELAY );

	while (1)
	{
		if ( Tiempos.Tiempo_Encendido == 0 && Tiempos.Tiempo_Apagado == 0 )
		{
			//ESP: "LEDE 0000 LEDA 0000": no hay ciclo posible, LED apagado hasta un nuevo comando
			//ENG: "LEDE 0000 LEDA 0000": no possible cycle, LED off until a new command
			HAL_GPIO_WritePin( LD2_GPIO_Port, LD2_Pin, GPIO_PIN_RESET );
			xQueueReceive( Cola_LED, &Tiempos, portMAX_DELAY );
		}
		else
		{
			//ESP: Fase ENCENDIDO: se espera en la cola con timeout = tiempo encendido.
			// pdPASS = llegó un comando nuevo antes de tiempo (Tiempos ya quedó actualizado).
			//ENG: ON phase: wait on the queue with timeout = on time.
			// pdPASS = a new command arrived early (Tiempos is already updated).
			HAL_GPIO_WritePin( LD2_GPIO_Port, LD2_Pin, GPIO_PIN_SET );

			if ( xQueueReceive( Cola_LED, &Tiempos, pdMS_TO_TICKS( Tiempos.Tiempo_Encendido ) ) != pdPASS )
			{
				//ESP: No llegó nada: venció el tiempo encendido -> fase APAGADO, misma idea.
				// Si en esta espera llega un comando, Tiempos se actualiza y el while arranca de nuevo.
				//ENG: Nothing arrived: the on time expired -> OFF phase, same idea.
				// If a command arrives during this wait, Tiempos is updated and the while starts
				// again.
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
  xSemaphoreTake( Semaforo_Trama, 0 );			//ESP: arrancan "vacíos", igual que en el ejemplo del profe //ENG: they start "empty", as in the professor's example
  xSemaphoreTake( Semaforo_Buffer_Libre, 0 );
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* USER CODE BEGIN RTOS_QUEUES */
  Cola_Rx = xQueueCreate( TAM_COLA_RX, sizeof(uint8_t) );	//ESP: 32 lugares de 1 byte //ENG: 32 slots of 1 byte
  Cola_LED = xQueueCreate( 1, sizeof(Tiempos_LED_t) );		//ESP: 1 lugar (necesario para xQueueOverwrite) //ENG: 1 slot (required by xQueueOverwrite)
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
	    osDelay(1);		//ESP: sin uso: el LED ahora lo maneja Task_LED //ENG: unused: Task_LED now drives the LED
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
