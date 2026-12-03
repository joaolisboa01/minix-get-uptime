/* uptime_test.c - programa de usuario que consome a nova syscall get_uptime().
 * Compilar no MINIX:  cc -o uptime_test uptime_test.c
 * Executar:           ./uptime_test
 */
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <string.h>
#include <unistd.h>

/* Prototipo da nova chamada (implementada na libc modificada). */
int get_uptime(void);

static void imprime(int s)
{
  printf("Uptime: %d segundos (%02dh:%02dm:%02ds)\n",
         s, s / 3600, (s % 3600) / 60, s % 60);
}

int main(void)
{
  int t1, t2;

  t1 = get_uptime();
  if (t1 < 0) {
	fprintf(stderr, "get_uptime falhou: %s\n", strerror(errno));
	return EXIT_FAILURE;
  }
  printf("[1a leitura] ");
  imprime(t1);

  printf("Aguardando 3 segundos...\n");
  sleep(3);

  t2 = get_uptime();
  if (t2 < 0) {
	fprintf(stderr, "get_uptime falhou: %s\n", strerror(errno));
	return EXIT_FAILURE;
  }
  printf("[2a leitura] ");
  imprime(t2);

  printf("Diferenca: %d s (esperado ~3) -> %s\n", t2 - t1,
         (t2 - t1 >= 2 && t2 - t1 <= 4) ? "OK" : "VERIFICAR");
  printf("Compare com o comando: uptime\n");
  return EXIT_SUCCESS;
}
