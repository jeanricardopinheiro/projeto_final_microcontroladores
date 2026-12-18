
#include <xc.h>
#include <avr/io.h>
#include <avr/interrupt.h>

#include "entrada.h"
#include "filtro.h"
#include "sinais.h"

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

	DIDR0 = (1 << ADC0D); //usando PC0 desliga digital
	ADMUX = (1 << REFS1) | (1 << REFS0);   // referencia de  1.1 V, AD0 e alinha direita
	//liga adc, timer, interrupcao do vect, e velocidade de operacao
	ADCSRA = (1 << ADEN) | (1 << ADATE) | (1 << ADIE) | (1 << ADPS2) | (1 << ADPS1) | (1 << ADPS0);
	ADCSRB = (1 << ADTS2) | (1 << ADTS0); //compare no B


	//timer CTC pre escaler de 8 para operar a 240hz
	TCCR1A = 0; //ctc
	TCCR1B = (1 << WGM12) | (1 << CS11); //pre escaler 8
	//o A configura a freq e o B quando dipara ADC
	OCR1A = 8332; //periodo 8*(8332+1)/16 MHz = 4.16m= periodo e  = 240 Hz
	OCR1B = 8332; //disparo do adc
	TIMSK1 = 0; //desativa interrupcao timer1
	TIFR1 = (1 << OCF1B);//limpa a flag

	DDRB |= (1<<DDB5); //defini o pb5 pra ser saida e eu ver se ele amostra certo no osciloscopio

}
