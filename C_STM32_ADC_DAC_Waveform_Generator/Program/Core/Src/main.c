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
 * Generador de ondas: triangular, senoidal, cuadrada y diente de sierra, por el DAC (PA4).
 * Potenciometro 1 (PA0) = amplitud, potenciometro 2 (PA1) = frecuencia, pulsador B1 = forma.
 * El LED LD2 indica si el potenciometro 1 supera un umbral (Analog Watchdog).
 * TIM2 marca el ritmo y el DMA lleva la tabla al DAC: el procesador no interviene en la onda.
 */
/* ENG
 * Waveform generator: triangular, sine, square and sawtooth, through the DAC (PA4).
 * Potentiometer 1 (PA0) = amplitude, potentiometer 2 (PA1) = frequency, button B1 = waveform.
 * LED LD2 shows whether potentiometer 1 is above a threshold (Analog Watchdog).
 * TIM2 sets the pace and the DMA feeds the table to the DAC: the CPU takes no part in the wave.
 */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <math.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
typedef enum
{
	SENAL_TRIANGULAR = 0,
	SENAL_SENOIDAL,
	SENAL_CUADRADA,
	SENAL_DIENTE_SIERRA,
	CANTIDAD_SENALES
} Forma_Senal_t;
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define CANTIDAD_PUNTOS   ((uint32_t) 100)        /* ESP: FIJO para las 4 formas | ENG: FIXED for the 4 waveforms */
#define FREC_TIM          ((uint32_t) 90000000)  /* ESP: TIM2 = APB1 x2 = 90 MHz | ENG: TIM2 = APB1 x2 = 90 MHz */
#define ADC_MAX           ((uint32_t) 4095)      /* 12 bits                         */
#define DAC_MAX           ((uint32_t) 4095)

/* ESP: Consigna 5: rangos de frecuencia por CH1 | ENG: Task 5: frequency ranges for CH1 */
#define FREC_MIN_GENERAL  ((uint32_t) 50)
#define FREC_MAX_GENERAL  ((uint32_t) 1000)
#define FREC_MIN_DS       ((uint32_t) 100)
#define FREC_MAX_DS       ((uint32_t) 2000)

/* ESP: Consigna 2: umbrales del Analog Watchdog sobre CH0
 * ENG: Task 2: Analog Watchdog thresholds on CH0 */
#define UMBRAL_ALTO       ((uint32_t) 3000)
#define UMBRAL_BAJO       ((uint32_t) 1000)

/* ESP: Sensor de temperatura interno del F446 (datasheet)
 * ENG: F446 internal temperature sensor (datasheet) */
#define V25               (0.76f)     /* ESP: tension a 25 grados | ENG: voltage at 25 degrees C */
#define AVG_SLOPE         (0.0025f)   /* ESP: V por grado | ENG: V per degree */
#define VREF              (3.3f)

#define ZONA_MUERTA       ((uint32_t) 32)   /* ESP: histeresis anti ruido del ADC | ENG: hysteresis against ADC noise */
#define PERIODO_REFRESCO  ((uint32_t) 20)   /* ESP: ms entre refrescos, sin HAL_Delay | ENG: ms between updates, no HAL_Delay */
#define REBOTE_MS         ((uint32_t) 250)  /* ESP: antirrebote del pulsador | ENG: button debounce */


/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
ADC_HandleTypeDef hadc1;
DMA_HandleTypeDef hdma_adc1;

DAC_HandleTypeDef hdac;
DMA_HandleTypeDef hdma_dac1;

TIM_HandleTypeDef htim2;

UART_HandleTypeDef huart2;

/* USER CODE BEGIN PV */
/* ESP: Consigna 1: [0]=CH0 amplitud, [1]=CH1 frecuencia, [2]=sensor de temperatura
 * ENG: Task 1: [0]=CH0 amplitude, [1]=CH1 frequency, [2]=temperature sensor */
uint32_t Vector_ADC[3];

uint16_t Tabla_Base[CANTIDAD_PUNTOS];   /* ESP: forma normalizada a fondo de escala | ENG: waveform normalised to full scale */
uint32_t Vector_DAC[CANTIDAD_PUNTOS];   /* ESP: lo que recorre el DMA | ENG: what the DMA reads */

