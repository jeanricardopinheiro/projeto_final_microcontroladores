#ifndef FILTRO_H
#define FILTRO_H

#include <stdint.h>

void inicializa_filtro(void);
void le_filtro(uint16_t entrada);
float media_movel(void);
float le_temperatura(void);

#endif