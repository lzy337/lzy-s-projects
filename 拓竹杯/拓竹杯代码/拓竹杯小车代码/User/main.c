#include "stm32f10x.h"
#include "Motor.h"
#include "WiFi.h"
#include "LadderServo.h"
#include "WinchServo.h"
#include "PlatformServo.h"
#include "ServoPulse.h"
#include "MPU6050.h"
#include "OLED.h"
#include "LED.h"
#include "Buzzer.h"

/* Keil Watch：有效标志为 1 时，倾角值除以 10 即为屏幕上的度数。 */
volatile int16_t MPU_PitchTenths;
volatile uint8_t MPU_PitchValid;

typedef enum { ACTION_IDLE, ACTION_WARNING, ACTION_MOVING } ActionState;

/* 每个机构单独提示。提示期间继续接收手机数据，按最新目标执行。 */
static ActionState UpdateAction(ActionState State, uint8_t (*NeedsMotion)(void),
                                uint8_t (*MoveOneFrame)(void))
{
    /* 空闲时调用对应机构的 */
    if (State == ACTION_IDLE && NeedsMotion())
    {
        Buzzer_Play(3);
        return ACTION_WARNING;
    }
    /* 等蜂鸣器队列播放完再进入运动状态。等待期间主循环仍可接收新目标。 */
    if (State == ACTION_WARNING && !Buzzer_IsBusy())
        State = ACTION_MOVING;
    /* 每帧调用一次机构的更新函数。返回 */
    if (State == ACTION_MOVING && !MoveOneFrame())
    {
        Buzzer_Play(1);
        return ACTION_IDLE;
    }
    return State;
}

/* 初始化小车各模块，循环处理蓝牙行驶指令，并按舵机帧更新动作、调平和显示。 */
int main(void)
{
	int8_t Speed = 50;                      //低速档：正转和反转 占空比
	WiFi_DriveCommand Command;
	uint8_t DisplayFrames = 0;
	uint8_t WasRunning = 0, Running;
    ActionState LadderState = ACTION_IDLE, WinchState = ACTION_IDLE;
	uint16_t MaxPitch = 0, ShownMax = 0;
	uint16_t MaxDisplayFramesLeft = 300;  // 300 个 20 ms 周期后显示最大倾角
	uint16_t Magnitude;
	int16_t Pitch = 0;
	uint8_t PitchValid;
	uint8_t ZeroFramesLeft = 250;           //250 个 20 ms 周期，共 5 秒
	WiFi_DriveCommand LastCommand = WIFI_STOP;  //上电时电机处于停止状态

	/*模块初始化*/
	/* 先让绿灯亮、蜂鸣器静音、电机停止，再初始化显示屏。 */
	LED_Init();
	Buzzer_Init();
	Motor_Init();
	OLED_Init();
	/* 先写三行固定文字和初始值，以后只刷新有变化的字段。 */
	OLED_ShowString(1, 1, "State: ");
	OLED_ShowRunState(0);
	OLED_ShowString(2, 1, "Tilt: +00.0 deg");
	MPU6050_Init();
	/* 先为三路舵机填好初始脉宽。蓝牙完成中断分组后，再启动 */
	LadderServo_Init();
	PlatformServo_Init();
	WinchServo_Init();
	WiFi_Init();
    ServoPulse_Start();

	while (1)
	{ 
		/* 每帧只处理一次计时任务，避免主循环跑得越快，舵机就走得越快。 */
		if (ServoPulse_TakeFrame())
		{
			/* 每个 20 ms 舵机帧执行一次。 */
			Buzzer_Update();
			WiFi_Update20ms();
            /* 两个机构各自保存状态，分别传入判断目标和推进动作的函数。 */
            LadderState = UpdateAction(LadderState, LadderServo_NeedsMotion, LadderServo_Update);
            WinchState = UpdateAction(WinchState, WinchServo_NeedsMotion, WinchServo_Update);
            /* 任一机构正在预警或运动就显示 */
            Running = LadderState != ACTION_IDLE || WinchState != ACTION_IDLE;
			if (Running != WasRunning)
			{
				LED_SetRunning(Running);
				
				OLED_ShowRunState(Running);
				WasRunning = Running;
			}
			/* 前 5 秒保持中位，随后开始调平和记录峰值。 */
			PitchValid = MPU6050_ReadPitch(&Pitch);
			if (PitchValid && ZeroFramesLeft == 0)
				{
				PlatformServo_Level(Pitch);
				/* 初始化结束后，每 20 ms 记录一次偏离水平的幅度，单位为 0.1 度。 */
				Magnitude = Pitch < 0 ? -Pitch : Pitch;
				if (Magnitude > MaxPitch)
					MaxPitch = Magnitude;
			}
			if (ZeroFramesLeft > 0)
				ZeroFramesLeft --;
			/* 前 6 秒第三行留空，首次显示时填入已记录的最大值。 */
			if (MaxDisplayFramesLeft > 0 && --MaxDisplayFramesLeft == 0)
				OLED_ShowString(3, 1, "Max:  00.0 deg");
			if (++DisplayFrames >= 10)      //每 200 ms 刷新一次倾角
			{
				DisplayFrames = 0;
				if (ZeroFramesLeft == 0)
				{
					/* Watch */
					MPU_PitchValid = PitchValid;
					if (PitchValid)
						MPU_PitchTenths = Pitch;
					OLED_ShowPitch(PitchValid, Pitch);
					/* 第三行显示后，只刷新变化的数字。 */
					if (MaxDisplayFramesLeft == 0 && ShownMax != MaxPitch)
					{
						OLED_ShowMaxPitch(MaxPitch);
						ShownMax = MaxPitch;
					}
				}
			}
		}
		/* 行驶指令在帧判断之外处理，松开按键后无需等待下一帧即可停车。 */
		Command = WiFi_GetDriveCommand();   //读取手机最近发来的行驶指令
		if (Command != LastCommand)         //指令发生变化时，才需要重新设置电机
		{
			if (Command == WIFI_FORWARD)    //按下按钮 1
			{
				Motor_SetSpeed(Speed);      //正数表示正转，例如 30
			}
			else if (Command == WIFI_REVERSE)   //按下按钮 2
			{
				Motor_SetSpeed(-Speed);     //负数表示反转，例如 -30
			}
			else                            //松开按钮
			{
				Motor_SetSpeed(0);          //关闭驱动
			}
			LastCommand = Command;          //记住刚刚执行的指令
		}
	}
}
