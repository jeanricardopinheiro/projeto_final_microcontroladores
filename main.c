
#define F_CPU 16000000UL

#include <xc.h>
#include <avr/io.h>
#include <avr/interrupt.h>
#include <stdint.h>


#include "controle.h"
#include "saida.h"
#include "uart.h"
#include "filtro.h"
#include "entrada.h"
#include "sinais.h"

//freq de amostragem 240hz

volatile  uint8_t enviar = 0;
volatile  uint8_t controlar = 0;

//chave no pb0 para escolher qual controlador utilizar
void conf_chave(){
	//PB0  entrada
	DDRB &= ~(1 << DDB0);
	DDRB |= (1 << DDB1) | (1 << DDB2); // PB1 tempo de execucao, PB2 flag de overrun

	//pull-up
	PORTB |= (1 << PORTB0);
}

void sinalizarSaida(void){
	enviar = 1;
}

void sinalizarControle(void){
	if(controlar){
		PORTB |= (1 << PORTB2);//overum 240 Hz nao atendido
	}
	controlar = 1;
}


int main(void){
	float ref = 0.0f;
	uint8_t modo_atual;
	uint8_t modo_anterior;
	//ref = 30.0f;

	cli();

	config_PWM();
	inicializa_filtro();
	inicializa_controle();
	conf_chave();
	inicializarSerial();
	inicializarADC();

	sei();


	//le o estado antes de entrar no loop
	modo_anterior = (PINB & (1 << PINB0)) ? 1 : 0;

	while(1){

		uart_le_setpoint(&ref);

		if(enviar){
			enviar=0;
			uart_coloca_pacote(saida_y(), saida_U(), ref);
		}

		modo_atual = (PINB & (1 << PINB0)) ? 1 : 0;

		if(modo_atual != modo_anterior){
			inicializa_controle();
			modo_anterior = modo_atual;
		}

		if(controlar == 1){
			controlar = 0;
			PORTB |= (1 << PB1); // PB1 = 1 enquanto calcula pra ver se ele acompanha o adc
			if(modo_atual == 1){
				//PI -> aberto
				controle_PI(ref);
				} else{
				//histerese -> gnd
				controle_on_off(ref);
			}
			atualiza_buzzer();//decrementa buzzer
			PORTB &= ~(1 << PB1); // PB1 = 0  terminou
		}
	}
}

