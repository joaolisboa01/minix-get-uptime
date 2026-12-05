# Explorando o MINIX 3 — system call `get\\\_uptime()`

**Disciplina:** Sistemas Operacionais (UERN)  
**Dupla:** *João Vitor Lisboa*  
**Syscall sorteada:** `get\\\_uptime()` — retorna o tempo de atividade do sistema (uptime) em **segundos**.  
**Versão do sistema:** MINIX 3.3.0 (i386), rodando no VirtualBox.

## Estrutura do repositório

```
.
├── README.md                    <- este arquivo (como reproduzir tudo)
├── docs/
│   ├── RELATORIO.md             <- relatório técnico (fluxo da syscall, desafios)
│   └── img/                     <- screenshots (build original, boot, teste)
├── src/
│   ├── pm/do\\\_getuptime.c        <- função acrescentada em servers/pm/time.c
│   ├── libc/get\\\_uptime.c        <- wrapper da libc
│   └── minix-modificados/       <- arquivos do MINIX alterados, com o mesmo caminho da árvore
│       └── minix/{include/minix/callnr.h, servers/pm/{proto.h,table.c,time.c}, lib/libc/sys/Makefile.inc}
└── user/uptime\\\_test.c           <- programa de teste (user space)
```

## 1\. Ambiente (VirtualBox)

|Item|Valor|
|-|-|
|Tipo / Versão|Other / Other/Unknown|
|RAM|2048 MB|
|CPUs|4|
|Disco (VDI)|**8 GB** (dinâmico)|
|Rede|NAT|

> \\\*\\\*Atenção:\\\*\\\* o tutorial sugere 2 GB de disco, mas isso \\\*\\\*não basta\\\*\\\* para guardar o código-fonte e compilar:
> o `make build` parou com `No space on device`. Com 8 GB o `/usr` fica com vários GB livres.

Instalação: com a ISO `minix\\\_R3.3.0-588a35b` na unidade de CD, boot pela opção **1**, login `root` (sem senha na ISO), comando `setup`, aceitando os padrões (disco inteiro, placa de rede AMD LANCE). Ao final: `shutdown -h now`, **remover a ISO** da unidade virtual e ligar de novo.

Depois do primeiro boot, como `root`:

```sh
passwd                                  # define a senha do root
pkgin update
pkgin install openssh clang binutils    # clang/binutils são necessários para compilar o sistema
```

> Sem o `clang`, o `make build` falha em `libc/ucontextoffsets.h` (`cc: not found`).

Para desligar com segurança: `sync` + `shutdown -h now` e, no monitor de boot, `off`
(ou no VirtualBox: *Máquina → Fechar → Salvar o estado da máquina*). O botão ACPI não funciona no MINIX.

### Dicas sobre o teclado e o `vi`

* O teclado ABNT2 não casa com os layouts do MINIX; caracteres como `:` `|` `'` podem sair trocados. Digite caminhos em partes curtas e confira antes de dar `Enter`.
* Se o prompt virar `>`, há uma aspa aberta: `Ctrl+C`.
* No `vi`: `i` para inserir, `Esc` para voltar ao modo normal, `ZZ` (duas maiúsculas) salva e sai.
* Para evitar o `vi`, **edite os arquivos no PC (VS Code) e envie com `scp`**.

## 2\. Levar arquivos entre o PC e a VM (SSH/SCP)

O `git-base` do MINIX 3.3.0 **não tem suporte a HTTPS**, então `git clone` na VM não funciona. Usamos `scp`.

1. VM desligada → *Configurações → Rede → Adaptador 1 (NAT) → Avançado → Redirecionamento de Portas*:
TCP, porta do hospedeiro `2222`, porta do convidado `22`.
2. Na VM (como `root`), uma vez:

```sh
   cd /usr/pkg/bin \\\&\\\& ./ssh-keygen -A
   ```

3. Na VM, a cada boot (se não subir sozinho) — **sempre com caminho absoluto**:

```sh
   /usr/pkg/sbin/sshd
   ```

4. No PowerShell do PC (o `-O` força o protocolo antigo do scp):

```powershell
   scp -O -P 2222 arquivo root@127.0.0.1:/usr/
   scp -O -P 2222 -r pasta root@127.0.0.1:/usr/
   ```

Se aparecer `REMOTE HOST IDENTIFICATION HAS CHANGED`: `ssh-keygen -R "\\\[127.0.0.1]:2222"`.

> A partição raiz (`/`) é pequena (\\\~130 MB). Coloque arquivos grandes em `/usr`.

## 3\. Código-fonte e kernel original (critério 1)

No PC, baixe o ZIP da tag **R3.3.0** do repositório `Stichting-MINIX-Research-Foundation/minix` e envie para a VM:

```powershell
scp -O -P 2222 minix-R3.3.0.zip root@127.0.0.1:/usr/
```

Na VM:

```sh
cd /usr
unzip -q minix-R3.3.0.zip
mv minix-R3.3.0 src
rm minix-R3.3.0.zip
ls /usr/src          # deve listar minix, lib, releasetools, sys, Makefile...
df -k                # confira o espaço livre em /usr
```

