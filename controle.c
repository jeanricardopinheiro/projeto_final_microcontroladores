//fazendo um controlador PI discretizando por tustin
//tustin = (2/T)*(1-z^-1/1+z^-1)
//freq de amostragem 240hz
//periodo de amostragem = 0,004166 = T
//formato PI C_pi(s) = (Kp*(s+(1/Ti)))/s



#include <stdint.h>


//parametros
#define T  0.004166f
#define TU (2.0f / T)
#define Kp 38.7975f
#define Ti 12.8683f
#define histerese 1.0f

//zerar var pi
static float erro_atual = 0.0f;
static float erro_anterior = 0.0f;
static float U_atual = 0.0f;
static float U_anterior = 0.0f;

//zerar var
static uint8_t H = 0;

static float ref = 0.0f;
static float y = 0.0f;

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
	valor = y;
	return valor;
}

float saida_U(void){
	float valor;
	valor = U_atual;
	return valor;
}

float controle_PI(float referencia){
	ref = referencia;
	y = le_temperatura();

	erro_atual = ref - y;

	U_atual = U_anterior
	+ Kp*(1.0f + T/(2.0f*Ti))*erro_atual
	+ Kp*(T/(2.0f*Ti) - 1.0f)*erro_anterior;

	//saturacao (anti-windup simples)
	if(U_atual > 100.0f) U_atual = 100.0f;
	if(U_atual < 0.0f)   U_atual = 0.0f;

	erro_anterior = erro_atual;
	U_anterior = U_atual;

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
