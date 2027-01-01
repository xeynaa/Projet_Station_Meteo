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
#include "adc.h"
#include "dma.h"
#include "dma2d.h"
#include "fatfs.h"
#include "i2c.h"
#include "ltdc.h"
#include "rtc.h"
#include "sdmmc.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"
#include "fmc.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "stm32746g_discovery_ts.h"
#include "stm32746g_discovery.h"
#include "stm32746g_discovery_lcd.h"
#include "stm32746g_discovery_sdram.h"
#include "lcd_log.h"
#include "tim.h"

#include "CapteurHTS221.h"
#include "CapteurLPS22HH.h"
#include "Girouette.h"
#include "TestCapteurs.h"
#include "Affichage.h"
#include "Anemometre.h"
#include "CarteSD.h"
#include "Donnees.h"
#include "HorlogeRTC.h"
#include "Clavier.h"
#include "Pluviometre.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
/* Periode d'ecriture sur la carte SD, en minutes (1 pour les tests, 60 en version finale) */
#define PERIODE_ECRITURE_MIN  1
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
volatile uint8_t flag_timer5=0;
volatile uint8_t flag_timer2=0;
volatile uint8_t flag_timer7=0;
volatile uint8_t flag_timer6=0;
uint8_t refresh=0;
uint8_t changement=0;
float vent,temp,hum,pres,gir,pluie;
EtatIHM_t IHM;
DateHeure_t reglage;
MesureCourbe_t Courbes;
Mesures_t donnees;
Mesures_t affichage;   // dernières valeurs valides, jamais remises à -999 par WriteSD
uint16_t derniere_ecriture_min = 0;   // minutes depuis minuit lors de la derniere ecriture SD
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
	reglage.annee = 2026;
	reglage.heure = 12;
	reglage.minute = 30;
	reglage.mois = 6;
	reglage.jour = 15;
	IHM.page = 0;
	IHM.reglage = reglage;
	IHM.mesure_courbe = Courbes;
	Mesures_RAZ(&affichage);
	Mesures_RAZ(&donnees);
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
  MX_ADC3_Init();
  MX_DMA2D_Init();
  MX_FMC_Init();
  MX_I2C1_Init();
  MX_I2C3_Init();
  MX_LTDC_Init();
  MX_SDMMC1_SD_Init();
  MX_TIM2_Init();
  MX_TIM5_Init();
  MX_TIM6_Init();
  MX_TIM7_Init();
  MX_USART1_UART_Init();
  MX_RTC_Init();
  MX_TIM8_Init();
  MX_FATFS_Init();
  MX_TIM3_Init();
  /* USER CODE BEGIN 2 */

  HAL_I2C_Init(&hi2c1);
  Mesures_RAZ(&donnees);
  InitAffichage();
  InitClavier(&IHM);
  HAL_TIM_Base_Init(&htim6);
  HAL_TIM_Base_Start_IT(&htim6);
  reglage.annee = 2026;
  reglage.heure = 12;
  reglage.minute = 30;
  reglage.mois = 6;
  reglage.jour = 15;
  IHM.reglage = reglage;
  HTS221_Init();
  LPS22HH_Init();
  /* Stockage SD : la premiere ecriture a lieu une periode apres le demarrage */
  {
	  DateHeure_t dh0;
	  ReadRTC(&dh0);
	  derniere_ecriture_min = (uint16_t)(dh0.heure * 60 + dh0.minute);
  }


  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {


	  if(flag_timer5){
		  flag_timer5=0;
		  affichage.vent = donnees.vent = ReadAnemometre();
		  affichage.dir = donnees.dir = ReadGirouette();
		  refresh=1;
	  }
	  else if(flag_timer2){
		  flag_timer2=0;
		  affichage.pluie = donnees.pluie = ReadPluviometre();
		  refresh=1;
	  }
	  else if(flag_timer7){
		  flag_timer7=0;
		  affichage.hum = donnees.hum=HTS221_HumidityRead();
		  affichage.pres = donnees.pres=LPS22HH_PressureRead();
		  affichage.temp = donnees.temp=LPS22HH_TemperatureRead();
		  refresh=1;
	  }
	  else if(flag_timer6){
		  Clavier(&IHM);
	  }
	  else{
		  HAL_SuspendTick();
		  HAL_PWR_EnterSLEEPMode(PWR_MAINREGULATOR_ON,PWR_SLEEPENTRY_WFI);
		  HAL_ResumeTick();
	  }
	  if (refresh==1){
		  refresh=0;
		  IHM.changement = 1;
	  }
	  /* Stockage periodique : une ligne complete toutes les PERIODE_ECRITURE_MIN minutes.
	     Principe inspire du projet SE_Project de Bil-Theo (ecriture dans la boucle principale,
	     declenchee periodiquement, jamais en interruption) ; la periode est mesuree avec
	     les minutes de la RTC, sans timer supplementaire. */
	  {
		  DateHeure_t dh;
		  uint16_t maintenant_min;

		  ReadRTC(&dh);
		  maintenant_min = (uint16_t)(dh.heure * 60 + dh.minute);
		  if ((uint16_t)((maintenant_min + 1440 - derniere_ecriture_min) % 1440) >= PERIODE_ECRITURE_MIN) {
			  Mesures_t ligne = affichage;   /* copie des dernieres valeurs valides */
			  WriteSD(&ligne);               /* WriteSD remet la copie a -999, pas affichage */
			  derniere_ecriture_min = maintenant_min;
		  }
	  }
	  if(IHM.changement==1){
		  Ecran(&IHM, &affichage);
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

  /** Configure LSE Drive Capability
  */
  HAL_PWR_EnableBkUpAccess();
  __HAL_RCC_LSEDRIVE_CONFIG(RCC_LSEDRIVE_LOW);

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE|RCC_OSCILLATORTYPE_LSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.LSEState = RCC_LSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 25;
  RCC_OscInitStruct.PLL.PLLN = 400;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 8;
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

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_6) != HAL_OK)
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
