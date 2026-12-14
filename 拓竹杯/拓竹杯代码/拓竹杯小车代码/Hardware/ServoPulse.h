#ifndef SERVO_PULSE_H
#define SERVO_PULSE_H
#include <stdint.h>

typedef enum { SERVO_PLATFORM, SERVO_LADDER, SERVO_WINCH, SERVO_COUNT } ServoChannel;
void ServoPulse_Start(void);
void ServoPulse_Set(ServoChannel Channel, uint16_t WidthUs);
uint8_t ServoPulse_TakeFrame(void);
#endif