Teste do compilador (opcional, mas útil): crie `/usr/t.c` com `int main(void){return 0;}`,
rode `cc -o /usr/t /usr/t.c`, `/usr/t` e `echo $?` (deve imprimir `0`).

Tire um **snapshot** da VM e rode o build do kernel original:

```sh
cd /usr/src
make build > /usr/build.log 2>\\\&1       # \\\~12 min neste ambiente; o terminal fica quieto
tail -30 /usr/build.log                # deve terminar com "Done." e "Build finished at"
reboot
```

O alvo `build` já executa o `hdboot`, instalando a nova imagem em `/boot/minix`.
Depois do boot: `uname -a` (deve responder `Minix ... 3.3.0 ... i386`).

📸 Screenshots: `docs/img/build-original.png` (fim do build) e `docs/img/boot-ok.png` (`uname -a`).

## 4\. Implementação da syscall `get\\\_uptime()` (critérios 3 e 4)

Caminhos relativos a `/usr/src`. Os arquivos alterados estão em `src/minix-modificados/` com o mesmo caminho.

Conferência prévia dos números livres:

```sh
grep -n PM\\\_BASE   minix/include/minix/callnr.h | tail -5   # último: PM\\\_GETSYSINFO = PM\\\_BASE + 47
grep -n NR\\\_PM\\\_CALLS minix/include/minix/callnr.h            # 48
grep -rn getuptime minix/servers/pm | head                  # PM usa getuptime(\\\&ticks, \\\&realtime, \\\&boottime)
find minix/lib/libc -name getsid.c                          # minix/lib/libc/sys/
```

|Arquivo|Alteração|
|-|-|
|`minix/include/minix/callnr.h`|`#define PM\\\_GETUPTIME (PM\\\_BASE + 48)` e `NR\\\_PM\\\_CALLS` de 48 para **49**|
|`minix/servers/pm/proto.h`|`int do\\\_getuptime(void);` (seção de `time.c`)|
|`minix/servers/pm/table.c`|`CALL(PM\\\_GETUPTIME) = do\\\_getuptime,` em `call\\\_vec`|
|`minix/servers/pm/time.c`|função `do\\\_getuptime()` (de `src/pm/do\\\_getuptime.c`)|
|`minix/lib/libc/sys/get\\\_uptime.c`|wrapper `get\\\_uptime()` (de `src/libc/get\\\_uptime.c`)|
|`minix/lib/libc/sys/Makefile.inc`|`get\\\_uptime.c` adicionado a `SRCS` (ao lado de `getsid.c`)|

Fluxo de trabalho usado (edição no PC, envio por `scp`):

```powershell
mkdir edicao; cd edicao
scp -O -P 2222 root@127.0.0.1:/usr/src/minix/include/minix/callnr.h .
# ... (idem proto.h, table.c, time.c, Makefile.inc) -> editar no VS Code (fim de linha LF)
scp -O -P 2222 callnr.h root@127.0.0.1:/usr/src/minix/include/minix/callnr.h
# ... (idem demais arquivos e get\\\_uptime.c)
```

Conferência na VM antes de recompilar:

```sh
grep -n GETUPTIME   minix/include/minix/callnr.h minix/servers/pm/table.c
grep -n NR\\\_PM\\\_CALLS minix/include/minix/callnr.h
grep -n do\\\_getuptime minix/servers/pm/proto.h minix/servers/pm/time.c
grep -n uptime      minix/lib/libc/sys/Makefile.inc
ls -l minix/lib/libc/sys/get\\\_uptime.c
```

Recompilar e reiniciar:

```sh
cd /usr/src
make build > /usr/build2.log 2>\\\&1
tail -30 /usr/build2.log
reboot
```

## 5\. Programa de teste e execução (critério 4)

Envie o programa e compile na VM:

```powershell
scp -O -P 2222 -r minix-get-uptime root@127.0.0.1:/usr/
```

```sh
cd /usr/minix-get-uptime/user
cc -o uptime\\\_test uptime\\\_test.c
./uptime\\\_test
uptime                 # compare com o resultado do programa
```

Saída esperada (valores ilustrativos):

```
\\\[1a leitura] Uptime: 214 segundos (00h:03m:34s)
Aguardando 3 segundos...
\\\[2a leitura] Uptime: 217 segundos (00h:03m:37s)
Diferenca: 3 s (esperado \\\~3) -> OK
```

📸 Screenshot: `docs/img/teste-get-uptime.png`.

Se `get\\\_uptime()` retornar `-1`/`ENOSYS`, o PM em execução é o antigo: confira se o `make build` terminou sem erro e se a VM foi reiniciada.

## 6\. Problemas encontrados (resumo)

|Problema|Causa|Solução|
|-|-|-|
|`passwd: not found` ao redefinir senha pela ISO|`/usr` é outra partição|montar também `/usr` antes do `chroot`|
|`git clone` falha (`remote helper for 'https'`)|`git-base` sem HTTPS|usar `scp`|
|`Connection reset` no scp|`sshd` iniciado com caminho relativo|`/usr/pkg/sbin/sshd` (absoluto)|
|`make includes` falha, `cc: not found`|compilador ausente|`pkgin install clang binutils`|
|`No space on device` no build|disco de 2 GB|recriar a VM com disco de 8 GB|



