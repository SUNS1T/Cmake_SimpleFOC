

#include "main.h"
#include "stm32f4xx_hal_spi.h"
#include "spi.h"
#include "cmsis_gcc.h"
#define RESET 0
#define SET !RESET
#define DISABLE 0
#define ENABLE !DISABLE
/* I2C STOP mask */
#define CR1_STOP_Set            ((uint16_t)0x0200)
#define CR1_STOP_Reset          ((uint16_t)0xFDFF)
// #define __NOP() __asm("nop")


/************************************************
本程序仅供学习，引用代码请标明出处
使用教程：https://blog.csdn.net/loop222/article/details/120471390
创建日期：20210925
作    者：loop222 @郑州
************************************************/
/******************************************************************************/
long  cpr = 4096;
float full_rotation_offset = 0;
long  angle_data_prev = 0;
unsigned long velocity_calc_timestamp;
float angle_prev;
/******************************************************************************/

/******************************************************************************/
#define  AS5600_Address  0x36
#define  RAW_Angle_Hi    0x0C   //V2.1.1 bugfix
//#define  RAW_Angle_Lo    0x0D
#define  AS5600_CPR      4096

/***************************************NEWCODE 1***************************************/
/**
  * @brief  Checks whether the specified SPI/I2S flag is set or not.
  * @param  SPIx: where x can be
  *   - 1, 2 or 3 in SPI mode 
  *   - 2 or 3 in I2S mode
  * @param  SPI_I2S_FLAG: specifies the SPI/I2S flag to check. 
  *   This parameter can be one of the following values:
  *     @arg SPI_I2S_FLAG_TXE: Transmit buffer empty flag.
  *     @arg SPI_I2S_FLAG_RXNE: Receive buffer not empty flag.
  *     @arg SPI_I2S_FLAG_BSY: Busy flag.
  *     @arg SPI_I2S_FLAG_OVR: Overrun flag.
  *     @arg SPI_FLAG_MODF: Mode Fault flag.
  *     @arg SPI_FLAG_CRCERR: CRC Error flag.
  *     @arg I2S_FLAG_UDR: Underrun Error flag.
  *     @arg I2S_FLAG_CHSIDE: Channel Side flag.
  * @retval The new state of SPI_I2S_FLAG (SET or RESET).
  */
uint8_t SPI_I2S_GetFlagStatus(SPI_TypeDef* SPIx, uint16_t SPI_I2S_FLAG)
{
  	uint8_t bitstatus = RESET;
  	/* Check the parameters */
  	// assert_param(IS_SPI_ALL_PERIPH(SPIx));
  	// assert_param(IS_SPI_I2S_GET_FLAG(SPI_I2S_FLAG));
  	/* Check the status of the specified SPI/I2S flag */
  	if ((SPIx->SR & SPI_I2S_FLAG) != (uint16_t)RESET)
  	{
  	  /* SPI_I2S_FLAG is set */
  	  bitstatus = SET;
  	}
  	else
  	{
  	  /* SPI_I2S_FLAG is reset */
  	  bitstatus = RESET;
  	}
  	/* Return the SPI_I2S_FLAG status */
  	return  bitstatus;
}

/**
  * @brief  Generates I2Cx communication STOP condition.
  * @param  I2Cx: where x can be 1 or 2 to select the I2C peripheral.
  * @param  NewState: new state of the I2C STOP condition generation.
  *   This parameter can be: ENABLE or DISABLE.
  * @retval None.
  */
void I2C_GenerateSTOP(I2C_TypeDef* I2Cx, FunctionalState NewState)
{
  /* Check the parameters */
//   assert_param(IS_I2C_ALL_PERIPH(I2Cx));
//   assert_param(IS_FUNCTIONAL_STATE(NewState));
  if (NewState != DISABLE)
  {
    /* Generate a STOP condition */
    I2Cx->CR1 |= CR1_STOP_Set;
  }
  else
  {
    /* Disable the STOP condition generation */
    I2Cx->CR1 &= CR1_STOP_Reset;
  }
}
/***************************************NEWCODE 1***************************************/

extern I2C_HandleTypeDef hi2c1;   // 你的 I2C1 句柄

#define AS5600_ADDR       (0x36 << 1)  // HAL 使用 8bit 地址
#define RAW_ANGLE_HI      0x0C

