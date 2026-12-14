#include "stm32f10x.h"
#include "ServoPulse.h"

/* 厂家每路占 2500 us。三路依次发脉冲，剩余五个空时隙合并等待。 */
#define SLOT_US 2500U
#define FRAME_US 20000U
static const uint16_t Pins[SERVO_COUNT] = {GPIO_Pin_0, GPIO_Pin_1, GPIO_Pin_2};
static volatile uint16_t Width[SERVO_COUNT];
static volatile uint8_t FrameReady;
static uint8_t Channel;
static uint8_t High;
static uint16_t ActiveWidth;

/* 三个模块在启动前各写入初始值，运行中修改在对应的下一次脉冲生效。 */
void ServoPulse_Set(ServoChannel Output, uint16_t WidthUs)
{
    /* 各通道独立保存高电平时间，单位为微秒。中断在该通道开始时读取。 */
    Width[Output] = WidthUs;
}

/* 配置三个舵机的信号引脚，启动 TIM2 中断，依次输出控制脉冲。 */
void ServoPulse_Start(void)
{
    GPIO_InitTypeDef PinsInit;
    TIM_TimeBaseInitTypeDef Timer;
    NVIC_InitTypeDef Interrupt;
    /* GPIOA */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);
    PinsInit.GPIO_Pin = GPIO_Pin_0 | GPIO_Pin_1 | GPIO_Pin_2;
    PinsInit.GPIO_Mode = GPIO_Mode_Out_PP;
    PinsInit.GPIO_Speed = GPIO_Speed_50MHz;
    /* 先将三路输出锁存为低，再切换为推挽输出，避免初始化时产生额外高电平。 */
    GPIO_ResetBits(GPIOA, PinsInit.GPIO_Pin);
    GPIO_Init(GPIOA, &PinsInit);

    /* 72 */
    TIM_TimeBaseStructInit(&Timer);
    Timer.TIM_Prescaler = 72 - 1;
    Timer.TIM_Period = SLOT_US - 1;
    TIM_TimeBaseInit(TIM2, &Timer);
    /* 关闭自动重装预装载，使中断刚写入的时间立即用于当前计数周期。 */
    TIM_ARRPreloadConfig(TIM2, DISABLE);
    TIM_ClearITPendingBit(TIM2, TIM_IT_Update);
    /* 定时器抢占优先级为 */
    Interrupt.NVIC_IRQChannel = TIM2_IRQn;
    Interrupt.NVIC_IRQChannelPreemptionPriority = 0;
    Interrupt.NVIC_IRQChannelSubPriority = 0;
    Interrupt.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&Interrupt);
    TIM_ITConfig(TIM2, TIM_IT_Update, ENABLE);
    TIM_Cmd(TIM2, ENABLE);
}

/* 交替产生脉冲的上升沿和下降沿，按当前脉宽设置下次中断时间。 */
void TIM2_IRQHandler(void)
{
    uint16_t DelayUs;
    /* 清除本次更新标志，High */
    TIM_ClearITPendingBit(TIM2, TIM_IT_Update);
    if (!High)
    {
        /* 保存本次脉宽快照，避免主循环中途修改目标影响本次高低电平总时长。 */
        ActiveWidth = Width[Channel];
        GPIO_SetBits(GPIOA, Pins[Channel]);
        DelayUs = ActiveWidth;
        High = 1;
        /* 只有 */
        if (Channel == 0)
            FrameReady = 1;
    }
    else
    {
        /* 拉低引脚。例如高电平持续 */
        GPIO_ResetBits(GPIOA, Pins[Channel]);
        DelayUs = SLOT_US - ActiveWidth;
        High = 0;
        /* 三路占用 */
        if (++Channel == SERVO_COUNT)
        {
            Channel = 0;
            DelayUs += FRAME_US - SERVO_COUNT * SLOT_US;
        }
    }
    /* 写入下次中断前的计数上限，计数范围从 */
    TIM_SetAutoreload(TIM2, DelayUs - 1);
}

/* 主循环只在完整帧开始时处理一次动作，不使用各时隙的更新标志。 */
uint8_t ServoPulse_TakeFrame(void)
{
    uint32_t Mask = __get_PRIMASK();
    uint8_t Ready;
    /* 暂时屏蔽中断，让读取和清零连续完成，随后恢复进入函数前的中断状态。 */
    __disable_irq();
    Ready = FrameReady;
    FrameReady = 0;
    __set_PRIMASK(Mask);
    return Ready;
}
