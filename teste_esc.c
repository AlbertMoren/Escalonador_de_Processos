#include <stdio.h>
#include "escalonador.h"

void funcA(void) {
    for (int k = 1; k <= 3; k++) {
        printf(" A%d ", k); fflush(stdout);
        for (volatile long j = 0; j < 150000000; j++);
    }
}

void funcB(void) {
    for (int k = 1; k <= 5; k++) {
        printf(" B%d ", k); fflush(stdout);
        for (volatile long j = 0; j < 150000000; j++);
    }
}

int main(void) {
    criar_thread(funcA);
    criar_thread(funcB);
    executar_threads(100000);   // 100 ms
    printf("\nmain: todas terminaram!\n");
    return 0;
}
