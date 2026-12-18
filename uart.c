#include "config.h"
#include "uart.h"
#include <xc.h>
#include <avr/io.h>
#include <avr/interrupt.h>
#include <stdlib.h>
#include <stdint.h>

#define FIFO_SIZE 32  // 32 bytes total
#define FIFO_MASK (FIFO_SIZE - 1) // 31 usados, fila vazio

static volatile uint8_t fifo[FIFO_SIZE];
static volatile uint8_t head = 0;     // onde o main escreve
static volatile uint8_t tail = 0;     // onde a interrupção lê (ultimo a entrar)

static volatile char linha[12];
static volatile uint8_t linha_pronta = 0;

static uint16_t cont_buzzer = 0;


void inicializarSerial(void){
	UCSR0A = (1 << U2X0); //velocidade dupla
	UBRR0H = 0;
	UBRR0L = 16; // 115200 baud
	UCSR0C = (1 << UCSZ01) | (1 << UCSZ00); //1 inicio, 8 dados 1 stop
	UCSR0B = (1 << TXEN0) | (1 << RXEN0) | (1 << RXCIE0); //configura pacote e liga tranmissor/receptor

	DDRB |= (1 << DDB3); //para o buzzer
}

static void aviso_sonoro(void){
	PORTB |= (1 << PORTB3);//liga
	cont_buzzer = 480;//se 240hz é a amostragem, se contar 480->2seg
}

void atualiza_buzzer(void){
	if(cont_buzzer > 0){
		cont_buzzer--;
		if(cont_buzzer == 0) PORTB &= ~(1 << PORTB3);//desliga
	}
}

//FIFO
// cada var do controle tem 4 bytes, 3*4=12 e +2 = 14 bytes
//

static void fifo_coloca(uint8_t b){
	fifo[head] = b;
	head = (head + 1) & FIFO_MASK;    // volta ao 0 no final
}

static void fifo_coloca_float(float valor){
	uint8_t *p = (uint8_t *)&valor;
	for (uint8_t i = 0; i < 4; i++)
	fifo_coloca(*(p+i)); //coloca os dados por parte, o atmega é de 8bits, mas float é 32(4bytes)
						//como a uart manda 1 byte por vez a fila entra com 1 byte por vez
}

void uart_coloca_pacote(float y, float U, float ref){
	// se não couber o pacote inteiro, não coloca nada
	//ele avalia continuamente o espaço que tem se já
	//foi transimito ou nao, se foi monta o novo,
	//se nao descarta
	if (((tail - head - 1) & FIFO_MASK) < 14) return;

	fifo_coloca(0xAA); //1 byte
	fifo_coloca_float(y); //4 byte
	fifo_coloca_float(U); //4 byte
	fifo_coloca_float(ref); //4 byte
	fifo_coloca(0x55); //1 byte

	UCSR0B |= (1 << UDRIE0);// começa a transmitir
}

// chamada quando a UART pode receber mais um byte
ISR(USART_UDRE_vect){
	if (head != tail) {
		UDR0 = fifo[tail];
		tail = (tail + 1) & FIFO_MASK;
		} else {
		UCSR0B &= ~(1 << UDRIE0);// fila vazia: desliga
	}
}

ISR(USART_RX_vect){
	static uint8_t n = 0;
	char c = UDR0;

	if (linha_pronta) return;

		if (c == '\n' || c == '\r') {
				if (n > 0){
					linha[n] = '\0';
					linha_pronta = 1;
					n = 0;
				}
		}else if (n < sizeof(linha) - 1) {
			linha[n++] = (c == ',') ? '.' : c;
		}
}

void uart_le_setpoint(float *ref){
	if (!linha_pronta) return;

	if (linha[0] == 'S' || linha[0] == 's'){
		const char *inicio = (const char *)&linha[1];
		char *fim;
		float valor = strtod(inicio, &fim); //função que converte o char em float

		if (fim != inicio){
			if (valor < REF_MIN){
				valor = REF_MIN;
				aviso_sonoro();
			}
			if (valor > REF_MAX){
				valor = REF_MAX;
				aviso_sonoro();
			}
			*ref = valor;
		}
	}
	linha_pronta = 0;
}
