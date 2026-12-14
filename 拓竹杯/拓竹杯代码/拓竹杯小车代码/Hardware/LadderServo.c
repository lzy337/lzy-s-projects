#include "ServoPulse.h"
#include "LadderServo.h"

/* 梯子两端的脉宽（微秒）。先用厂家例程的 1000 微秒作为放下位置。
   沿用原来每度 12 微秒的比例，80 度对应 1960 微秒，实际角度需装机标定。 */
#define LADDER_LOWERED_PULSE_US  1000
#define LADDER_RAISED_PULSE_US   1960

static volatile uint8_t TargetAngle;    //手机要求的目标角度，初始为 0 度
static uint8_t CurrentAngle;            //当前输出给舵机的指令角度

/**
  * 函    数：初始化抬梯子舵机，信号线接 PA1
  */
void LadderServo_Init(void)
{
    /* 放下位置对应角度零点，将该位置的脉宽交给 PA1 输出。 */
    ServoPulse_Set(SERVO_LADDER, LADDER_LOWERED_PULSE_US);
}

/**
  * 函    数：设置梯子的目标角度，范围为 0 到 80 度
  */
void LadderServo_SetTargetAngle(uint8_t Angle)
{
	/* 只有目标在允许的行程内才更新，舵机在后续各帧逐步移动。 */
	if (Angle <= LADDER_MAX_ANGLE)
	{
		TargetAngle = Angle;
	}
}

/**
  * 函    数：读取手机设定的抬梯目标角度
  * 说    明：返回值以度为单位，表示目标位置。
  */
uint8_t LadderServo_GetTargetAngle(void)
{
	/* 返回手机设定值，滑杆移动时它可能领先于当前指令角度。 */
	return TargetAngle;
}

/* 当前指令角度与目标角度不同时返回 1。 */
uint8_t LadderServo_NeedsMotion(void)
{
    /* 两个角度不同就需要启动动作提示，重复发送相同位置不会重复启动。 */
    return CurrentAngle != TargetAngle;
}

/* 每帧向目标调整 1 度并更新 PA1 脉宽，已经到达目标时返回 0。 */
uint8_t LadderServo_Update(void)
{
	uint8_t Angle;
	/* 先复制中断写入的目标，本帧的正反向判断使用同一份数值。 */
	Angle = TargetAngle;
	/* 每帧只增减 1 度，达到目标后结束动作。 */
	if (CurrentAngle < Angle)
	{
		CurrentAngle ++;
	}
	else if (CurrentAngle > Angle)
	{
		CurrentAngle --;
	}
	else
	{
		return 0;
	}
	/* 在放下和举升两个脉宽之间，按当前角度线性换算。 */
	/* 当前角度占最大角度的比例，就是脉宽在两个端点之间所占的比例。 */
	ServoPulse_Set(SERVO_LADDER, LADDER_LOWERED_PULSE_US +
		(LADDER_RAISED_PULSE_US - LADDER_LOWERED_PULSE_US) * CurrentAngle / LADDER_MAX_ANGLE);
	return 1;
}
