//configurando o pwm

#include <avr/io.h>
#include <stdint.h>
#include "saida.h"

void config_PWM(void){
	//saida
	DDRD |= (1 << DDD6);
	//fast pwm e o top em 255
	TCCR0A = (1 << WGM01) | (1 << WGM00);

	//pwm em 1000hz com pre escaler de 64

	TCCR0B = (1 << CS01) | (1 << CS00);

	//configura o duty cycle
	OCR0A = 0;
}

void aplica_controle(float U){
	//limita sturacao
	if(U > 100.0f) U = 100.0f;
	if(U < 0.0f)   U = 0.0f;

	//255 e 0 do ocr0a tem outras funcao
	if(U <= 0.0f){
		//desliga fast pwm
		TCCR0A &= ~(1 << COM0A1);
		PORTD &= ~(1 << PORTD6);

		}else if(U >= 100.0f){
		//desliga fast pwm
		TCCR0A &= ~(1 << COM0A1);
		PORTD |= (1 << PORTD6);

		}else{
		//calcula o duty cicle com o que vem do controle
		OCR0A = (uint8_t)(U * 255.0f / 100.0f);
		//liga o pwm
		TCCR0A |= (1 << COM0A1);
	}
}