uint16_t I2C_getRawCount(void)
{
    uint8_t buffer[2] = {0};
	uint8_t reg = RAW_ANGLE_HI;
    /* 发送寄存器地址 RAW_ANGLE_HI */
    if (HAL_I2C_Master_Transmit(&hi2c1, AS5600_ADDR, &reg, 1, 100) != HAL_OK)
    {
        return 0;
    }

    /* 读取两个字节 RAW_ANGLE_HI + RAW_ANGLE_LO */
    if (HAL_I2C_Master_Receive(&hi2c1, AS5600_ADDR, buffer, 2, 100) != HAL_OK)
    {
        return 0;
    }

    return ((uint16_t)buffer[0] << 8) | buffer[1];
}
// /******************************************************************************/
// unsigned short I2C_getRawCount(I2C_TypeDef* I2Cx)
// {
// 	uint32_t Timeout;
// 	unsigned short temp;
// 	unsigned char dh,dl;	
	
// 	Timeout = 0xFFFF;
// 	/* Send START condition */
// 	I2Cx->CR1 |= 0x0100;//CR1_START_Set;
// 	/* Wait until SB flag is set: EV5 */
// 	while ((I2Cx->SR1&0x0001) != 0x0001)
// 	{
// 		if (Timeout-- == 0)return 0;
// 	}
// 	/* Send the slave address, Reset the address bit0 for write*/
// 	I2Cx->DR = AS5600_Address<<1;
// 	Timeout = 0xFFFF;
// 	/* Wait until ADDR is set: EV6 */
// 	while ((I2Cx->SR1 &0x0002) != 0x0002)
// 	{
// 		if (Timeout-- == 0)return 0;
// 	}
// 	/* Clear ADDR flag by reading SR2 register */
// 	temp = I2Cx->SR2;
// 	/* Write the first data in DR register (EV8_1) */
// 	I2Cx->DR = RAW_Angle_Hi;
// 	/* EV8_2: Wait until BTF is set before programming the STOP */
// 	while ((I2Cx->SR1 & 0x00004) != 0x000004);
	
// 	/////////////////////////////////////////////////////////////////////////
// 	/* Set POS bit */
// 	I2Cx->CR1 |= 0x0800;//CR1_POS_Set;
// 	Timeout = 0xFFFF;
// 	/* Send START condition */
// 	I2Cx->CR1 |= 0x0100;//CR1_START_Set;
// 	/* Wait until SB flag is set: EV5 */
// 	while ((I2Cx->SR1&0x0001) != 0x0001)
// 	{
// 		if (Timeout-- == 0)return 0;
// 	}
// 	Timeout = 0xFFFF;
// 	/* Send slave address */
// 	I2Cx->DR = (AS5600_Address<<1)+1;

// 	/* Wait until ADDR is set: EV6 */
// 	while ((I2Cx->SR1&0x0002) != 0x0002)
// 	{
// 		if (Timeout-- == 0)return 0;
// 	}
// 	/* EV6_1: The acknowledge disable should be done just after EV6,
// 	that is after ADDR is cleared, so disable all active IRQs around ADDR clearing and 
// 	ACK clearing */
// 	__disable_irq();
// 	/* Clear ADDR by reading SR2 register  */
// 	temp = I2Cx->SR2;
// 	/* Clear ACK */
// 	I2Cx->CR1 &= 0xFBFF;//CR1_ACK_Reset;
// 	/*Re-enable IRQs */
// 	__enable_irq();
// 	/* Wait until BTF is set */
// 	while ((I2Cx->SR1 & 0x00004) != 0x000004);
// 	/* Disable IRQs around STOP programming and data reading because of the limitation ?*/
// 	__disable_irq();
// 	/* Program the STOP */
// 	I2C_GenerateSTOP(I2Cx, ENABLE);
// 	/* Read first data */
// 	dh = I2Cx->DR;
// 	/* Re-enable IRQs */
// 	__enable_irq();
// 	/**/
// 	/* Read second data */
// 	dl = I2Cx->DR;
// 	/* Make sure that the STOP bit is cleared by Hardware before CR1 write access */
// 	while ((I2Cx->CR1&0x200) == 0x200);
// 	/* Enable Acknowledgement to be ready for another reception */
// 	I2Cx->CR1  |= 0x0400;//CR1_ACK_Set;
// 	/* Clear POS bit */
// 	I2Cx->CR1  &= 0xF7FF;//CR1_POS_Reset;
	
// 	temp++;  //useless,otherwise warning
// 	return ((dh<<8)+dl);
// }
// /******************************************************************************/



/******************************************************************************/
//TLE5012B
#define READ_ANGLE_VALUE  0x8020
#define TLE5012B_CPR      32768
/******************************************************************************/
#define SPI2_CS1_L  HAL_GPIO_WritePin(GPIOB , GPIO_PIN_8 , GPIO_PIN_RESET)      //CS1_L
#define SPI2_CS1_H  HAL_GPIO_WritePin(GPIOB , GPIO_PIN_8 , GPIO_PIN_SET)         //CS1_H

