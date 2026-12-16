

#include <avr/io.h>
#include <avr/interrupt.h>

#include "entrada.h"
#include "filtro.h"

//amostragem a 240hz
#define AMOSTRAS_POR_LINHA 1   //

ISR(ADC_vect){
	static uint16_t contador = 0;

	le_filtro(ADC);

	sinalizarControle();   // detecta overrun, main ainda nao consumiu a amostra anterior

	if (++contador >= AMOSTRAS_POR_LINHA) {
		contador = 0;
		sinalizarSaida();
	}

	// Pulsa PB5 para verificar Fs/2 no osciloscópio
	PINB = (1 << PB5);   // toggle atomico (escrever 1 em PINx), isso é inverter o estado via hardwere

	// Limpa o flag do Timer1 (necessário para o próximo auto-trigger do ADC)
	//ele limpa automaticamente ao usar a interrupcao do timer 1
	//mas como eu nao uso ele tem que limpar na mao
	TIFR1 = (1 << OCF1B);
}

void inicializarADC(void){

	DIDR0 = (1 << ADC0D);
	ADMUX = (1 << REFS1) | (1 << REFS0);   // referência interna 1.1 V
	ADCSRA = (1 << ADEN) | (1 << ADATE) | (1 << ADIE) | (1 << ADPS2) | (1 << ADPS1) | (1 << ADPS0);
	ADCSRB = (1 << ADTS2) | (1 << ADTS0);

	// Timer1 em CTC, prescaler 8: 16 MHz / 8 / (8332+1) = 240 Hz
	TCCR1A = 0;
	TCCR1B = (1 << WGM12) | (1 << CS11);
	OCR1A = 8332;
	OCR1B = 8332;
	TIMSK1 = 0;
	TIFR1 = (1 << OCF1B);

	DDRB |= (1<<PB5); //defini o pb5 pra ser saida e eu ver se ele amostra certo no osciloscopio

}
