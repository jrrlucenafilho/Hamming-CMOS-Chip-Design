/* hamming_top_chip.c
 *
 *  Chip completo: nucleo (hamming_top_core) mais o pad ring da padlib.
 *  Segue o roteiro da Aula 18.
 */

#include <genlib.h>

/* ck, vdde, vddi, vsse, vssi de cada pad */
#define POWER "vdde","vdd","vsse","vss",NULL
#define CK    "cki"

int main(void)
{
  int i;
  char nome[64];

  GENLIB_DEF_LOFIG("hamming_top_chip");

  /* portas externas do chip */
  GENLIB_LOCON("din[3:0]", IN, "din[3:0]");
  GENLIB_LOCON("emask[7:0]", IN, "emask[7:0]");
  GENLIB_LOCON("code[7:0]", OUT, "code[7:0]");
  GENLIB_LOCON("rx[7:0]", OUT, "rx[7:0]");
  GENLIB_LOCON("dout[3:0]", OUT, "dout[3:0]");
  GENLIB_LOCON("err_single", OUT, "err_single");
  GENLIB_LOCON("err_double", OUT, "err_double");
  GENLIB_LOCON("syn[2:0]", OUT, "syn[2:0]");
  GENLIB_LOCON("vdde", IN, "vdde");
  GENLIB_LOCON("vdd", IN, "vdd");
  GENLIB_LOCON("vsse", IN, "vsse");
  GENLIB_LOCON("vss", IN, "vss");
  GENLIB_LOCON("ck", IN, "ck");

  /* o nucleo */
  GENLIB_LOINSE("hamming_top_core", "core",
    "vdd => vdd",
    "vss => vss",
    "din[3:0] => dini[3:0]",
    "emask[7:0] => emaski[7:0]",
    "code[7:0] => codei[7:0]",
    "rx[7:0] => rxi[7:0]",
    "dout[3:0] => douti[3:0]",
    "err_single => err_singlei",
    "err_double => err_doublei",
    "syn[2:0] => syni[2:0]",
    NULL);

  /* pads de entrada */
  for (i = 0; i < 4; i++) {
    sprintf(nome, "p_din%d", i);
    GENLIB_LOINS("pi_sp", nome, GENLIB_ELM("din", i), GENLIB_ELM("dini", i), CK, POWER);
  }
  for (i = 0; i < 8; i++) {
    sprintf(nome, "p_emask%d", i);
    GENLIB_LOINS("pi_sp", nome, GENLIB_ELM("emask", i), GENLIB_ELM("emaski", i), CK, POWER);
  }

  /* pads de saida */
  for (i = 0; i < 8; i++) {
    sprintf(nome, "p_code%d", i);
    GENLIB_LOINS("po_sp", nome, GENLIB_ELM("codei", i), GENLIB_ELM("code", i), CK, POWER);
  }
  for (i = 0; i < 8; i++) {
    sprintf(nome, "p_rx%d", i);
    GENLIB_LOINS("po_sp", nome, GENLIB_ELM("rxi", i), GENLIB_ELM("rx", i), CK, POWER);
  }
  for (i = 0; i < 4; i++) {
    sprintf(nome, "p_dout%d", i);
    GENLIB_LOINS("po_sp", nome, GENLIB_ELM("douti", i), GENLIB_ELM("dout", i), CK, POWER);
  }
  GENLIB_LOINS("po_sp", "p_err_single", "err_singlei", "err_single", CK, POWER);
  GENLIB_LOINS("po_sp", "p_err_double", "err_doublei", "err_double", CK, POWER);
  for (i = 0; i < 3; i++) {
    sprintf(nome, "p_syn%d", i);
    GENLIB_LOINS("po_sp", nome, GENLIB_ELM("syni", i), GENLIB_ELM("syn", i), CK, POWER);
  }

  GENLIB_LOINS("pck_sp", "p_ck", "ck", "cki", POWER);

  /* pads de alimentacao */
  GENLIB_LOINS("pvddick_sp", "p_vddick0", "ckc", CK, POWER);
  GENLIB_LOINS("pvssick_sp", "p_vssick0", "ckc", CK, POWER);
  GENLIB_LOINS("pvddeck_sp", "p_vddeck0", "ckc", CK, POWER);
  GENLIB_LOINS("pvsseck_sp", "p_vsseck0", "ckc", CK, POWER);

  GENLIB_SAVE_LOFIG();
  return 0;
}
