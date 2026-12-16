
#define F_CPU 16000000UL

#include <avr/interrupt.h>
#include <stdint.h>


//freq de amostragem 240hz

volatile  uint8_t controlar = 0;

//chave no pb0 para escolher qual controlador utilizar
void conf_chave(){
	// PB0  entrada
	DDRB &= ~(1 << DDB0);

	// pull-up
	PORTB |= (1 << PORTB0);
}



int main(void){
	float ref = 0.0f;
	uint8_t modo_atual;
	uint8_t modo_anterior;
	//ref = 50.0f;

	cli();

	config_PWM();
	inicializa_filtro();
	inicializa_controle();
	conf_chave();

	sei();
	
		
	//le o estado antes de entrar no loop
	modo_anterior = (PINB & (1 << PINB0)) ? 1 : 0;

	while(1){
		//ler adc

		modo_atual = (PINB & (1 << PINB0)) ? 1 : 0;

		if(modo_atual != modo_anterior){
			inicializa_controle();
			modo_anterior = modo_atual;
		}

		if(controlar == 1){
			controlar = 0; // limpa antes
			if(modo_atual == 1){
				//PI -> aberto
				controle_PI(ref);
				} else{
				//histerese -> gnd
				controle_on_off(ref);
			}
		}
	}
}