volatile Forma_Senal_t forma_actual    = SENAL_TRIANGULAR;
volatile uint8_t       forma_pendiente = 0;
volatile uint32_t      ultimo_click    = 0;

float    temperatura       = 0.0f;   /* ESP: variable global pedida por la consigna | ENG: global variable required by the assignment */
uint32_t frecuencia_actual = 0;
uint32_t amplitud_actual   = 0;
uint32_t arr_actual        = 0;


/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_DMA_Init(void);
static void MX_USART2_UART_Init(void);
static void MX_ADC1_Init(void);
static void MX_DAC_Init(void);
static void MX_TIM2_Init(void);
/* USER CODE BEGIN PFP */
void     Generar_Tabla_Base(Forma_Senal_t forma);
void     Aplicar_Amplitud(uint32_t amplitud_adc);
uint32_t ADC_a_Frecuencia(uint32_t muestra_adc, Forma_Senal_t forma);
uint32_t Frecuencia_a_ARR(uint32_t frecuencia);
void     Actualizar_Temperatura(void);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
/* ESP: Consigna 3: carga Tabla_Base con la forma pedida, siempre con
 * CANTIDAD_PUNTOS muestras y siempre a fondo de escala (0..4095).
 * La amplitud se aplica despues, en Aplicar_Amplitud().
 * ENG: Task 3: loads Tabla_Base with the selected waveform, always with CANTIDAD_PUNTOS samples and
 * at full scale (0..4095). The amplitude is applied later, in Aplicar_Amplitud(). */
void Generar_Tabla_Base(Forma_Senal_t forma)
{
	uint32_t i, j;
	const uint32_t mitad = CANTIDAD_PUNTOS / 2;

	switch(forma)
	{
		case SENAL_TRIANGULAR:
			/* ESP: Misma estructura que Generacion_Senales() de DAC_UTN_01:
			 * rampa creciente y espejo. Divisor corregido para llegar
			 * efectivamente a 4095.
			 * ENG: Same structure as Generacion_Senales() in DAC_UTN_01: rising ramp and mirror.
			 * Divisor corrected so that it really reaches 4095. */
			for(i = 0; i < mitad; i++)
			{
				Tabla_Base[i] = (uint16_t)((i * DAC_MAX) / (mitad - 1));
			}
			j = mitad - 1;
			for(i = mitad; i < CANTIDAD_PUNTOS; i++)
			{
				Tabla_Base[i] = Tabla_Base[j];
				j--;
			}
			break;

		case SENAL_SENOIDAL:
			/* ESP: Unipolar: offset a media escala mas media amplitud
			 * ENG: Unipolar: mid-scale offset plus half amplitude */
			for(i = 0; i < CANTIDAD_PUNTOS; i++)
			{
				float angulo = (2.0f * 3.14159265f * (float)i) / (float)CANTIDAD_PUNTOS;
				Tabla_Base[i] = (uint16_t)((DAC_MAX / 2.0f) * (1.0f + sinf(angulo)));
			}
			break;

		case SENAL_CUADRADA:
			for(i = 0; i < CANTIDAD_PUNTOS; i++)
			{
				Tabla_Base[i] = (i < mitad) ? (uint16_t)DAC_MAX : (uint16_t)0;
			}
			break;

		case SENAL_DIENTE_SIERRA:
			for(i = 0; i < CANTIDAD_PUNTOS; i++)
			{
				Tabla_Base[i] = (uint16_t)((i * DAC_MAX) / (CANTIDAD_PUNTOS - 1));
			}
			break;

		default:
			break;
	}
}

/* ESP: Consigna 4: escala la forma base segun CH0. 0 -> 0 V, 4095 -> 3,3 V.
 * Se escribe sobre el buffer que esta leyendo el DMA: el salto dura
 * como mucho una muestra y no se ve en el osciloscopio.
 * ENG: Task 4: scales the base waveform with CH0. 0 -> 0 V, 4095 -> 3.3 V. It writes to the buffer
 * the DMA is reading: the jump lasts one sample at most and cannot be seen on the oscilloscope. */
