//configurando o pwm
#include <xc.h>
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
	//limita a saturacao
	if(U > 100.0f) U = 100.0f;
	if(U < 0.0f)   U = 0.0f;

	//converte o duty que vem do controle de %->int
	uint8_t duty = (uint8_t)(U * 255.0f / 100.0f);

	if(duty == 0){
		//desliga pwm e leva para 0V
		TCCR0A &= ~(1 << COM0A1);
		PORTD &= ~(1 << PORTD6);

	}else if(duty == 255){
		//desliga pwm e leva para 5V
		TCCR0A &= ~(1 << COM0A1);
		PORTD |= (1 << PORTD6);
	}else{
		//aplica o duty
		OCR0A = duty;
		TCCR0A |= (1 << COM0A1);
	}
}
