/* ------------------------------------------------------------------
 * Trecho a ser ACRESCENTADO ao final de:
 *     /usr/src/minix/servers/pm/time.c
 * (time.c ja inclui "pm.h", <minix/callnr.h>, <minix/com.h>, "mproc.h"...)
 * ------------------------------------------------------------------ */

/*===========================================================================*
 *				do_getuptime				     *
 *===========================================================================*/
int do_getuptime(void)
{
/* get_uptime(): devolve ao chamador o tempo de atividade do sistema, em
 * segundos. O valor e devolvido no proprio codigo de retorno da mensagem
 * de resposta (mp_reply.m_type), que a libc repassa ao programa de usuario.
 */
  clock_t ticks, realtime;
  time_t boottime;
  int s;

  /* Pergunta ao kernel (via task do clock) quantos ticks passaram desde o boot. */
  if ((s = getuptime(&ticks, &realtime, &boottime)) != OK)
	panic("do_getuptime: getuptime failed: %d", s);

  /* ticks / frequencia do clock (HZ) = segundos desde o boot. */
  return (int) (ticks / system_hz);
}
