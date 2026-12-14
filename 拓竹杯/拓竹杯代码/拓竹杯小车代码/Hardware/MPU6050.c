#include "stm32f10x.h"
#include "MPU6050.h"
#include "Delay.h"
#include <math.h>

/* 软件 I2C：PB10 接 SCL，PB11 接 SDA，两线均上拉到 3.3V。 */
#define SCL GPIO_Pin_10
#define SDA GPIO_Pin_11
#define MPU_WRITE 0xD0       //AD0 接地，7 位地址 0x68
#define PITCH_USE_Y 0        //沿 X 箭头测量；若 Y 箭头沿梯子方向，改为 1
#define PITCH_SIGN  1        //安装方向相反时改为 -1

/* 设置 I²C 时钟线或数据线的电平，并留出电平稳定时间。 */
static void BusPin(uint16_t Pin, uint8_t High)
{
	/* 开漏引脚写 */
	GPIO_WriteBit(GPIOB, Pin, High ? Bit_SET : Bit_RESET);
	Delay_us(5);
}

/* 在时钟线为高时拉低数据线，通知 MPU6050 开始一次通信。 */
static void Start(void)
{
	/* 先释放两条线，再让 */
	BusPin(SDA, 1);
	BusPin(SCL, 1);
	BusPin(SDA, 0);
	BusPin(SCL, 0);
}

/* 在时钟线为高时释放数据线，结束本次 I²C 通信。 */
static void Stop(void)
{
	/* 先让数据线为低，升高时钟后释放数据线，形成停止条件。 */
	BusPin(SDA, 0);
	BusPin(SCL, 1);
	BusPin(SDA, 1);
}

/* 发送一字节，第九个时钟释放 SDA，让 MPU 回应。 */
static uint8_t Send(uint8_t Byte)
{
	uint8_t i, Ack;
	/* 先发送最高位，每产生一个时钟就左移一次，把下一位送到最高位。 */
	for (i = 0; i < 8; i ++)
	{
		BusPin(SDA, Byte & 0x80);
		BusPin(SCL, 1);
		BusPin(SCL, 0);
		Byte <<= 1;
	}
	/* 第九个时钟由从机控制 */
	BusPin(SDA, 1);
	BusPin(SCL, 1);
	Ack = GPIO_ReadInputDataBit(GPIOB, SDA) == 0;
	BusPin(SCL, 0);
	return Ack;
}

/* 从 MPU6050 读取一个字节，最后一个字节读完后发送非应答。 */
static uint8_t Receive(uint8_t Last)
{
	uint8_t i, Byte = 0;
	/* 释放 */
	BusPin(SDA, 1);
	for (i = 0; i < 8; i ++)
	{
		BusPin(SCL, 1);
		Byte = (Byte << 1) | GPIO_ReadInputDataBit(GPIOB, SDA);
		BusPin(SCL, 0);
	}
	/* 还要继续读取时拉低 */
	BusPin(SDA, Last);   //最后一个字节返回 NACK
	BusPin(SCL, 1);
	BusPin(SCL, 0);
	return Byte;
}

/* 向指定寄存器写入一个配置值，地址和数据都得到应答时返回 1。 */
static uint8_t WriteReg(uint8_t Reg, uint8_t Value)
{
	uint8_t Ok;
	Start();
	/* 顺序发送器件写地址、寄存器地址和数值。任一步未应答就停止后续发送。 */
	Ok = Send(MPU_WRITE) && Send(Reg) && Send(Value);
	Stop();
	return Ok;
}

/* 从指定寄存器开始连续读取 Count 个字节，存入 Data 数组。 */
static uint8_t ReadRegs(uint8_t Reg, uint8_t *Data, uint8_t Count)
{
	uint8_t i, Ok;
	/* 先用写地址选中起始寄存器，随后重复起始并把地址最低位置 */
	Start();
	Ok = Send(MPU_WRITE) && Send(Reg);
	if (Ok)
	{
		Start();
		Ok = Send(MPU_WRITE | 1);
	}
	if (Ok)
	{
		/* 从机自动递增寄存器地址，循环把连续字节按顺序存入数组。 */
		for (i = 0; i < Count; i ++)
			Data[i] = Receive(i == Count - 1);
	}
	Stop();
	return Ok;
}

/* 配置 PB10 和 PB11 为开漏输出，准备软件 I²C 通信。首次读取时再唤醒传感器。 */
void MPU6050_Init(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;
	/* 先释放两条总线，再配置开漏模式，以便主机和传感器轮流控制 */
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
	GPIO_SetBits(GPIOB, SCL | SDA);
	GPIO_InitStructure.GPIO_Pin = SCL | SDA;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_OD;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz;
	GPIO_Init(GPIOB, &GPIO_InitStructure);
}

/* 返回 1 时 Tenths 为上下倾角，单位 0.1 度；返回 0 时显示无数据。 */
uint8_t MPU6050_ReadPitch(int16_t *Tenths)
{
	static uint8_t Ready;
	uint8_t Data[6];
	float X, Y, Z, Pitch;
	if (!Ready)
	{
		/* 先核对器件身份，再唤醒芯片，设置加速度量程为正负 */
		Ready = ReadRegs(0x75, Data, 1) && Data[0] == 0x68 &&
		        WriteReg(0x6B, 0x01) && WriteReg(0x1C, 0) && WriteReg(0x1A, 0x04);
		return 0;       //等待下一次刷新，让唤醒和滤波生效
	}
	/* 从 */
	if (!ReadRegs(0x3B, Data, 6))
	{
		Ready = 0;
		return 0;
	}
	/* 每轴高字节在前，拼成 */
	X = (int16_t)((Data[0] << 8) | Data[1]);
	Y = (int16_t)((Data[2] << 8) | Data[3]);
	Z = (int16_t)((Data[4] << 8) | Data[5]);
	/* 三轴同时为零时无法判断重力方向，本次数据作废。 */
	if (X == 0 && Y == 0 && Z == 0)
		return 0;
#if PITCH_USE_Y
	/* 安装方向选 */
	Pitch = atan2f(Y, sqrtf(X * X + Z * Z));
#else
	/* 默认沿 */
	Pitch = atan2f(X, sqrtf(Y * Y + Z * Z));
#endif
	/* 180 */
	Pitch *= PITCH_SIGN * 572.9578f;   //弧度换算为十分之一度
	*Tenths = (int16_t)(Pitch + (Pitch >= 0 ? 0.5f : -0.5f));
	return 1;
}
