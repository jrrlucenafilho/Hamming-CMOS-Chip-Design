/* gen_hamming_proof2.c
 *
 *  Gera hamming_proof2.pat, o exemplo de erro duplo do proof.pdf:
 *  din = 0xA, emask = 0x30 (posicoes 5 e 6), rx = 0xE2 e sindrome 011.
 *
 *  Conferimos dout = C porque e' o valor que o decodificador entrega
 *  sem correcao, o mesmo que aparece no proof.pdf.
 */

#include <stdio.h>
#include "genpat.h"

int main(void)
{
  DEF_GENPAT("hamming_proof2");
  SETTUNIT("ns");

  DECLAR("vdd",   ":2", "B", IN,  "",           "");
  DECLAR("vss",   ":2", "B", IN,  "",           "");
  DECLAR("din",   ":2", "X", IN,  "3 downto 0", "");
  DECLAR("emask", ":2", "X", IN,  "7 downto 0", "");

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

  // um unico vetor: entrada e saida esperada
  LABEL("erro_duplo_p5_p6");
  AFFECT("20", "din",   "0xA");
  AFFECT("20", "emask", "0x30");

  // outputs em transicao no instante da troca de entrada
  AFFECT("20", "code",       "0x**");
  AFFECT("20", "rx",         "0x**");
  AFFECT("20", "dout",       "0x*");
  AFFECT("20", "err_single", "0b*");
  AFFECT("20", "err_double", "0b*");
  AFFECT("20", "syn",        "0b***");

  // code = D2, rx = E2, nao corrige e sinaliza erro duplo
  AFFECT("30", "code",       "0xD2");
  AFFECT("30", "rx",         "0xE2");
  AFFECT("30", "dout",       "0xC");
  AFFECT("30", "err_single", "0b0");
  AFFECT("30", "err_double", "0b1");
  AFFECT("30", "syn",        "0b011");

  // mantem o vetor estavel ate 100 ns para a janela do xpat
  AFFECT("100", "code",       "0xD2");
  AFFECT("100", "rx",         "0xE2");
  AFFECT("100", "dout",       "0xC");
  AFFECT("100", "err_single", "0b0");
  AFFECT("100", "err_double", "0b1");
  AFFECT("100", "syn",        "0b011");

  SAV_GENPAT();
  return 0;
}
