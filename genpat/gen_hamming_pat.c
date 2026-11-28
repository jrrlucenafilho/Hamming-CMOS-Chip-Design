/* gen_hamming_pat.c
 *
 *  Gerador de padroes de teste (.pat) para o projeto Hamming (7,4)
 *  SECDED, usando a biblioteca genpat da Alliance (aula 17).
 *
 *  Uso:
 *      genpat gen_hamming_pat          -> gera hamming_all.pat   (completo)
 *      genpat -D DEMO gen_hamming_pat  -> gera hamming_demo.pat  (amostra)
 *
 *  O programa calcula, em C, exatamente as mesmas equacoes do VHDL, o que
 *  permite comparar a saida esperada (valor com "?") com a simulacao.
 *
 *  Estrutura dos vetores:
 *      - 16 palavras de dados sem erro                        (16 vetores)
 *      - 16 palavras x 8 posicoes de erro simples             (128 vetores)
 *      - 16 palavras x 28 pares de erro duplo                 (448 vetores)
 *      - 3 casos de erro triplo (documentam a limitacao)       (3 vetores)
 *
 *  Em erro duplo o dado de saida NAO e' definido pelo codigo (SECDED nao
 *  corrige dois erros), por isso "dout" recebe "*" (don't care) e apenas
 *  "err_double" e' verificado.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "genpat.h"

// Constantes de tempo (em ns). O padrao usa 20 ns por vetor: 10 ns para
// as entradas se estabilizarem e 10 ns de margem antes de comparar as
// saidas (o caminho critico pos-sintese e' ~3,4 ns).
#define CICLO   20      // periodo de cada vetor
#define MARGEM  10      // atraso ate' comparar as saidas

static int  t = 0;          // data atual do padrao (ns)

// Utilitarios de conversao para string (genpat copia os valores, mas
// usamos buffers proprios para nao depender disso).
static char *dec2str(int v)
{
  static char b[4][32];
  static int  i = 0;
  i = (i + 1) & 3;
  sprintf(b[i], "%d", v);
  return b[i];
}

static char *hex2str(int v, int ndig)
{
  static char b[4][32];
  static int  i = 0;
  i = (i + 1) & 3;
  sprintf(b[i], "0x%0*X", ndig, v & ((1 << (4 * ndig)) - 1));
  return b[i];
}

static char *bit2str(int v)
{
  return v ? "0b1" : "0b0";
}

static char *syn2str(int v)
{
  static char b[4][32];
  static int  i = 0;
  i = (i + 1) & 3;
  sprintf(b[i], "0b%d%d%d", (v >> 2) & 1, (v >> 1) & 1, v & 1);
  return b[i];
}

// Modelo de referencia (o mesmo do VHDL)

// Codificador: dado de 4 bits -> palavra de 8 bits (p1 p2 d0 p3 d1 d2 d3 p0)
static int encode(int d, int *c)
{
  int d0 = (d >> 0) & 1;
  int d1 = (d >> 1) & 1;
  int d2 = (d >> 2) & 1;
  int d3 = (d >> 3) & 1;
  int p1 = d0 ^ d1 ^ d3;
  int p2 = d0 ^ d2 ^ d3;
  int p3 = d1 ^ d2 ^ d3;
  int p0 = d0 ^ d1 ^ d2 ^ d3 ^ p1 ^ p2 ^ p3;

  c[0] = p1;
  c[1] = p2;
  c[2] = d0;
  c[3] = p3;
  c[4] = d1;
  c[5] = d2;
  c[6] = d3;
  c[7] = p0;

  return 0;
}

// Decodificador: palavra de 8 bits -> dado corrigido + sinalizacoes
static int decode(int *r, int *dout, int *single, int *dbl, int *syn)
{
  int i;
  int s0, s1, s2, s, par;
  int rc[8];

  s0 = r[0] ^ r[2] ^ r[4] ^ r[6];
  s1 = r[1] ^ r[2] ^ r[5] ^ r[6];
  s2 = r[3] ^ r[4] ^ r[5] ^ r[6];
  s  = (s2 << 2) | (s1 << 1) | s0;

  par = r[0] ^ r[1] ^ r[2] ^ r[3] ^ r[4] ^ r[5] ^ r[6] ^ r[7];

  for (i = 0; i < 8; i++)
    rc[i] = r[i];

  // corrige apenas quando o numero de erros e' impar
  if (par && s != 0)
    rc[s - 1] ^= 1;

  *dout   = (rc[2] << 0) | (rc[4] << 1) | (rc[5] << 2) | (rc[6] << 3);
  *dbl    = (s != 0) && (par == 0);
  *single = par;
  *syn    = s;

  return 0;
}

// Marca todas as saidas como "don't care" na data t (transicao).
static void dontcare(int t)
{
  AFFECT(dec2str(t), "code",       "0x**");   // 8 bits
  AFFECT(dec2str(t), "rx",         "0x**");
  AFFECT(dec2str(t), "dout",       "0x*");    // 4 bits
  AFFECT(dec2str(t), "err_single", "0b*");
  AFFECT(dec2str(t), "err_double", "0b*");
  AFFECT(dec2str(t), "syn",        "0b***");  // 3 bits
}

// Emissao de um vetor completo no arquivo .pat
//
//  d      : dado de entrada (0..15)
//  emask  : mascara de erro de 8 bits
//  modo   : 0 = sem erro, 1 = erro simples, 2 = erro duplo, 3 = triplo
static void vetor(int d, int emask, int modo, const char *rotulo)
{
  int c[8], r[8];
  int dout, single, dbl, syn;
  int i;

  // 1) codifica e injeta o erro
  encode(d, c);
  for (i = 0; i < 8; i++)
    r[i] = c[i] ^ ((emask >> i) & 1);

  // 2) calcula o que o decodificador deve produzir
  decode(r, &dout, &single, &dbl, &syn);

  // 3) aplica as entradas no inicio do ciclo
  t += CICLO;
  // LABEL exige identificador simples: letras, digitos e "_"
  LABEL((char *) rotulo);
  AFFECT(dec2str(t), "din",   hex2str(d, 1));
  AFFECT(dec2str(t), "emask", hex2str(emask, 2));

  // 3b) invalida as comparacoes enquanto a logica propaga o novo valor.
  // Sem isto, a comparacao no instante exato da troca de entrada falha
  // na simulacao com atraso zero (-zd), pois a saida muda no mesmo
  // instante em que o valor esperado antigo ainda esta' valendo.
  dontcare(t);

  // 4) compara as saidas no fim do ciclo (com margem para o atraso)
  AFFECT(dec2str(t + MARGEM), "code", hex2str(c[7] << 7 | c[6] << 6 | c[5] << 5 |
                                              c[4] << 4 | c[3] << 3 | c[2] << 2 |
                                              c[1] << 1 | c[0], 2));
  AFFECT(dec2str(t + MARGEM), "rx",   hex2str(r[7] << 7 | r[6] << 6 | r[5] << 5 |
                                              r[4] << 4 | r[3] << 3 | r[2] << 2 |
                                              r[1] << 1 | r[0], 2));

  // em erro duplo (e triplo) o dado de saida nao e' garantido
  if (modo >= 2)
    AFFECT(dec2str(t + MARGEM), "dout", "0x*");   // * = don't care
  else
    AFFECT(dec2str(t + MARGEM), "dout", hex2str(dout, 1));

  AFFECT(dec2str(t + MARGEM), "err_single", bit2str(single));
  AFFECT(dec2str(t + MARGEM), "err_double", bit2str(dbl));
  AFFECT(dec2str(t + MARGEM), "syn",        syn2str(syn));
}

int main(int argc, char *argv[])
{
  int  d, i, j;
  int  emask;
  char titulo[64];
  int  demo = 0;

  // modo demonstracao (amostra aleatoria) definido na compilacao
#ifdef DEMO
  demo = 1;
#endif

  if (demo)
    DEF_GENPAT("hamming_demo");
  else
    DEF_GENPAT("hamming_all");

  // unidade de tempo do arquivo .pat (padrao do genpat = ps)
  SETTUNIT("ns");

  // Declaracao dos sinais. A ordem aqui define a ordem das colunas
  // no arquivo .pat e no xpat.
  DECLAR("vdd",  ":2", "B", IN,  "",              "");
  DECLAR("vss",  ":2", "B", IN,  "",              "");
  DECLAR("din",  ":2", "X", IN,  "3 downto 0",    "");
  DECLAR("emask",":2", "X", IN,  "7 downto 0",    "");
  DECLAR("code", ":2", "X", OUT, "7 downto 0",    "");
  DECLAR("rx",   ":2", "X", OUT, "7 downto 0",    "");
  DECLAR("dout", ":2", "X", OUT, "3 downto 0",    "");
  DECLAR("err_single", ":2", "B", OUT, "",        "");
  DECLAR("err_double", ":2", "B", OUT, "",        "");
  DECLAR("syn",  ":2", "B", OUT, "2 downto 0",    "");

  // alimentacao fixa e todas as entradas no instante zero
  // (o genpat exige que todo sinal de entrada tenha valor em 0)
  AFFECT("0", "vdd",   "0b1");
  AFFECT("0", "vss",   "0b0");
  AFFECT("0", "din",   "0x0");
  AFFECT("0", "emask", "0x00");

  if (!demo) {

    // 1) 16 palavras SEM erro: verifica codificacao e decodificacao
    for (d = 0; d < 16; d++) {
      sprintf(titulo, "ok_d%X", d);
      vetor(d, 0x00, 0, titulo);
    }

    // 2) 16 palavras x 8 posicoes de erro SIMPLES (128 vetores)
    for (d = 0; d < 16; d++) {
      for (i = 0; i < 8; i++) {
        emask = 1 << i;
        sprintf(titulo, "e1_d%X_p%d", d, i + 1);
        vetor(d, emask, 1, titulo);
      }
    }

    // 3) 16 palavras x 28 pares de erro DUPLO (448 vetores)
    for (d = 0; d < 16; d++) {
      for (i = 0; i < 8; i++) {
        for (j = i + 1; j < 8; j++) {
          emask = (1 << i) | (1 << j);
          sprintf(titulo, "e2_d%X_p%d_%d", d, i + 1, j + 1);
          vetor(d, emask, 2, titulo);
        }
      }
    }

    // 4) erro TRIPLO: limitacao do SECDED (parece erro simples)
    vetor(0x5, 0x07, 3, "e3_d5");
    vetor(0xA, 0x81, 3, "e3_dA");
    vetor(0xF, 0x2A, 3, "e3_dF");

  } else {

    // Demonstracao com posicoes ALEATORIAS (semente fixa para poder
    // reproduzir a figura do relatorio).
    srand(2026);

    for (i = 0; i < 12; i++) {
      d = rand() & 0x0F;
      if (i < 4)
        emask = 0x00;                          // sem erro
      else if (i < 8)
        emask = 1 << (rand() & 7);             // 1 erro em pos. random
      else {
        emask = 0;
        while (__builtin_popcount(emask) != 2) // 2 erros em pos. random
          emask = (1 << (rand() & 7)) | (1 << (rand() & 7));
      }
      sprintf(titulo, "v%d_d%X_e%02X", i, d, emask);
      vetor(d, emask, __builtin_popcount(emask), titulo);
    }
  }

  SAV_GENPAT();

  return 0;
}
