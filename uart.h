#ifndef UART_H
#define UART_H

void inicializarSerial(void);
void uart_coloca_pacote(float y, float U, float ref);
void uart_le_setpoint(float *ref);

void atualiza_buzzer(void);


#endif
