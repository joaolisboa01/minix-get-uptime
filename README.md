# Explorando o MINIX 3 — system call `get_uptime()`

**Disciplina:** Sistemas Operacionais  
**Dupla:** _<Aluno A>_ e _<Aluno B>_  
**Syscall sorteada:** `get_uptime()` — retorna o tempo de atividade do sistema (uptime) em **segundos**.

## Estrutura do repositório

```
.
├── README.md                  <- este arquivo (como rodar)
├── docs/RELATORIO.md          <- relatório técnico (fluxo, desafios)
├── docs/img/                  <- screenshots (build do kernel original, teste final)
├── src/pm/do_getuptime.c      <- função a acrescentar em servers/pm/time.c
├── src/libc/get_uptime.c      <- wrapper da libc
└── user/uptime_test.c         <- programa de teste (user space)
```

## Ambiente

- MINIX 3.3.0 (ISO `minix_R3.3.0-588a35b`) no VirtualBox: 2 GB RAM, 4 CPUs, disco VDI ≥ 2 GB
  (recomendo 4 GB, pois o código-fonte + build ocupam bastante).
- Rede NAT ativa para `pkgin`/`git` dentro da VM.

## Passo a passo

### 1. Validar o ambiente (kernel original)
```sh
# como root na VM
ls /usr/src                       # se estiver vazio:
pkgin update && pkgin install git-base
git clone https://github.com/Stichting-MINIX-Research-Foundation/minix /usr/src
cd /usr/src && git checkout R3.3.0

cd /usr/src
make build                        # recompila tudo (demora; vá tomar um café)
cd releasetools && make hdboot    # instala kernel/servidores no boot
reboot
```
Tire o **screenshot** do build concluído e do boot (`uname -a`) e salve em `docs/img/build-original.png`.

### 2. Registrar a syscall no PM
Todos os caminhos abaixo são relativos a `/usr/src/minix`.

**a) `include/minix/callnr.h`** — procure o último `PM_*` usado e o `NR_PM_CALLS`.
Use o próximo número livre (exemplo assumindo que o último é `PM_BASE + 47`):
```c
#define PM_GETUPTIME	(PM_BASE + 48)

#define NR_PM_CALLS	49	/* era 48: maior número + 1 */
```

**b) `servers/pm/proto.h`** — na seção de `time.c`:
```c
int do_getuptime(void);
```

**c) `servers/pm/table.c`** — dentro de `int (* const call_vec[NR_PM_CALLS])(void)`:
```c
	CALL(PM_GETUPTIME)	= do_getuptime,	/* get_uptime(2) */
```

**d) `servers/pm/time.c`** — acrescente ao final o conteúdo de `src/pm/do_getuptime.c`.

> Conferir a assinatura de `getuptime` nesta versão: `grep -rn getuptime /usr/src/minix/servers/pm`.

### 3. Wrapper na libc
```sh
cp src/libc/get_uptime.c /usr/src/minix/lib/libc/sys/get_uptime.c
```
Em `/usr/src/minix/lib/libc/sys/Makefile.inc`, adicione `get_uptime.c` à lista `SRCS+=`.

(Opcional) em `/usr/src/include/unistd.h`, declare `int get_uptime(void);` para não precisar do protótipo manual.

### 4. Recompilar e instalar
```sh
cd /usr/src
make includes                      # instala o callnr.h novo em /usr/include/minix
make build
cd releasetools && make hdboot
reboot
```

### 5. Compilar e executar o programa de teste
```sh
cd /root/user            # onde estiver uptime_test.c
cc -o uptime_test uptime_test.c
./uptime_test
uptime                   # compare o resultado
```
Saída esperada (valores ilustrativos):
```
[1a leitura] Uptime: 214 segundos (00h:03m:34s)
Aguardando 3 segundos...
[2a leitura] Uptime: 217 segundos (00h:03m:37s)
Diferenca: 3 s (esperado ~3) -> OK
```
Salve o screenshot em `docs/img/teste-get-uptime.png`.

## Divisão de trabalho (para o histórico do Git)

| Integrante | Responsabilidade | Commits esperados |
|---|---|---|
| Aluno A | Kernel side: `callnr.h`, `proto.h`, `table.c`, `time.c` | `feat(pm): registra PM_GETUPTIME`, `feat(pm): implementa do_getuptime` |
| Aluno B | Libc + user space: `get_uptime.c`, `uptime_test.c` | `feat(libc): wrapper get_uptime`, `feat(user): programa de teste` |
| Ambos (pair) | README, relatório, screenshots, revisão cruzada de PRs | `docs: ...` |

Dica: usem branches (`feat/pm`, `feat/libc-user`) e Pull Requests revisados pelo colega.
