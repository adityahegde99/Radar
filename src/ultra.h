#ifndef ULTRASONIC_H
#define ULTRASONIC_H

#include <avr/io.h>
#include <stdint.h>

#define TRIG_PIN PD2
#define ECHO_PIN PD5

void hc_sr04_init(void);
uint32_t get_echo_duration(void);
int32_t ultrasonic_read_cm(void);

#endif
