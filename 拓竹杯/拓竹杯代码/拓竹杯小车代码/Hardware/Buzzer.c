#include "stm32f10x.h"
#include "Buzzer.h"

/* 响和停各占 5 个 20 ms 周期。低电平驱动有源蜂鸣器。 */
static uint8_t FramesLeft;
static uint16_t BeepsLeft;//还要叫几声
static uint8_t Sounding;//现在是响还是静音（状态标记）

/* 将 PB15 配置为输出，上电先拉高电平，让蜂鸣器静音。 */
void Buzzer_Init(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
	GPIO_SetBits(GPIOB, GPIO_Pin_15);
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_15;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz;
	GPIO_Init(GPIOB, &GPIO_InitStructure);
}

/* 判断蜂鸣器是否仍在播放提示音或等待下一声，供动作开始前检查。 */
uint8_t Buzzer_IsBusy(void)
{
    /* 响声和间隔都占用计时帧，最后一次间隔结束后才允许启动机构。 */
    return FramesLeft != 0;
}

/* 把 Count 声提示加入队列，空闲时立即开始第一声。 */
void Buzzer_Play(uint8_t Count)
{
    /* 追加待播放次数。已有提示在播放时，后续提示等当前计时结束。 */
    BeepsLeft += Count;
    if (Count && !FramesLeft)
    {
        /* 立即播放第一声，并从待播放次数中扣除。 */
        GPIO_ResetBits(GPIOB, GPIO_Pin_15);
        Sounding = 1;
        BeepsLeft--;
        FramesLeft = 5;
    }
}

/* 每 20 ms 更新一次响声和间隔的计时，让主循环可以继续处理其他任务。 */
void Buzzer_Update(void)
{
    /* 空闲时直接返回，避免无符号计数从 */
    if (!FramesLeft || --FramesLeft)
        return;
    if (Sounding)
    {
        /* 当前声结束，拉高引脚静音并开始计时两声之间的间隔。 */
        GPIO_SetBits(GPIOB, GPIO_Pin_15);
        Sounding = 0;
        FramesLeft = 5;
    }
    else if (BeepsLeft)
    {
        /* 间隔已结束且仍有待响次数，开始下一声并重新计时。 */
        GPIO_ResetBits(GPIOB, GPIO_Pin_15);
        Sounding = 1;
        BeepsLeft--;
        FramesLeft = 5;
    }
}
