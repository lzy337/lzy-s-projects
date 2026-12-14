#include "ServoPulse.h"
#include "WinchServo.h"

/* 首次调试先校准停止脉宽，再选低速脉宽，最后分别实测两个方向每圈用时。 */
#define WINCH_STOP_US        1500
#define WINCH_WIND_US        1950   //收线脉宽（微秒）
#define WINCH_UNWIND_US      1050   //放线脉宽（微秒）
/* 每圈用时随旋转方向对调，实际带载用时需重新核对。 */
#define WIND_MS_PER_TURN     2200   //收线每圈 2.2 秒
#define UNWIND_MS_PER_TURN   2600   //放线每圈 2.6 秒

static volatile uint8_t TargetTenths;
static float Position;  // 从上电起点估算的圈数

/* 比较估算圈数和手机目标圈数，判断卷绳是否需要启动。 */
uint8_t WinchServo_NeedsMotion(void)
{
    /* 目标以十分之一圈保存，除以 */
    return Position != TargetTenths / 10.0f;
}

/* PA2 接卷绳舵机，上电从停止脉宽开始。 */
void WinchServo_Init(void)
{
    /* 输出停止脉宽，程序把上电时卷轮所在的位置记作零圈。 */
    ServoPulse_Set(SERVO_WINCH, WINCH_STOP_US);
}

/* 绝对目标：例如 35 表示距上电起点 3.5 圈。 */
void WinchServo_SetTarget(uint8_t Tenths)
{
	/* 按键和滑杆共用此入口。越界时保留上一个有效目标。 */
	if (Tenths <= WINCH_MAX_TENTHS)
	{
		TargetTenths = Tenths;
	}
}


/* 每 20 ms 调用一次。根据上一条转速指令估算行程，再决定下一帧的方向。 */
uint8_t WinchServo_Update(void)
{
	
	static float PreviousTarget;
	static int8_t Direction;               //1 收线，-1 放线，0 停止
	float Target = TargetTenths / 10.0f;

	/* 先结算上一帧的移动量。收线每帧增加 */
	if (Direction > 0)
	{
		Position += 20.0f / WIND_MS_PER_TURN;
		/* 一帧可能跨过目标，达到上一次目标时把估算值截到目标，避免反复换向。 */
		if (Position >= PreviousTarget)
			Position = PreviousTarget;
	}
	else if (Direction < 0)
	{
		/* 放线使圈数减少。两个方向转速可能不同，所以单独使用放线标定时间。 */
		Position -= 20.0f / UNWIND_MS_PER_TURN;
		if (Position <= PreviousTarget)
			Position = PreviousTarget;
	}

	/* 根据最新目标决定下一帧方向，允许滑杆在运行中改变目标。 */
	if (Target > Position)
	{
		Direction = 1;
		ServoPulse_Set(SERVO_WINCH, WINCH_WIND_US);
	}
	else if (Target < Position)
	{
		Direction = -1;
		ServoPulse_Set(SERVO_WINCH, WINCH_UNWIND_US);
	}
	else
	{
		/* 估算位置已到目标，发送停止脉宽，同时停止累计圈数。 */
		Direction = 0;
		ServoPulse_Set(SERVO_WINCH, WINCH_STOP_US);
	}
	/* 保存本帧目标供下一次结算使用，返回值告诉主循环是否还在运行。 */
	PreviousTarget = Target;
	return Direction != 0;
}