void Aplicar_Amplitud(uint32_t amplitud_adc)
{
	uint32_t i;

	if(amplitud_adc > ADC_MAX)
	{
		amplitud_adc = ADC_MAX;
	}

	for(i = 0; i < CANTIDAD_PUNTOS; i++)
	{
		Vector_DAC[i] = ((uint32_t)Tabla_Base[i] * amplitud_adc) / ADC_MAX;
	}
}

/* ESP: Consigna 5: CH1 -> frecuencia. El diente de sierra tiene rango propio.
 * ENG: Task 5: CH1 -> frequency. The sawtooth has its own range. */
uint32_t ADC_a_Frecuencia(uint32_t muestra_adc, Forma_Senal_t forma)
{
	uint32_t f_min = (forma == SENAL_DIENTE_SIERRA) ? FREC_MIN_DS : FREC_MIN_GENERAL;
	uint32_t f_max = (forma == SENAL_DIENTE_SIERRA) ? FREC_MAX_DS : FREC_MAX_GENERAL;

	if(muestra_adc > ADC_MAX)
	{
		muestra_adc = ADC_MAX;
	}

	return f_min + ((muestra_adc * (f_max - f_min)) / ADC_MAX);
}

/* ESP: f_senal = f_TIM / ( N * (ARR+1) )  =>  ARR = f_TIM / (N * f_senal) - 1
 * N queda FIJO: la frecuencia se mueve solo con el ARR.
 * ENG: N stays FIXED: the frequency only changes through ARR. */
uint32_t Frecuencia_a_ARR(uint32_t frecuencia)
{
	uint32_t arr;

	if(frecuencia == 0)
	{
		frecuencia = 1;
	}

	arr = FREC_TIM / (CANTIDAD_PUNTOS * frecuencia);

	if(arr == 0)
	{
		arr = 1;
	}

	return arr - 1;
}

/* ESP: Consigna 1: temperatura del sensor interno en variable global
 * ENG: Task 1: internal sensor temperature in a global variable */
