# Escalonador de Processos — Trabalho de SO

Sistema de atendimento em C (Linux): uma thread **Recepção** cria processos `cliente` e os coloca numa fila; uma thread **Atendente** os retira e atende. As threads são implementadas com **troca de contexto (`ucontext`)** e um **escalonador preemptivo próprio** (`SIGALRM`), sem pthread.

**Entrega: 04/12**

---

## Uso

```bash
make
./atendimento N X
```
- `N` = número de clientes (0 = infinito, encerra com a tecla `s`)
- `X` = paciência máxima em ms (prioridade alta = X/2, baixa = X)

Saída final: **taxa de satisfação** (satisfeitos / atendidos) e **tempo total de execução**.

---

## Divisão do trabalho

| | **Albert** | **Misael** |
|---|---|---|
| Arquivos | `escalonador.c/.h` ✅, `fila.c/.h`, `recepcao.c`, `main.c`, `Makefile` | `atendente.c/.h`, `analista.c`, `controle.c` |
| Responsável por | threads, escalonador, fila, criação dos clientes, juntar tudo | atender clientes, processo Analista, tecla `s`, relatório final |

### Fluxo de um cliente
```
Recepção (Albert)                         Atendente (Misael)
fork + execl("./cliente")                 c = fila_remover()
espera SIGSTOP (waitpid WUNTRACED)        kill(c->pid, SIGCONT)
lê demanda.txt                            espera terminar (waitpid)
sorteia prioridade (50/50)                satisfeito se agora_ms() - c->t_criacao <= paciência
fila_inserir(c)  ─────── FILA ─────────►  grava PID em pids.txt e acorda o Analista
```

---

## Contrato entre as partes (NÃO mudar sem combinar)

### `comum.h` (Albert cria)
```c
#include <sys/types.h>

typedef struct cliente {
    pid_t  pid;
    int    alta;        /* 1 = prioridade alta (paciência X/2), 0 = baixa (paciência X) */
    int    demanda;     /* lido de demanda.txt */
    double t_criacao;   /* agora_ms() no momento do fork */
    double prazo;       /* t_criacao + paciência */
    struct cliente *prox;
} cliente_t;

extern int N, X;                       /* argumentos do programa */
extern volatile int parar;             /* 1 = tecla 's' apertada (Controle seta) */
extern volatile int recepcao_terminou; /* 1 = Recepção já criou todos (Recepção seta) */

double agora_ms(void);                 /* relógio em ms (clock_gettime MONOTONIC) */
```

### `escalonador.h` (Albert) ✅ pronto
```c
void criar_thread(void (*func)(void));
void executar_threads(int quantum_us);   /* só retorna quando TODAS as threads terminarem */
void yield(void);                        /* cede a vez voluntariamente */
void critica_inicio(void);               /* bloqueia a troca de thread */
void critica_fim(void);
```

### `fila.h` (Albert)
```c
void       fila_inserir(cliente_t *c);
cliente_t *fila_remover(void);           /* NULL se vazia; já escolhe quem atender primeiro */
int        fila_tamanho(void);
int        fila_descartar(void);         /* mata (SIGKILL) e libera quem sobrou; retorna quantos */
```
As funções da fila já se protegem com `critica_inicio/fim` por dentro.

### `atendente.h` (Misael)
```c
void atendente(void);                    /* thread */
void controle(void);                     /* thread (só quando N == 0) */
void iniciar_analista(void);             /* fork + execl("./analista"), espera ele dormir */
void finalizar_analista(void);           /* encerra o processo Analista */
void imprimir_relatorio(double tempo_total_ms);
```

### `main.c` (Albert) — como tudo se junta
```c
iniciar_analista();
criar_thread(recepcao);
criar_thread(atendente);
if (N == 0) criar_thread(controle);
executar_threads(1000);           /* quantum 1 ms */
fila_descartar();                 /* N == 0: clientes que ficaram na fila são ignorados */
finalizar_analista();
imprimir_relatorio(agora_ms() - t_inicio);
```

---

## Regras para quem escreve uma thread

1. **Nunca bloquear esperando algo.** Em vez de `waitpid(pid, &st, 0)`, faça um laço com `WNOHANG` e `yield()`:
   ```c
   while (waitpid(pid, &st, WNOHANG) == 0) yield();
   ```
2. **Seção crítica** em volta de `malloc`, `free`, `printf`, `fopen`, `fork`:
   ```c
   critica_inicio();  /* ... */  critica_fim();
   ```
3. A thread termina simplesmente **retornando** da função.
4. Uma thread que espera algo (fila vazia, Analista ocupado) chama `yield()` em vez de ficar em loop.

---

## Requisitos do enunciado (checklist)

- [ ] Recepção cria N clientes (N = 0 → infinito), prioridade aleatória 50/50 — **Albert**
- [ ] Fila de atendimento — **Albert**
- [x] Threads por troca de contexto + escalonador próprio — **Albert**
- [ ] Atendente retira da fila e atende; satisfeito se tempo ≤ paciência — **Misael**
- [ ] PID de cada atendido gravado em arquivo — **Misael**
- [ ] Analista: criado dormindo, imprime no máximo 10 PIDs por vez e apaga do arquivo — **Misael**
- [ ] N = 0: tecla `s` encerra; antes, o Analista esvazia o arquivo — **Misael**
- [ ] Taxa de satisfação + tempo total ao final — **Misael**
- [ ] `main.c` + `Makefile` integrando tudo — **Albert**

## Cronograma

| Data | Albert | Misael |
|---|---|---|
| 02/12 | `comum.h`, `fila.c/.h`, `recepcao.c` | `analista.c`, `atendente.c` |
| 03/12 | `main.c`, `Makefile`, **integração juntos** | `controle.c` (tecla `s`), relatório, **integração juntos** |
| 04/12 | **ENTREGA** — teste final e apresentação | **ENTREGA** |
