/**
 ******************************************************************************
 * @file           : Serial.c
 * @brief          : 串口配置
 ******************************************************************************
 * @attention
 *
 * Created By SUNS1T
 *
 * 功能:
 * 1、基础LL库串口发送，串口端口注册
 * 2、调试信息发送，在你发送的信息前面加上[Info]或[Warn]或[Error]，和在你发的信息后面添加\r\n,可以自定义发送等级，用函数Serial_SetLogLevel
 * 	  三个可调节单位#define LogInfo 3 
 *				   #define LogWarn 2 
 *				   #define LogError 1 
 *				   #define LogShutDown 0 
 * 3、可以实现自动发包只需要初始化包头，包头长度，在发送时添加数据个数、用于发送数据的数组还有功能位就行
 * 4、可以实现只添加包头就可以自动解析由上一项函数发送的数据包，数据统一存在一个数组里面，方便调取，不需要再写拆包程序(拆包与解包自带校验位)
 * 5、处理好的数据会直接放入float fRxData[8]; double dRxData[4]; int32_t iRxData[8];中
 * 
 * 迭代版本：
 * v1.0 
 * v2.0
 * v3.0
 * 当前版本：
 * v4.0 2025-10-13
 * v4.1.0Beta 2025-10-14 修复了一些bug
 * 
 * 配置示例：
 * 详见实例Cmake工程和main.c
 * 
 * 使用库：
 * stm32 LL库
 * stm32 标准库
 * 
 * 计划更新：
 * stm32标准库DMA版本
 * 支持配置大端序和小端序解码(目前不支持)
 * 
 * 移植教程：
 * 别忘了移植stm32f1xx_it.c里面的东西:(，抄一下stm32cubemx里面的配置就可以了
 ******************************************************************************
 */
#include "Serial.h"
//-------------RECIEVE CONFIGURE LIST-------------
uint8_t SetRxHeader[HeaderMAXLength] = {0xAA , 0x55};
//-------------RECIEVE CONFIGURE LIST-------------

/**
 * 函    数：电机设置地址
 * 参    数：  struct Emm42Motor *Motor 创建的电机实例对象
 *             NOWAddress 电机地址
 *             MultiMach 多机控制
 *             AccelerateMode 是否启用加速度模式
 * 返 回 值：无
 * 说    明：无
 */
void Serial_Registration(struct UltraSerial *Serial, USART_TypeDef *Port_)
{
	Serial->USARTPort = Port_;
}
//
void Serial_SendByte(struct UltraSerial *Serial, uint8_t Byte)
{
	// 等待发送缓冲区为空
	while (!LL_USART_IsActiveFlag_TXE(Serial->USARTPort))
		;
	// 发送数据
	LL_USART_TransmitData8(Serial->USARTPort, Byte);
}

void Serial_SendArray(struct UltraSerial *Serial, uint8_t *Array, uint16_t Length)
{
	uint16_t i;
	for (i = 0; i < Length; i++)
	{
		Serial_SendByte(Serial, Array[i]);
	}
}

void Serial_SendString(struct UltraSerial *Serial, char *String)
{
	uint8_t i;
	for (i = 0; String[i] != '\0'; i++)
	{
		Serial_SendByte(Serial, String[i]);
	}
}

uint32_t Serial_Pow(uint32_t X, uint32_t Y)
{
	uint32_t Result = 1;
	while (Y--)
	{
		Result *= X;
	}
	return Result;
}

void Serial_SendNumber(struct UltraSerial *Serial, uint32_t Number, uint8_t Length)
{
	uint8_t i;
	for (i = 0; i < Length; i++)
	{
		Serial_SendByte(Serial, Number / Serial_Pow(10, Length - i - 1) % 10 + '0');
	}
}

// 将单个数字转换为多个16进制数发送
void Serial_SendTranMoreToSingleByte(struct UltraSerial *Serial, uint32_t Num, int NumOfByte)
{
	int bytes;
	for (int i = NumOfByte - 1; i >= 1; i--)
	{
		bytes = (Num >> (8 * i)) & 0xFF;
		Serial_SendByte(Serial, bytes);
	}
	bytes = Num & 0xFF;
	Serial_SendByte(Serial, bytes);
}

// 检测和
uint8_t CalculateChecksum(uint8_t *data, uint8_t len)
{
	uint8_t sum = 0;
	for (uint8_t i = 0; i < len; i++)
	{
		sum += data[i];
	}
	return sum;
}
/*--------------串口发送及调试部分--------------*/
void Serial_Printf(struct UltraSerial *Serial, char *format, ...)
{
	char String[100];
	va_list arg;
	va_start(arg, format);
	vsprintf(String, format, arg);
	va_end(arg);
	Serial_SendString(Serial, String);
}

uint8_t Serial_GetRxFlag(struct UltraSerial *Serial)
{
	if (Serial->Serial_RxFlag == 1)
	{
		Serial->Serial_RxFlag = 0;
		return 1;
	}
	return 0;
}

void Serial_SetLogLevel(struct UltraSerial *Serial, int level)
{
	Serial->m_LogLevel = level;
}

void Serial_Info(struct UltraSerial *Serial, const char *message, ...) // 打印普通信息
{
	if (Serial->m_LogLevel == 3)
	{
		char String[100];
		va_list arg;
		va_start(arg, message);
		vsprintf(String, message, arg);
		va_end(arg);
		sprintf(Serial->SerialSendBuffer, "[Info]:%s\r\n", String); // 字符串拷贝
		Serial_Printf(Serial, Serial->SerialSendBuffer);
	}
}

void Serial_Warn(struct UltraSerial *Serial, const char *message, ...) // 打印警告信息
{
	if (Serial->m_LogLevel == 2)
	{
		char String[100];
		va_list arg;
		va_start(arg, message);
		vsprintf(String, message, arg);
		va_end(arg);
		sprintf(Serial->SerialSendBuffer, "[WARN]:%s\r\n", message); // 字符串拷贝
		Serial_Printf(Serial, Serial->SerialSendBuffer);
	}
}

void Serial_Error(struct UltraSerial *Serial, const char *message, ...) // 打印错误信息
{
	if (Serial->m_LogLevel == 1)
	{
		char String[100];
		va_list arg;
		va_start(arg, message);
		vsprintf(String, message, arg);
		va_end(arg);

		sprintf(Serial->SerialSendBuffer, "[ERROR]:%s\r\n", message); // 字符串拷贝
		Serial_Printf(Serial, Serial->SerialSendBuffer);
	}
}
/*--------------串口发送及调试部分--------------*/

