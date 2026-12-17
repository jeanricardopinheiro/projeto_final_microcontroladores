#ifndef CONTROLE_H
#define CONTROLE_H

void inicializa_controle(void);

float controle_PI(float referencia);
float controle_on_off(float referencia);

float saida_y(void);
float saida_U(void);

#endif
