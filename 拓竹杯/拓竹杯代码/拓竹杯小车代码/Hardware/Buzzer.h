#ifndef BUZZER_H
#define BUZZER_H
#include <stdint.h>
uint8_t Buzzer_IsBusy(void);
void Buzzer_Init(void);
void Buzzer_Play(uint8_t Count);
void Buzzer_Update(void);
#endif
