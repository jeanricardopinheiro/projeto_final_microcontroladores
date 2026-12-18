//filtro media movel para atenuar os 60hz
//f0=fs/N se N=4 e fs = 240 entao f0=60 , tem um zero em 60hz
//tf H(z) = (1/4) * (1+z^-1+z^-2+z~-3)
//o atomic bloqueia as interup para que nao de problema
//de ser chamado durante a incrementacao do contador e soma
//(como ele tem 16 bits leva 2 passos de 8 pra fazer a conta, se a isr chamar durante
//o processo pode alterar os dados sem eles terem sido somados corretamente)
//isso talvez de problema pois pode matar minha amostragem :|

#include "filtro.h"
#include <xc.h>
#include <util/atomic.h>

#define N 4 //4 amostras em 240 Hz = 1 periodo de 60 Hz

#define VREF    1.1f // referencia do ADC
#define V_POR_C 0.010f // sensor de 10 mV/°C
//#define GANHO   1.233172f //ajustado pela reta de pre-calibracao
//#define OFFSET -5.600637f
#define GANHO   1.9932f //ajustado pela reta de pre-calibracao
#define OFFSET -29.1427f

static uint16_t buffer[N];
static uint8_t indice = 0;
static uint8_t contador = 0;
static uint32_t soma = 0;

void inicializa_filtro(void){
	indice = 0;
	contador = 0;
	soma = 0;

	for (uint8_t i = 0; i < N; i++)
	buffer[i] = 0;
}

//chamadza dentro da ISR do ADC
void le_filtro(uint16_t entrada){
	soma -= buffer[indice];
	buffer[indice] = entrada;
	soma += entrada;

	indice++;
	if (indice >= N) indice = 0;
	if (contador < N) contador++;
}

// media bits
float media_movel(void){
	uint32_t s;
	uint8_t n;

	ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
		s = soma;
		n = contador;
	}

	if (n == 0) return 0.0f;
	return (float)s / n;
}

// temperatura em graus
float le_temperatura(void){
	float tensao = media_movel() * VREF / 1024.0f;
	float temp = tensao / V_POR_C;

	return GANHO * temp + OFFSET;
}
