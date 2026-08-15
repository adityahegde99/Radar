#include "servo_control.h"

#define F_CPU 16000000UL
#include <avr/io.h>
#include <util/delay.h>
#define SERVO_PIN PB1

void servo_init(void) {
    DDRB |= (1 << SERVO_PIN);

    TCCR1A = (1 << COM1A1) | (1 << WGM11);
    TCCR1B = (1 << WGM13) | (1 << WGM12) | (1 << CS11);

    ICR1 = 39999;

    writeToServo(90);
}

void writeToServo(uint8_t angle) {
    if (angle > 180) angle = 180;

    angle = (uint8_t)(180 - angle);

    uint16_t pulse_ticks = 2000 + ((uint32_t)angle * 2000UL / 180UL);
    OCR1A = pulse_ticks;
}

void adc_init(void) {
    ADMUX = (1 << REFS0);
    ADCSRA = (1 << ADEN) | (1 << ADPS2) | (1 << ADPS1) | (1 << ADPS0);
}

uint16_t readPotentiometer_raw(uint8_t channel) {
    ADMUX = (ADMUX & 0xF0) | (channel & 0x0F);
    ADCSRA |= (1 << ADSC);
    while (ADCSRA & (1 << ADSC));
    return ADC;
}

uint8_t convertPotToDegrees(uint16_t adc_value) {
    if (adc_value > 1023) adc_value = 1023;
    return (uint8_t)(((uint32_t)adc_value * 180UL) / 1023UL);
}
