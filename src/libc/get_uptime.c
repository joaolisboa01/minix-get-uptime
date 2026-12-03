/* Instalar em: /usr/src/minix/lib/libc/sys/get_uptime.c
 * (confirme o diretorio com: find /usr/src -name getsid.c)
 */
#include <sys/cdefs.h>
#include "namespace.h"
#include <lib.h>
#include <string.h>
#include <unistd.h>

/* Retorna o uptime do sistema em segundos, ou -1 (com errno) em caso de erro. */
int get_uptime(void)
{
  message m;

  memset(&m, 0, sizeof(m));
  return _syscall(PM_PROC_NR, PM_GETUPTIME, &m);
}
