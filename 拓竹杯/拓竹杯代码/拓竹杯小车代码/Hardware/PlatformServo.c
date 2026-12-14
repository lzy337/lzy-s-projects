#include "ServoPulse.h"
#include "PlatformServo.h"

#define PLATFORM_DIRECTION     -1     //正反转，将 1 改为 -1
#define PLATFORM_CENTER_US     1500  //水平安装时的位置舵机中位
#define PLATFORM_MIN_US        1000
#define PLATFORM_MAX_US        2000
#define PLATFORM_MAX_STEP_US   8     //每 20 ms 最大脉宽变化

static int16_t PulseUs;

/* PA0 接平台位置舵机，启动前先设为中位。 */
void PlatformServo_Init(void)
{
    /* 从中位脉宽开始累加修正量，初始化等待期间维持这个位置。 */
    PulseUs = PLATFORM_CENTER_US;
    ServoPulse_Set(SERVO_PLATFORM, PulseUs);
}

/* 输入为平台的实测俯仰角（0.1 度）。偏差越大，每次修正越多。 */
void PlatformServo_Level(int16_t PitchTenths)
{
	int16_t Step;
	/* 读数单位为 */
	if (PitchTenths >= -5 && PitchTenths <= 5)
		return;                        //死区设计：避免舵机在水平附近因微小噪声频繁修正，产生抖动或来回摆动
	/* 例如偏差为 */
	Step = PitchTenths / 5;      //步长
	if (Step > PLATFORM_MAX_STEP_US)
		Step = PLATFORM_MAX_STEP_US;
	if (Step < -PLATFORM_MAX_STEP_US)
		Step = -PLATFORM_MAX_STEP_US;     //限制单次修正的最大步长，防止一次调整过猛。

	/* 方向系数决定正倾角时增大还是减小脉宽，随后限制累计脉宽的上下限。 */
	PulseUs -= PLATFORM_DIRECTION * Step;   //调整当前舵机的脉冲宽度以调整角度
	if (PulseUs < PLATFORM_MIN_US)
		PulseUs = PLATFORM_MIN_US;
	if (PulseUs > PLATFORM_MAX_US)
		PulseUs = PLATFORM_MAX_US;     //避免超出机械行程，防止堵转或损坏舵机
	ServoPulse_Set(SERVO_PLATFORM, PulseUs);   //下一帧按新的脉宽输出
}
