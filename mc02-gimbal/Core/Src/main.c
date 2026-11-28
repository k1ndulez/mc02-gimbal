/* USER CODE BEGIN Header */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "fdcan.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "can_zdt.h"
#include "gimbal.h"
#include <stdlib.h>
#include <string.h>
#include "pid.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define E_DEAD          0.03f       /* 误差死区 */
#define E_TIMEOUT_MS    500         /* 视觉超时 */
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */
/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
volatile char     g_line[64] = {0};
volatile uint8_t  g_len      = 0;
volatile uint8_t  g_ready    = 0;
volatile uint32_t g_last_rx  = 0;
uint8_t           g_ch;

volatile uint8_t  g_e_new   = 0;      /* 是否有新数据待计算 */
float    g_ex      = 0.0f;
float    g_ey      = 0.0f;

pid_t pid_yaw   = { .kp = 45.0f, .ki = 0.0f, .kd = 1.5f,
                    .dir = -1.0f, .lim = 150.0f, .acc_lim = 110.0f };
pid_t pid_pitch = { .kp = 30.0f, .ki = 20.0f, .kd = 1.0f,
                    .dir = -1.0f, .lim = 45.0f, .acc_lim = 27.0f };

uint32_t g_last_ctrl = 0;

volatile uint32_t g_e_tick = 0;       /* 上次收到视觉误差的时刻 */
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MPU_Config(void);
/* USER CODE BEGIN PFP */
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
  if (huart->Instance == USART1) 
  {
  if (g_ch == '\n' || g_ch == '\r') 
      {
        if (g_len > 0) {
            g_line[g_len] = '\0';      
            g_ready = 1;               /* 告诉主循环：有一行可以解析了 */
        }
      g_len = 0;
      }
    else 
    {
      if (g_len < sizeof(g_line) - 1) 
      {
      g_line[g_len++] = g_ch; 
      }
      else 
      {
      g_len = 0;
      }
    }
  g_last_rx = HAL_GetTick();
  HAL_UART_Receive_IT(&huart1, &g_ch, 1);
  }
}

/* 串口错误回调：HAL 检测到 ORE/FE 等错误后会停止接收，
 * 必须在这里清标志并重新挂接收，否则之后一个字节都收不到 */
