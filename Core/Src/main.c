/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    ./user/main.c
  * @author  SUNSET & loop222 @郑州
  * @version V1.0
  * @date    07-June-2025
  * @brief   SimpleMotor开发板
  *			闭环控制  演示
  *			1、力矩模式
  *			2、速度模式
  *			3、位置模式
  ******************************************************************************
  Mention Point:
  在使用默认串口控制模式时，需要注意在发送时加上回车
  接线：
  SimpleFoc接线
  IN1->A0
  IN2->A1
  IN3->A2
  EN->B5
  电机编码器接线：
  SCL->B6
  SDA->B7
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "i2c.h"
#include "spi.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "Serial.h"
#include "Delay.h"
#include "stdlib.h"
#include "Timer.h"
#include "BLDCMotor.h"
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

#define LED_blink HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_13)
float target;
void commander_run(void);
unsigned char USART_RX_BUF[USART_REC_LEN]; // 接收缓冲，usart.h中定义长度
// 接收状态
// bit15  接收完成标志
// bit14  接收到0x0D
// bit13~0  接收的字节数
unsigned short USART_RX_STA = 0; // 接收状态标志
struct UltraSerial LL_Serial_USART1;
extern uint32_t time1_cntr;
extern uint32_t time2_cntr;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
void I2C_ClearBus(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    // 1. 关闭 I2C1 外设时钟
    __HAL_RCC_I2C1_CLK_DISABLE();

    // 2. 配置 PB6/PB7 为 GPIO 输出 OD 模式
    __HAL_RCC_GPIOB_CLK_ENABLE();

    GPIO_InitStruct.Pin = GPIO_PIN_6 | GPIO_PIN_7; // SCL PB6, SDA PB7
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    // 3. 确保 SDA 释放
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_7, GPIO_PIN_SET);
    HAL_Delay(1);

    // 4. 发送 9 个 SCL 脉冲，让可能挂住的从机释放 SDA
    for (int i = 0; i < 9; i++)
    {
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_6, GPIO_PIN_SET);
        HAL_Delay(1);
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_6, GPIO_PIN_RESET);
        HAL_Delay(1);
    }

    // 5. 再次确保 SDA/SCL 都为高电平
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_6, GPIO_PIN_SET);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_7, GPIO_PIN_SET);
    HAL_Delay(1);

    // 6. 恢复 PB6/7 的 I2C 功能（AF4）
    GPIO_InitStruct.Mode = GPIO_MODE_AF_OD;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    GPIO_InitStruct.Alternate = GPIO_AF4_I2C1;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    // 7. 重新打开 I2C1 时钟‰
    __HAL_RCC_I2C1_CLK_ENABLE();
}

void commander_run(void)
{
    if ((USART_RX_STA & 0x8000) != 0)
    {
        switch (USART_RX_BUF[0])
        {
        case 'H':
            Serial_Printf(&LL_Serial_USART1, "Hello World!\r\n");
            break;
        case 'T': // T6.28
            target = atof((const char *)(USART_RX_BUF + 1));
            Serial_Printf(&LL_Serial_USART1, "RX=%.4f\r\n", target);
            break;
        case 'D': // D
            M1_Disable;
            Serial_Printf(&LL_Serial_USART1, "OK!\r\n");
            break;
        case 'E': // E
            M1_Enable;
            Serial_Printf(&LL_Serial_USART1, "OK!\r\n");
            break;
        }
        USART_RX_STA = 0;
    }
}

uint32_t time1_cntr;
uint32_t time2_cntr;

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{

    if (htim->Instance == TIM4) // 检查定时器更新中断标志
    {
        time1_cntr++;
        time2_cntr++;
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
    unsigned int count_i = 0;
    /* USER CODE END 1 */

    /* MCU Configuration--------------------------------------------------------*/

    /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
    HAL_Init();

    /* USER CODE BEGIN Init */

    /* USER CODE END Init */

    /* Configure the system clock */
    SystemClock_Config();

    /* USER CODE BEGIN SysInit */
    I2C_ClearBus();
    /* USER CODE END SysInit */

    /* Initialize all configured peripherals */
    MX_GPIO_Init();
    MX_I2C1_Init();
    MX_TIM2_Init();
    MX_TIM4_Init();
    MX_USART1_UART_Init();
    MX_SPI1_Init();
    /* USER CODE BEGIN 2 */
    // hi2c1.Instance->CR1 |= I2C_CR1_SWRST;
    // HAL_Delay(1);
    // hi2c1.Instance->CR1 &= ~I2C_CR1_SWRST;

    // HAL_I2C_Mem_Read(&hi2c1, 0x36 << 1, ANGLE_REG, I2C_MEMADD_SIZE_8BIT, buf, 2, 100);
    HAL_Delay(20); // 等待上电稳定、
    Serial_Registration(&LL_Serial_USART1, USART1);
    Serial_SetLogLevel(&LL_Serial_USART1, LogInfo);
    LL_USART_EnableIT_RXNE(USART1);
    HAL_Delay(1000);                  // Wait for the system to stabilize
    MagneticSensor_Init();            // AS5600 or TLE5012B
    voltage_power_supply = 12;        // V，电源电压
    pole_pairs = 7;                   // 电机极对数，按照实际设置，虽然可以上电检测但有失败的概率
    voltage_limit = 6;                // V，最大值需小于12/1.732=6.9
    velocity_limit = 20;              // rad/s angleOpenloop() and PID_angle() use it
    voltage_sensor_align = 2.5;       // V  重要参数，航模电机大功率0.5-1，云台电机小功率2-3
    torque_controller = Type_voltage; // 当前只有电压模式
    controller = Type_velocity;       // Type_angle; //Type_torque;    //
    target = 0;
    HAL_Delay(20);
    Motor_init();
    Motor_initFOC();
    PID_init(); // PID参数设置 在init函数里
    Serial_Printf(&LL_Serial_USART1, "Motor ready.\r\n");

    /* USER CODE END 2 */

    /* Infinite loop */
    /* USER CODE BEGIN WHILE */
    while (1)
    {
        count_i++;

        if (time1_cntr >= 200) // 0.2s
        {
            time1_cntr = 0;
            LED_blink;
        }
        if (time2_cntr >= 1000)
        {
            time2_cntr = 0;

            // printf("%d\r\n",count_i);
            count_i = 0;
        }
        move(target);
        loopFOC();
        commander_run();
        // OLED_ShowSignedNum(0 , 0 ,getAngle(), 3 , OLED_8X16);
        // OLED_Update();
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
    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
    RCC_OscInitStruct.HSIState = RCC_HSI_ON;
    RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
    RCC_OscInitStruct.PLL.PLLM = 8;
    RCC_OscInitStruct.PLL.PLLN = 168;
    RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
    RCC_OscInitStruct.PLL.PLLQ = 4;
    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
    {
        Error_Handler();
    }

    /** Initializes the CPU, AHB and APB buses clocks
     */
    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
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
