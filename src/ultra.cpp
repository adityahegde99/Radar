#include <util/delay.h>
#include "ultra.h"

void hc_sr04_init(void) {
    DDRD |= (1 << TRIG_PIN);
    DDRD &= ~(1 << ECHO_PIN);
    PORTD &= ~(1 << TRIG_PIN);
}

uint32_t get_echo_duration(void) {
    PORTD |= (1 << TRIG_PIN);
    _delay_us(10);
    PORTD &= ~(1 << TRIG_PIN);

    uint32_t timeout = 40000;
    while (!(PIND & (1 << ECHO_PIN))) {
        if (--timeout == 0) return 0;
    }

    uint32_t duration = 0;
    while (PIND & (1 << ECHO_PIN)) {
        _delay_us(1);
        duration++;
        if (duration > 30000) break;
    }

    return duration;
}

int32_t ultrasonic_read_cm(void) {
    uint32_t duration = get_echo_duration();
    uint32_t distance_cm = duration / 58;

    if (duration == 0 || distance_cm > 400) {
        return -1;
    }

    return (int32_t)distance_cm;
}