void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
  if (huart->Instance == USART1)
  {
    __HAL_UART_CLEAR_FLAG(huart, UART_CLEAR_OREF | UART_CLEAR_FEF);
    HAL_UART_Receive_IT(&huart1, &g_ch, 1);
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

  /* MPU Configuration--------------------------------------------------------*/
  MPU_Config();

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
  MX_FDCAN1_Init();
  MX_USART1_UART_Init();
  /* USER CODE BEGIN 2 */
  HAL_GPIO_WritePin(GPIOC, GPIO_PIN_15, GPIO_PIN_SET);
  HAL_Delay(100);//等待使能电源稳定

  /*配can滤波器*/
  FDCAN_FilterTypeDef filter = {0};
  filter.IdType = FDCAN_EXTENDED_ID;
  filter.FilterIndex = 0;
  filter.FilterType = FDCAN_FILTER_MASK;
  filter.FilterConfig = FDCAN_FILTER_TO_RXFIFO0;
  filter.FilterID1 = 0x00000000;
  filter.FilterID2 = 0x00000000;
  HAL_FDCAN_ConfigFilter(&hfdcan1, &filter);
  HAL_FDCAN_Start(&hfdcan1);//启动can
  zdt_enable(ZDT_YAW, 1);
  zdt_enable(ZDT_R_PITCH, 1);
  zdt_enable(ZDT_L_PITCH, 1);
  HAL_Delay(50);


  for (uint8_t i = 1; i <= 3; i++) 
  {
    zdt_clear_pos(g_axis[i].addr);    
    HAL_Delay(10);
    zdt_poll();
  }

  gimbal_init();
  HAL_UART_Receive_IT(&huart1, &g_ch, 1);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
    while (1)
{
    /* USER CODE END WHILE */
  /* USER CODE BEGIN 3 */
  zdt_poll();
 

  if (g_ready)
  {
    g_ready = 0;
    if (g_line[0] == 'E' && g_line[1] == ',')
    {
    char *s = (char*)&g_line[2];       
    float ex = atof(s);                
    char *c = strchr(s, ',');          
    float ey = c ? atof(c + 1) : 0.0f; 
  
    uint32_t now = HAL_GetTick();
    float dt = (now - g_last_ctrl) / 1000.0f;
    if (dt <= 0.0f || dt > 0.2f) dt = 0.033f;
    g_last_ctrl = now;

    if (fabsf(ex) > E_DEAD)
        gimbal_goto_deg(ZDT_YAW, pid_update(&pid_yaw, ex, dt));

    if (fabsf(ey) > E_DEAD)
        gimbal_set_pitch_roll(pid_update(&pid_pitch, ey, dt), 0.0f);
    g_e_tick = now;
    }
  }
  if (g_e_tick && (HAL_GetTick() - g_e_tick > E_TIMEOUT_MS))//超时
  {
      g_e_tick = 0;
      pid_yaw.acc   = 0.0f;   
      pid_pitch.acc = 0.0f;
      pid_yaw.prev  = 0.0f;     
      pid_pitch.prev = 0.0f;
  }
  HAL_Delay(5);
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

  /** Supply configuration update enable
  */
  HAL_PWREx_ConfigSupply(PWR_LDO_SUPPLY);

  /** Configure the main internal regulator output voltage
  */
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE0);

  while(!__HAL_PWR_GET_FLAG(PWR_FLAG_VOSRDY)) {}

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 12;
  RCC_OscInitStruct.PLL.PLLN = 275;
  RCC_OscInitStruct.PLL.PLLP = 1;
  RCC_OscInitStruct.PLL.PLLQ = 3;
  RCC_OscInitStruct.PLL.PLLR = 2;
  RCC_OscInitStruct.PLL.PLLRGE = RCC_PLL1VCIRANGE_1;
  RCC_OscInitStruct.PLL.PLLVCOSEL = RCC_PLL1VCOWIDE;
  RCC_OscInitStruct.PLL.PLLFRACN = 0;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2
                              |RCC_CLOCKTYPE_D3PCLK1|RCC_CLOCKTYPE_D1PCLK1;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.SYSCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB3CLKDivider = RCC_APB3_DIV2;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_APB1_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_APB2_DIV2;
  RCC_ClkInitStruct.APB4CLKDivider = RCC_APB4_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_3) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */
/* USER CODE END 4 */

 /* MPU Configuration */

void MPU_Config(void)
{
  MPU_Region_InitTypeDef MPU_InitStruct = {0};

  /* Disables the MPU */
  HAL_MPU_Disable();

  /** Initializes and configures the Region and the memory to be protected
  */
  MPU_InitStruct.Enable = MPU_REGION_ENABLE;
  MPU_InitStruct.Number = MPU_REGION_NUMBER0;
  MPU_InitStruct.BaseAddress = 0x0;
  MPU_InitStruct.Size = MPU_REGION_SIZE_4GB;
  MPU_InitStruct.SubRegionDisable = 0x87;
  MPU_InitStruct.TypeExtField = MPU_TEX_LEVEL0;
  MPU_InitStruct.AccessPermission = MPU_REGION_NO_ACCESS;
  MPU_InitStruct.DisableExec = MPU_INSTRUCTION_ACCESS_DISABLE;
  MPU_InitStruct.IsShareable = MPU_ACCESS_SHAREABLE;
  MPU_InitStruct.IsCacheable = MPU_ACCESS_NOT_CACHEABLE;
  MPU_InitStruct.IsBufferable = MPU_ACCESS_NOT_BUFFERABLE;

  HAL_MPU_ConfigRegion(&MPU_InitStruct);
  /* Enables the MPU */
  HAL_MPU_Enable(MPU_PRIVILEGED_DEFAULT);

}

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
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
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
