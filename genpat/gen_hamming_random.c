/* gen_hamming_random.c
 *
 *  Gera hamming_random.pat: quarenta palavras em instantes irregulares,
 *  com um erro injetado num vetor sorteado. Sorteamos tambem se o erro e'
 *  simples ou duplo. A semente usa o relogio e o identificador do
 *  processo, entao duas execucoes seguidas ja escolhem outra coisa.
 *
 *  Deixamos as saidas como don't care porque o que interessa aqui e' o
 *  valor que o asimut calcula.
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
  int i, d, alvo, pos1, pos2, duplo, t_alvo = 0;
  unsigned mask, zero = 0x00;

  srand((unsigned) time(NULL) ^ (unsigned) getpid());
  alvo  = rand() % N;          // vetor que recebe o erro
  duplo = rand() & 1;          // 0 = simples, 1 = duplo
  pos1  = rand() & 7;          // primeira posicao invertida
  do
    pos2 = rand() & 7;         // segunda posicao, diferente da primeira
  while (pos2 == pos1);
  if (pos2 < pos1) {           // so para imprimir em ordem crescente
    int aux = pos1; pos1 = pos2; pos2 = aux;
  }

  mask = 1u << pos1;
  if (duplo)
    mask |= 1u << pos2;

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
    AFFECT(dec2str(t), "emask", hex2str((i == alvo) ? mask : zero, 2));

    AFFECT(dec2str(t + 10), "code",       "0x**");
    AFFECT(dec2str(t + 10), "rx",         "0x**");
    AFFECT(dec2str(t + 10), "dout",       "0x*");
    AFFECT(dec2str(t + 10), "err_single", "0b*");
    AFFECT(dec2str(t + 10), "err_double", "0b*");
    AFFECT(dec2str(t + 10), "syn",        "0b***");
  }

  if (duplo)
    printf("erro duplo nas posicoes %d e %d, no vetor %d, em %d ns\n",
           pos1 + 1, pos2 + 1, alvo, t_alvo);
  else
    printf("erro simples na posicao %d, no vetor %d, em %d ns\n",
           pos1 + 1, alvo, t_alvo);

  SAV_GENPAT();
  return 0;
}