void Actualizar_Temperatura(void)
{
	float tension = ((float)Vector_ADC[2] * VREF) / (float)ADC_MAX;

	temperatura = ((tension - V25) / AVG_SLOPE) + 25.0f;
}
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */
	  uint32_t marca_refresco = 0;
	  uint32_t adc0_previo    = 0;
	  uint32_t adc1_previo    = 0;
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
  MX_ADC1_Init();
  MX_DAC_Init();
  MX_TIM2_Init();
  /* USER CODE BEGIN 2 */
  /* ESP: Consigna 1: ADC continuo por DMA sobre CH0, CH1 y sensor de temperatura
   * ENG: Task 1: continuous ADC by DMA on CH0, CH1 and temperature sensor */
  HAL_ADC_Start_DMA(&hadc1, Vector_ADC, 3);

  /* ESP: Consigna 3: tabla inicial y DAC + DMA armados ANTES del timer
   * ENG: Task 3: initial table and DAC + DMA set up BEFORE the timer */
  Generar_Tabla_Base(forma_actual);
  Aplicar_Amplitud(ADC_MAX);

  HAL_DAC_Start_DMA(&hdac, DAC_CHANNEL_1, Vector_DAC, CANTIDAD_PUNTOS, DAC_ALIGN_12B_R);

  /* ESP: Frecuencia base 100 Hz; el pote de CH1 la corrige en el primer refresco
   * ENG: 100 Hz base frequency; the CH1 potentiometer corrects it on the first update */
  frecuencia_actual = 100;
  arr_actual        = Frecuencia_a_ARR(frecuencia_actual);
  __HAL_TIM_SET_AUTORELOAD(&htim2, arr_actual);

  /* ESP: Por ultimo el disparador | ENG: Finally, the trigger */
  HAL_TIM_Base_Start(&htim2);

  marca_refresco = HAL_GetTick();


  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {

    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */

	  /* ESP: Planificador por marca de tiempo: el lazo nunca se bloquea, no hay HAL_Delay
	   * ENG: Time-stamp scheduler: the loop never blocks, there is no HAL_Delay */
	  if((HAL_GetTick() - marca_refresco) >= PERIODO_REFRESCO)
	  {
		  uint32_t adc0 = Vector_ADC[0];
		  uint32_t adc1 = Vector_ADC[1];
		  uint32_t delta0;
		  uint32_t delta1;

		  marca_refresco = HAL_GetTick();

		  delta0 = (adc0 > adc0_previo) ? (adc0 - adc0_previo) : (adc0_previo - adc0);
		  delta1 = (adc1 > adc1_previo) ? (adc1 - adc1_previo) : (adc1_previo - adc1);

		  /* ESP: Cambio de forma de onda pedido desde el pulsador
		   * ENG: Waveform change requested by the button */
		  if(forma_pendiente != 0)
		  {
			  forma_pendiente = 0;

			  Generar_Tabla_Base(forma_actual);
			  Aplicar_Amplitud(adc0);
			  amplitud_actual = adc0;
			  adc0_previo     = adc0;

			  /* ESP: Al entrar o salir de diente de sierra cambia el rango de frecuencia
			   * ENG: Entering or leaving the sawtooth changes the frequency range */
			  frecuencia_actual = ADC_a_Frecuencia(adc1, forma_actual);
			  arr_actual        = Frecuencia_a_ARR(frecuencia_actual);
			  __HAL_TIM_SET_AUTORELOAD(&htim2, arr_actual);
			  adc1_previo       = adc1;
		  }

		  /* ESP: Consigna 4: amplitud por CH0 | ENG: Task 4: amplitude from CH0 */
		  if(delta0 > ZONA_MUERTA)
		  {
			  adc0_previo     = adc0;
			  amplitud_actual = adc0;
			  Aplicar_Amplitud(adc0);
		  }

		  /* ESP: Consigna 5: frecuencia por CH1. Unica escritura: el ARR.
		   * ENG: Task 5: frequency from CH1. Only one write: ARR. */
		  if(delta1 > ZONA_MUERTA)
		  {
			  adc1_previo       = adc1;
			  frecuencia_actual = ADC_a_Frecuencia(adc1, forma_actual);
			  arr_actual        = Frecuencia_a_ARR(frecuencia_actual);
			  __HAL_TIM_SET_AUTORELOAD(&htim2, arr_actual);
		  }

		  /* ESP: Consigna 1: temperatura en variable global
		   * ENG: Task 1: temperature in a global variable */
		  Actualizar_Temperatura();
	  }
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
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 8;
  RCC_OscInitStruct.PLL.PLLN = 180;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 2;
  RCC_OscInitStruct.PLL.PLLR = 2;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Activate the Over-Drive mode
  */
  if (HAL_PWREx_EnableOverDrive() != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief ADC1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_ADC1_Init(void)
{

  /* USER CODE BEGIN ADC1_Init 0 */

  /* USER CODE END ADC1_Init 0 */

  ADC_AnalogWDGConfTypeDef AnalogWDGConfig = {0};
  ADC_ChannelConfTypeDef sConfig = {0};

  /* USER CODE BEGIN ADC1_Init 1 */

  /* USER CODE END ADC1_Init 1 */

  /** Configure the global features of the ADC (Clock, Resolution, Data Alignment and number of conversion)
  */
  hadc1.Instance = ADC1;
  hadc1.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;
  hadc1.Init.Resolution = ADC_RESOLUTION_12B;
  hadc1.Init.ScanConvMode = ENABLE;
  hadc1.Init.ContinuousConvMode = ENABLE;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
  hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc1.Init.NbrOfConversion = 3;
  hadc1.Init.DMAContinuousRequests = ENABLE;
  hadc1.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure the analog watchdog
  */
  AnalogWDGConfig.WatchdogMode = ADC_ANALOGWATCHDOG_SINGLE_REG;
  AnalogWDGConfig.HighThreshold = 3000;
  AnalogWDGConfig.LowThreshold = 1000;
  AnalogWDGConfig.Channel = ADC_CHANNEL_0;
  AnalogWDGConfig.ITMode = ENABLE;
  if (HAL_ADC_AnalogWDGConfig(&hadc1, &AnalogWDGConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time.
  */
  sConfig.Channel = ADC_CHANNEL_0;
  sConfig.Rank = 1;
  sConfig.SamplingTime = ADC_SAMPLETIME_480CYCLES;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time.
  */
  sConfig.Channel = ADC_CHANNEL_1;
  sConfig.Rank = 2;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time.
  */
  sConfig.Channel = ADC_CHANNEL_TEMPSENSOR;
  sConfig.Rank = 3;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN ADC1_Init 2 */

  /* USER CODE END ADC1_Init 2 */

}

/**
  * @brief DAC Initialization Function
  * @param None
  * @retval None
  */
static void MX_DAC_Init(void)
{

  /* USER CODE BEGIN DAC_Init 0 */

  /* USER CODE END DAC_Init 0 */

  DAC_ChannelConfTypeDef sConfig = {0};

  /* USER CODE BEGIN DAC_Init 1 */

  /* USER CODE END DAC_Init 1 */

  /** DAC Initialization
  */
  hdac.Instance = DAC;
  if (HAL_DAC_Init(&hdac) != HAL_OK)
  {
    Error_Handler();
  }

  /** DAC channel OUT1 config
  */
  sConfig.DAC_Trigger = DAC_TRIGGER_T2_TRGO;
  sConfig.DAC_OutputBuffer = DAC_OUTPUTBUFFER_ENABLE;
  if (HAL_DAC_ConfigChannel(&hdac, &sConfig, DAC_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN DAC_Init 2 */

  /* USER CODE END DAC_Init 2 */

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
  htim2.Init.Prescaler = 0;
  htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim2.Init.Period = 45000;
  htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
  if (HAL_TIM_Base_Init(&htim2) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim2, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_UPDATE;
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
  * Enable DMA controller clock
  */
static void MX_DMA_Init(void)
{

  /* DMA controller clock enable */
  __HAL_RCC_DMA2_CLK_ENABLE();
  __HAL_RCC_DMA1_CLK_ENABLE();

  /* DMA interrupt init */
  /* DMA1_Stream5_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Stream5_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(DMA1_Stream5_IRQn);
  /* DMA2_Stream0_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA2_Stream0_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(DMA2_Stream0_IRQn);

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

  /* EXTI interrupt init*/
  HAL_NVIC_SetPriority(EXTI15_10_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(EXTI15_10_IRQn);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
/* ESP: Consigna 2: Analog Watchdog sobre CH0. Es el callback de ADC_Potenciometros:
 * por encima del High Threshold prende LD2, por debajo del Low Threshold lo apaga.
 * ENG: Task 2: Analog Watchdog on CH0. It is the ADC_Potenciometros callback: above the High
 * Threshold it turns LD2 on, below the Low Threshold it turns it off. */
void HAL_ADC_LevelOutOfWindowCallback(ADC_HandleTypeDef *hadc)
{
	if(Vector_ADC[0] > UMBRAL_ALTO)
	{
		HAL_GPIO_WritePin(LD2_GPIO_Port, LD2_Pin, GPIO_PIN_SET);
	}
	else if(Vector_ADC[0] < UMBRAL_BAJO)
	{
		HAL_GPIO_WritePin(LD2_GPIO_Port, LD2_Pin, GPIO_PIN_RESET);
	}
}

/* ESP: Pulsador B1: rota entre las 4 formas de onda.
 * Antirrebote por marca de tiempo, sin HAL_Delay dentro de la interrupcion.
 * ENG: Button B1: cycles through the 4 waveforms. Time-stamp debounce, no HAL_Delay inside the
 * interrupt. */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
	uint32_t ahora;

	if(GPIO_Pin == B1_Pin)
	{
		ahora = HAL_GetTick();

		if((ahora - ultimo_click) > REBOTE_MS)
		{
			ultimo_click    = ahora;
			forma_actual    = (Forma_Senal_t)((forma_actual + 1) % CANTIDAD_SENALES);
			forma_pendiente = 1;
		}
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
