/* gen_hamming_demo.c
 *
 *  Gera hamming_demo.pat, a sequencia de erro simples que usamos nas
 *  figuras do xpat: din fixo em 0xA e emask percorrendo as oito posicoes.
 *
 */

#include <stdio.h>
#include "genpat.h"

#define GAP 25           // intervalo entre vetores (ns)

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
  int i;

  DEF_GENPAT("hamming_demo");
  SETTUNIT("ns");

  // entradas
  DECLAR("vdd",   ":2", "B", IN, "",           "");
  DECLAR("vss",   ":2", "B", IN, "",           "");
  DECLAR("din",   ":2", "X", IN, "3 downto 0", "");
  DECLAR("emask", ":2", "X", IN, "7 downto 0", "");

  // saidas calculadas e nao comparadas (don't care)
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

  // palavra 0xA com um erro em cada uma das oito posicoes
  LABEL("erro_simples");
  for (i = 0; i < 8; i++) {
    t += GAP;
    AFFECT(dec2str(t), "din",   "0xA");
    AFFECT(dec2str(t), "emask", hex2str(1 << i, 2));
    AFFECT(dec2str(t + 10), "code",       "0x**");
    AFFECT(dec2str(t + 10), "rx",         "0x**");
    AFFECT(dec2str(t + 10), "dout",       "0x*");
    AFFECT(dec2str(t + 10), "err_single", "0b*");
    AFFECT(dec2str(t + 10), "err_double", "0b*");
    AFFECT(dec2str(t + 10), "syn",        "0b***");
  }

  SAV_GENPAT();
  return 0;
}
