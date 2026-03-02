#define F_CPU 1000000UL
#include <avr/io.h>
#include <util/delay.h>
#include <stdlib.h>

#define SEGMENT_PORT PORTD
#define SEGMENT_DDR DDRD

#define DIGIT_PORT PORTC
#define DIGIT_DDR DDRC

#define LED_PORT PORTB
#define LED_DDR DDRB


const uint8_t segment_map[17] = {
	~0b00111111, // 0
	~0b00000110, // 1
	~0b01011011, // 2
	~0b01001111, // 3
	~0b01100110, // 4
	~0b01101101, // 5
	~0b01111101, // 6
	~0b00000111, // 7
	~0b01111111, // 8
	~0b01101111, // 9
	~0b00111001, // 10: C
	~0b01110111, // 11: A
	~0b01101101, // 12: S
	~0b01110110, // 13: H
	~0b01000000, // 14: -
	~0b00111000, // 15: L
	~0b00111111  // 16: O
};

uint8_t values[4] = {0, 0, 0, 0};
uint16_t saldo = 500;

void init_ports() {
	SEGMENT_DDR = 0x7F;
	SEGMENT_PORT = 0x7F;

	DIGIT_DDR |= 0x0F;
	DIGIT_PORT = 0x0F;

	LED_DDR |= 0x07;
	LED_PORT &= ~0x07;

	DDRB |= (1 << PB3) | (1 << PB5);
	PORTB |= (1 << PB3) | (1 << PB5);

	DDRB &= ~(1 << PB4);
	PORTB |= (1 << PB4);

	
	DDRB &= ~(1 << PB7);    
	PORTB |= (1 << PB7);    
}

void show_digit(uint8_t position, uint8_t digit) {
	if (position >= 4 || digit >= sizeof(segment_map)) return;

	SEGMENT_PORT = segment_map[digit];
	DIGIT_PORT = ~(1 << position) & 0x0F;

	_delay_ms(3);

	DIGIT_PORT = 0x0F;
}

void update_display() {
	for (uint8_t i = 0; i < 4; i++) {
		show_digit(i, values[3 - i]);
	}
}

uint8_t all_digits_equal() {
	for (uint8_t i = 1; i < 4; i++) {
		if (values[i] != values[0]) return 0;
	}
	return 1;
}

void roll_number_with_shifted_stop(uint16_t total_duration_ms, uint16_t step_delay_ms) {
	uint16_t elapsed = 0;
	uint16_t stop_time[4] = {
		total_duration_ms - 6000,
		total_duration_ms - 4000,
		total_duration_ms - 2000,
		total_duration_ms
	};

	while (elapsed < total_duration_ms) {
		for (uint8_t i = 0; i < 4; i++) {
			if (elapsed < stop_time[i]) {
				values[i] = rand() % 10;
			}
		}

		for (uint16_t j = 0; j < step_delay_ms / 3; j++) {
			update_display();
			_delay_ms(3);
		}

		elapsed += step_delay_ms;
	}
}

void show_scrolling_cash_and_blink_leds(uint16_t duration_ms, uint16_t led_blink_delay_ms) {
	const uint8_t cash_letters[4] = {10, 11, 12, 13};

	int8_t pos = -3;
	uint16_t elapsed = 0;
	uint16_t led_timer = 0;
	uint16_t scroll_timer = 0;
	uint8_t leds_on = 0;

	while (elapsed < duration_ms) {
		if (led_timer >= led_blink_delay_ms) {
			leds_on = !leds_on;
			led_timer = 0;

			if (leds_on) {
				LED_PORT |= 0x07;
				} else {
				LED_PORT &= ~0x07;
			}
		}

		if (scroll_timer >= 1500) {
			scroll_timer = 0;
			pos++;
			if (pos > 4) pos = -3;
		}

		for (uint8_t i = 0; i < 4; i++) {
			int8_t index = i + pos;
			if (index < 0 || index > 3) {
				show_digit(i, 14);
				} else {
				show_digit(i, cash_letters[3 - index]);
			}
		}

		_delay_ms(10);
		elapsed += 10;
		led_timer += 10;
		scroll_timer += 10;
	}

	LED_PORT &= ~0x07;
}

uint8_t is_play_button_pressed() {
	PORTB &= ~(1 << PB3);
	_delay_ms(1);
	uint8_t pressed = !(PINB & (1 << PB4));
	PORTB |= (1 << PB3);
	return pressed;
}

uint8_t is_saldo_button_pressed() {
	PORTB &= ~(1 << PB5);
	_delay_us(1);
	uint8_t pressed = !(PINB & (1 << PB4));
	PORTB |= (1 << PB5);
	return pressed;
}

uint8_t is_add_saldo_button_pressed() {
	return !(PINB & (1 << PB7));
}

void display_saldo(uint16_t num) {
	values[0] = (num / 1000) % 10;
	values[1] = (num / 100) % 10;
	values[2] = (num / 10) % 10;
	values[3] = num % 10;
}

void show_lost_message() {
	const uint8_t lost_letters[4] = {15, 16, 12, 12};
	for (uint8_t i = 0; i < 4; i++) {
		values[i] = lost_letters[i];
	}
}

int main(void) {
	init_ports();
	srand(1234);

	while (1) {
		update_display();

		if (is_play_button_pressed()) {
			_delay_ms(20);
			if (is_play_button_pressed()) {
				if (saldo >= 100) {
					saldo -= 100;
					roll_number_with_shifted_stop(8000, 200);
					if (all_digits_equal()) {
						uint16_t won_number = values[0];
						saldo += (won_number) * 1000 + 500;
						show_scrolling_cash_and_blink_leds(60000, 800);
					}
					} else {
					show_lost_message();
					update_display();
				}
				while (is_play_button_pressed());
			}
		}

		if (is_saldo_button_pressed()) {
			_delay_ms(20);
			if (is_saldo_button_pressed()) {
				display_saldo(saldo);
			}
		}

		if (is_add_saldo_button_pressed()) {
			_delay_ms(20);
			if (is_add_saldo_button_pressed()) {
				saldo += 1000;
				display_saldo(saldo);
				while (is_add_saldo_button_pressed());
			}
		}
	}
}