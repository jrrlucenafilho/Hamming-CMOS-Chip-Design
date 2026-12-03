/* gen_hamming_random.c
 *
 *  Gera hamming_random.pat: quarenta palavras em instantes irregulares,
 *  com um erro simples injetado num vetor sorteado. A semente vem do
 *  relogio e o identificador do processo, entao duas execucoes seguidas
 *  ja escolhem outro instante e outra posicao.
 *
 *  As saidas vao como don't care, porque a figura mostra o valor
 *  calculado pelo asimut.
 */

#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>
#include "genpat.h"

#define N       40      // numero de vetores
#define GAPMIN  40      // menor intervalo entre vetores (ns)
#define GAPMAX 160      // maior intervalo entre vetores (ns)

static int t = 0;

static char *dec2str(int v)
{
  static char b[4][16];
  static int  i = 0;
  i = (i + 1) & 3;
  sprintf(b[i], "%d", v);
  return b[i];
}

static char *hex2str(int v, int ndig)
{
  static char b[4][16];
  static int  i = 0;
  i = (i + 1) & 3;
  sprintf(b[i], "0x%0*X", ndig, v);
  return b[i];
}

int main(void)
{
  int i, d, alvo, pos, t_alvo = 0;

  srand((unsigned) time(NULL) ^ (unsigned) getpid());
  alvo = rand() % N;           // vetor que recebe o erro
  pos  = rand() & 7;           // posicao invertida (0 a 7)

  DEF_GENPAT("hamming_random");
  SETTUNIT("ns");

  // entradas
  DECLAR("vdd",   ":2", "B", IN, "",           "");
  DECLAR("vss",   ":2", "B", IN, "",           "");
  DECLAR("din",   ":2", "X", IN, "3 downto 0", "");
  DECLAR("emask", ":2", "X", IN, "7 downto 0", "");

  // saidas calculadas e nao comparadas
  DECLAR("code",       ":2", "X", OUT, "7 downto 0", "");
  DECLAR("rx",         ":2", "X", OUT, "7 downto 0", "");
  DECLAR("dout",       ":2", "X", OUT, "3 downto 0", "");
  DECLAR("err_single", ":2", "B", OUT, "",           "");
  DECLAR("err_double", ":2", "B", OUT, "",           "");
  DECLAR("syn",        ":2", "B", OUT, "2 downto 0", "");

  AFFECT("0", "vdd",   "0b1");
  AFFECT("0", "vss",   "0b0");
  AFFECT("0", "din",   "0x0");
  AFFECT("0", "emask", "0x00");

  LABEL("aleatorio");
  for (i = 0; i < N; i++) {
    t += GAPMIN + rand() % (GAPMAX - GAPMIN);
    d = rand() & 0x0F;
    if (i == alvo)
      t_alvo = t;

    AFFECT(dec2str(t), "din",   hex2str(d, 1));
    AFFECT(dec2str(t), "emask", (i == alvo) ? hex2str(1 << pos, 2) : "0x00");

    AFFECT(dec2str(t + 10), "code",       "0x**");
    AFFECT(dec2str(t + 10), "rx",         "0x**");
    AFFECT(dec2str(t + 10), "dout",       "0x*");
    AFFECT(dec2str(t + 10), "err_single", "0b*");
    AFFECT(dec2str(t + 10), "err_double", "0b*");
    AFFECT(dec2str(t + 10), "syn",        "0b***");
  }

  printf("erro na posicao %d, no vetor %d, em %d ns\n", pos + 1, alvo, t_alvo);

  SAV_GENPAT();
  return 0;
}
