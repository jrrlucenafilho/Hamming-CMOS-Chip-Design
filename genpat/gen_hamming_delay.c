/* gen_hamming_delay.c
 *
 *  Gera o padrao hamming_delay.pat, usado para MEDIR o atraso de
 *  propagacao com o ASIMUT (aula 17: "atrasos tabelados").
 *
 *  Todas as saidas sao declaradas com a opcao "S" (spy): o simulador
 *  registra no arquivo de resultado a data de cada evento de saida.
 *  Comparando a data da troca da entrada com a do ultimo evento de
 *  saida obtem-se o atraso de propagacao t_pd do caminho mais longo
 *  para aquela transicao.
 *
 *  A sequencia cobre:
 *    - as 16 palavras de dado (gera transicoes em todos os bits)
 *    - 16 casos com um erro simples em posicoes variadas
 *  As transicoes sao espacadas de 100 ns para que a saida estabilize.
 */

#include <stdio.h>
#include "genpat.h"

#define GAP 100          // intervalo entre transicoes (ns)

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
  int d;

  DEF_GENPAT("hamming_delay");
  SETTUNIT("ns");

  // entradas
  DECLAR("vdd",   ":2", "B", IN, "",           "");
  DECLAR("vss",   ":2", "B", IN, "",           "");
  DECLAR("din",   ":2", "X", IN, "3 downto 0", "");
  DECLAR("emask", ":2", "X", IN, "7 downto 0", "");

  // saidas observadas (spy) - nao sao comparadas, so' registradas
  DECLAR("code",       ":2", "X", OUT, "7 downto 0", "S");
  DECLAR("rx",         ":2", "X", OUT, "7 downto 0", "S");
  DECLAR("dout",       ":2", "X", OUT, "3 downto 0", "S");
  DECLAR("err_single", ":2", "B", OUT, "",           "S");
  DECLAR("err_double", ":2", "B", OUT, "",           "S");
  DECLAR("syn",        ":2", "B", OUT, "2 downto 0", "S");

  AFFECT("0", "vdd",   "0b1");
  AFFECT("0", "vss",   "0b0");
  AFFECT("0", "din",   "0x0");
  AFFECT("0", "emask", "0x00");

  // fase 1: varredura das 16 palavras, sem erro
  LABEL("sem_erro");
  for (d = 0; d < 16; d++) {
    t += GAP;
    AFFECT(dec2str(t), "din",   hex2str(d, 1));
    AFFECT(dec2str(t), "emask", "0x00");
  }

  // fase 2: mesma varredura com um erro simples
  LABEL("erro_simples");
  for (d = 0; d < 16; d++) {
    t += GAP;
    AFFECT(dec2str(t), "din",   hex2str(d, 1));
    AFFECT(dec2str(t), "emask", hex2str(1 << (d & 7), 2));
  }

  // fase 3: dois erros (caminho de deteccao)
  LABEL("erro_duplo");
  for (d = 0; d < 8; d++) {
    t += GAP;
    AFFECT(dec2str(t), "din",   hex2str(d, 1));
    AFFECT(dec2str(t), "emask", hex2str((1 << (d & 7)) | (1 << ((d + 3) & 7)), 2));
  }

  SAV_GENPAT();
  return 0;
}
