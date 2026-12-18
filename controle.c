//fazendo um controlador PI discretizando por tustin
//tustin = (2/T)*(1-z^-1/1+z^-1)
//freq de amostragem 240hz
//periodo de amostragem = 0,004166 = T
//formato PI C_pi(s) = (Kp*(s+(1/Ti)))/s
//planta G(s) = (0.003281*s+0.0009347)/(s+0.01021)
//controle por histerese de 2°C

#include "saida.h"
#include "controle.h"
#include "filtro.h"
#include <xc.h>
#include <stdint.h>
#include <util/atomic.h>

// Parâmetros
#define T  0.004166f
#define TU (2.0f / T)
#define Kp 38.7975f
#define Ti 12.8683f
#define histerese 1.0f

// Estados do PI
static float erro_atual = 0.0f;
static float erro_anterior = 0.0f;
static float U_atual = 0.0f;
static float U_anterior = 0.0f;

// Estados do ON/OFF
static uint8_t H = 0;

// Variáveis comuns
static float ref = 0.0f;
static float y = 0.0f;

float integral = 0.0f;

void inicializa_controle(){
	erro_atual = 0.0f;
	erro_anterior = 0.0f;

	U_atual = 0.0f;
	U_anterior = 0.0f;

	H = 0;

	ref = 0.0f;
	y = 0.0f;

	aplica_controle(0.0f);
}

float saida_y(void){
	float valor;
	ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { valor = y; }
	return valor;
}

float saida_U(void){
	float valor;
	ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { valor = U_atual; }
	return valor;
}


float controle_PI(float referencia){
	ref = referencia;
	y = le_temperatura();
	erro_atual = ref - y;

	float P = Kp * erro_atual;
	float incremento = Kp * (T / (2.0f*Ti)) * (erro_atual + erro_anterior);
	float u_teste = P + integral + incremento;

	//campling pois esta acumulando erro
	if(!((u_teste > 100.0f && incremento > 0.0f) ||
		(u_teste < 0.0f   && incremento < 0.0f))){
		integral += incremento;
		}

		if(integral > 100.0f) integral = 100.0f;
		if(integral < 0.0f)   integral = 0.0f;

	U_atual = P + integral;
	if(U_atual > 100.0f) U_atual = 100.0f;
	if(U_atual < 0.0f)   U_atual = 0.0f;

	erro_anterior = erro_atual;
	aplica_controle(U_atual);
	return U_atual;
}

float controle_on_off(float referencia){
	ref = referencia;
	y = le_temperatura();

	if(y < (ref - histerese)){
		H = 1;
		}else if(y > (ref + histerese)){
		H = 0;
	}

	if(H){
		U_atual = 100.0f;
		}else{
		U_atual = 0.0f;
	}
	aplica_controle(U_atual);

	return U_atual;
}