// #define SPI2_TX_OFF {GPIOB->CRH&=0x0FFFFFFF;GPIOB->CRH|=0x40000000;}  //把PB15(MOSI)配置为浮空输入模式
// #define SPI2_TX_ON  {GPIOB->CRH&=0x0FFFFFFF;GPIOB->CRH|=0xB0000000;}  //把PB15(MOSI)复用推挽输出(50MHz)

#define SPI2_TX_OFF  do{ \
    GPIOB->MODER  &= ~(3U << 30); /* 输入模式 */ \
    GPIOB->PUPDR  &= ~(3U << 30); /* 浮空 */ \
}while(0)
#define SPI2_TX_ON   do{ \
    GPIOB->MODER   &= ~(3U << 30); \
    GPIOB->MODER   |=  (2U << 30); /* 复用模式 AF */ \
    GPIOB->OTYPER  &= ~(1U << 15); /* 推挽 */ \
    GPIOB->PUPDR   &= ~(3U << 30); /* 无上下拉，可选上拉 */ \
    GPIOB->OSPEEDR &= ~(3U << 30); \
    GPIOB->OSPEEDR |=  (2U << 30); /* 高速，依据需求可设 3U */ \
    GPIOB->AFR[1]  &= ~(0xFU << 28); \
    GPIOB->AFR[1]  |=  (5U << 28);  /* AF5 = SPI2 MOSI */ \
}while(0)

/******************************************************************************/



unsigned short SPIx_ReadWriteByte(unsigned short byte)
{
	unsigned short retry = 0;
	
	
	while (SPI_I2S_GetFlagStatus(SPI1, SPI_FLAG_TXE) == RESET)
	{
		if(++retry>200)return 0;
	}
	SPI1->DR = byte;
	// SPI_I2S_SendData(SPI2, byte);
	retry = 0;
	while (SPI_I2S_GetFlagStatus(SPI1, SPI_FLAG_RXNE) == RESET) 
	{
		if(++retry>200)return 0;
	}
	return SPI1->DR;
}



/******************************************************************************/
unsigned short ReadTLE5012B_1(unsigned short Comm)
{
	unsigned short u16Data;
	
	SPI2_CS1_L;
	SPIx_ReadWriteByte(Comm);
	SPI2_TX_OFF;
	__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();  //Twr_delay=130ns min
	u16Data = SPIx_ReadWriteByte(0xffff);
	
	SPI2_CS1_H;
	SPI2_TX_ON;
	return(u16Data);
}
/******************************************************************************/
//#endif

/******************************************************************************/
void MagneticSensor_Init(void)
{
#if M1_AS5600
	cpr=AS5600_CPR;
	angle_data_prev = I2C_getRawCount();  
#elif M1_TLE5012B
	cpr=TLE5012B_CPR;
	angle_data_prev = ReadTLE5012B_1(READ_ANGLE_VALUE)&0x7FFF;
#endif
	
	full_rotation_offset = 0;
	velocity_calc_timestamp=0;
}
/******************************************************************************/
float getAngle(void)
{
	float angle_data,d_angle;
	
#if M1_AS5600
	angle_data = I2C_getRawCount();
#elif M1_TLE5012B
	angle_data = ReadTLE5012B_1(READ_ANGLE_VALUE)&0x7FFF;
#endif
	
	// tracking the number of rotations 
	// in order to expand angle range form [0,2PI] to basically infinity
	d_angle = angle_data - angle_data_prev;
	// if overflow happened track it as full rotation
	if(fabs(d_angle) > (0.8*cpr) ) full_rotation_offset += d_angle > 0 ? -_2PI : _2PI; 
	// save the current angle value for the next steps
	// in order to know if overflow happened
	angle_data_prev = angle_data;
	// return the full angle 
	// (number of full rotations)*2PI + current sensor angle 
	return  (full_rotation_offset + ( angle_data / (float)cpr) * _2PI) ;
}
/******************************************************************************/
// Shaft velocity calculation
float getVelocity(void)
{
	unsigned long now_us;
	float Ts, angle_c, vel;

	// calculate sample time
	now_us = SysTick->VAL; //_micros();
	if(now_us<velocity_calc_timestamp)Ts = (float)(velocity_calc_timestamp - now_us)/9*1e-6;
	else
		Ts = (float)(0xFFFFFF - now_us + velocity_calc_timestamp)/9*1e-6;
	// quick fix for strange cases (micros overflow)
	if(Ts == 0 || Ts > 0.5) Ts = 1e-3;

	// current angle
	angle_c = getAngle();
	// velocity calculation
	vel = (angle_c - angle_prev)/Ts;

	// save variables for future pass
	angle_prev = angle_c;
	velocity_calc_timestamp = now_us;
	return vel;
}
/******************************************************************************/



