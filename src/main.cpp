#define F_CPU 16000000UL
#include <avr/io.h>
#include <util/delay.h>
#include <stdlib.h>
#include <string.h>
#include "servo_control.h"
#include "ultra.h"

#define BAUD 9600
#define MYUBRR ((F_CPU / (BAUD * 16UL)) - 1)
#define RX_BUFFER_SIZE 32
#define SWEEP_STEP_DEG 2
#define SWEEP_STEP_DELAY_MS 40

typedef enum {
    CONTROL_MODE_MANUAL = 0,
    CONTROL_MODE_SWEEP = 1
} control_mode_t;

static volatile control_mode_t current_mode = CONTROL_MODE_MANUAL;
static uint8_t current_angle = 90;
static int8_t sweep_direction = 1;

void uart_init(unsigned int ubrr) {
    UBRR0H = (unsigned char)(ubrr >> 8);
    UBRR0L = (unsigned char)ubrr;
    UCSR0B = (1 << TXEN0) | (1 << RXEN0);
    UCSR0C = (1 << UCSZ01) | (1 << UCSZ00);
}

void uart_transmit(unsigned char data) {
    while (!(UCSR0A & (1 << UDRE0)));
    UDR0 = data;
}

void uart_print(const char* str) {
    while (*str) {
        uart_transmit(*str++);
    }
}

void process_serial_command(const char* cmd) {
    if (strncmp(cmd, "MODE,MANUAL", 11) == 0) {
        current_mode = CONTROL_MODE_MANUAL;
        uart_print("OK,MANUAL\r\n");
    } else if (strncmp(cmd, "MODE,SWEEP", 10) == 0) {
        current_mode = CONTROL_MODE_SWEEP;
        uart_print("OK,SWEEP\r\n");
    }
}

void process_serial_input(void) {
    static char rx_buffer[RX_BUFFER_SIZE];
    static uint8_t index = 0;

    while (UCSR0A & (1 << RXC0)) {
        char c = (char)UDR0;
        if (c == '\r' || c == '\n') {
            if (index > 0) {
                rx_buffer[index] = '\0';
                process_serial_command(rx_buffer);
                index = 0;
            }
        } else if (index < RX_BUFFER_SIZE - 1) {
            rx_buffer[index++] = c;
        } else {
            index = 0;
        }
    }
}

static void delay_ms_poll_serial(uint16_t ms) {
    while (ms--) {
        process_serial_input();
        _delay_ms(1);
    }
}

static void emit_reading(uint8_t angle, int32_t distance, char* buffer) {
    uart_print("P,");
    utoa(angle, buffer, 10);
    uart_print(buffer);
    uart_print(",");
    if (distance < 0) {
        uart_print("-1");
    } else {
        itoa((int)distance, buffer, 10);
        uart_print(buffer);
    }
    uart_print("\r\n");
}

int main(void) {
    uart_init(MYUBRR);
    hc_sr04_init();
    servo_init();
    adc_init();

    char buffer[16];
    uart_print("READY\r\n");

    while (1) {
        process_serial_input();

        uint8_t angle;

        if (current_mode == CONTROL_MODE_MANUAL) {
            uint16_t adc_value = readPotentiometer_raw(0);
            angle = convertPotToDegrees(adc_value);
            current_angle = angle;
            writeToServo(angle);

            int32_t distance = ultrasonic_read_cm();
            emit_reading(angle, distance, buffer);
            delay_ms_poll_serial(80);
        } else {
            int16_t next = (int16_t)current_angle + ((int16_t)SWEEP_STEP_DEG * sweep_direction);
            if (next >= 180) {
                next = 180;
                sweep_direction = -1;
            } else if (next <= 0) {
                next = 0;
                sweep_direction = 1;
            }
            current_angle = (uint8_t)next;
            angle = current_angle;
            writeToServo(angle);

            int32_t distance = ultrasonic_read_cm();
            emit_reading(angle, distance, buffer);
            delay_ms_poll_serial(SWEEP_STEP_DELAY_MS);
        }
    }
}
