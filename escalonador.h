#ifndef ESCALONADOR_H
#define ESCALONADOR_H

void criar_thread(void (*func)(void));
void executar_threads(int quantum_us);
void yield(void);
void critica_inicio(void);
void critica_fim(void);

#endif
