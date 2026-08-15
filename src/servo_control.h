#ifndef SERVO_POTENTIOMETER_H
#define SERVO_POTENTIOMETER_H

#include <avr/io.h>
#include <stdint.h>

#define SERVO_PIN PB1

void servo_init(void);
void writeToServo(uint8_t angle);
void adc_init(void);
uint16_t readPotentiometer_raw(uint8_t channel);
uint8_t convertPotToDegrees(uint16_t adc_value);

#endif
