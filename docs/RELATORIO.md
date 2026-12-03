# Relatório Técnico — `get_uptime()` no MINIX 3

## 1. Objetivo
Adicionar ao MINIX 3 a system call `get_uptime()`, que devolve o tempo de atividade do sistema em segundos, e consumi-la a partir de um programa em C.

## 2. Por que o Process Manager?
O MINIX 3 é um **microkernel**: o kernel só faz escalonamento, IPC, tratamento de interrupções e acesso ao hardware. Serviços do SO (PM, VFS, drivers) rodam como **processos em user space**. As chamadas POSIX relativas a processos e tempo são atendidas pelo **PM**; por isso a nova chamada foi registrada nele, como pede a especificação. Não é preciso criar uma *kernel call* nova, pois o PM já obtém o tempo pela biblioteca de sistema (`libsys`).

## 3. Fluxo percorrido pela chamada

```
 uptime_test.c            (programa de usuário)
      │  get_uptime()
      ▼
 libc: get_uptime.c       monta message m; _syscall(PM_PROC_NR, PM_GETUPTIME, &m)
      │  _syscall -> sendrec()  (IPC síncrono)
      ▼
 KERNEL (microkernel)     entrega a mensagem ao PM; sem lógica da syscall
      │
      ▼
 PM: main.c               recebe msg, call_nr = PM_GETUPTIME,
      │                   consulta call_vec[call_nr - PM_BASE] em table.c
      ▼
 PM: time.c               do_getuptime():
      │                     getuptime() -> pergunta ticks desde o boot
      │                     (libsys -> kernel call SYS_TIMES / task do clock)
      │                     segundos = ticks / system_hz
      ▼
 PM devolve o resultado em mp_reply.m_type (>= 0 = segundos; < 0 = -errno)
      ▼
 libc retorna o valor ao programa, que imprime na tela
```

Camadas: **User → libc → (IPC pelo kernel) → Process Manager → libsys → Kernel (clock) → resposta pelo caminho inverso.**

## 4. Alterações realizadas

| Arquivo | Alteração |
|---|---|
| `minix/include/minix/callnr.h` | `PM_GETUPTIME` (próximo número livre) e `NR_PM_CALLS` incrementado |
| `minix/servers/pm/proto.h` | protótipo de `do_getuptime` |
| `minix/servers/pm/table.c` | entrada `CALL(PM_GETUPTIME) = do_getuptime` |
| `minix/servers/pm/time.c` | implementação de `do_getuptime` |
| `minix/lib/libc/sys/get_uptime.c` + `Makefile.inc` | wrapper da libc |
| `user/uptime_test.c` | programa de teste escrito do zero |

**Decisão de projeto:** o valor (segundos) volta no código de retorno em vez de num campo da mensagem. É simples e suficiente: um `int` comporta ~68 anos de uptime. Erros seguem a convenção `-1` + `errno`.

## 5. Testes
1. Executar `uptime_test` e conferir que a 1ª leitura é coerente com o comando `uptime`.
2. Dormir 3 s e checar que a diferença entre leituras é ≈ 3 s.
3. Reiniciar a VM e verificar que o contador volta a zero.

_(Inserir screenshots em `docs/img/`.)_

## 6. Desafios encontrados e soluções
> **Substituam/completem com os problemas reais que vocês tiveram.** Abaixo, os mais comuns neste trabalho, como referência:

| Problema | Causa provável | Solução |
|---|---|---|
| `get_uptime` retorna `-1`, `errno = ENOSYS` | `callnr.h` novo não instalado em `/usr/include`, ou `NR_PM_CALLS` não incrementado | `make includes`, recompilar PM e libc |
| Erro de compilação em `time.c` (`getuptime` com argumentos errados) | Assinatura difere entre versões | `grep -rn getuptime` no PM e copiar o uso existente |
| `undefined reference to get_uptime` ao linkar o teste | `get_uptime.c` fora do `Makefile.inc` da libc, ou libc não reinstalada | Adicionar em `SRCS`, `make build` |
| Kernel panic / boot falha após `hdboot` | Tabela `call_vec` inconsistente com `callnr.h` | Revisar `table.c`; no pior caso, escolher a imagem de boot anterior no monitor de boot |
| `make build` lento / sem espaço | Disco de 2 GB pequeno | Criar VM com disco maior (≥ 4 GB) |

## 7. Conclusão
O trabalho mostrou como o microkernel delega serviços a processos de usuário (PM) e como mensagens síncronas ligam a libc ao servidor. Registrar uma chamada exige coerência entre quatro pontos: número da chamada (`callnr.h`), tabela do PM, implementação e wrapper na libc.
