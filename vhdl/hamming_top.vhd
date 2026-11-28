-- hamming_top.vhd
--
-- Circuito completo: codificador Hamming(7,4) + paridade global (SECDED)
-- + canal com injecao de erro + decodificador com correcao.
--
-- Diagrama de blocos:
--
--     din(3:0) --> [ CODIFICADOR ] --> code(7:0) --+
--                                                  |  XOR  --> rx(7:0) --> [ DECODIFICADOR ] --> dout(3:0)
--                                     emask(7:0) --+                                        --> err_single
--                                                                                          --> err_double
--                                                                                          --> syn(2:0)
--
-- A mascara "emask" injeta erros de forma controlada, o que permite
-- demonstrar correcao e deteccao sem alterar o circuito:
--
--     emask = 00000000  -> nenhum erro
--     emask com 1 bit   -> erro simples (corrigido)
--     emask com 2 bits  -> erro duplo   (detectado, nao corrigido)
--
-- Nota sobre a estrutura deste arquivo: esta e' a versao sem hierarquia
-- (uma unica entidade, sem componentes). O vasy nao achata o circuito:
-- com componentes ele gera um .vst estrutural e deixa a logica de
-- ligacao num .vbe separado. O boog consome o .vbe do circuito inteiro
-- (e nao le .vst), que nesse caso nao existe.
--
-- As versoes modulares e comentadas bloco a bloco estao em
-- hamming_enc.vhd e hamming_dec.vhd (ambas sintetizaveis
-- individualmente com vasy). As equacoes aqui sao exatamente as mesmas.

library IEEE;
use IEEE.std_logic_1164.all;

entity hamming_top is
  port (
    vdd        : in  std_logic;                     -- alimentacao (exigida pela sxlib)
    vss        : in  std_logic;                     -- terra
    din        : in  std_logic_vector(3 downto 0);  -- dado a transmitir
    emask      : in  std_logic_vector(7 downto 0);  -- mascara de erro
    code       : out std_logic_vector(7 downto 0);  -- palavra codificada
    rx         : out std_logic_vector(7 downto 0);  -- palavra recebida
    dout       : out std_logic_vector(3 downto 0);  -- dado recuperado
    err_single : out std_logic;                     -- erro simples
    err_double : out std_logic;                     -- erro duplo
    syn        : out std_logic_vector(2 downto 0)   -- sindrome
  );
end hamming_top;

architecture dataflow of hamming_top is

  -- sinais internos
  signal p1, p2, p3, p0 : std_logic;                -- paridades geradas
  signal c              : std_logic_vector(7 downto 0);  -- palavra codificada
  signal r              : std_logic_vector(7 downto 0);  -- palavra recebida

  signal s   : std_logic_vector(2 downto 0);        -- sindrome
  signal par : std_logic;                           -- paridade global de r
  signal any : std_logic;                           -- sindrome /= 000

  signal f0, f1, f2, f3, f4, f5, f6 : std_logic;    -- mascaras de correcao
  signal rc  : std_logic_vector(7 downto 0);        -- palavra corrigida

begin

  -- 1) codificador (mesmas equacoes de hamming_enc.vhd)
  p1 <= din(0) xor din(1) xor din(3);
  p2 <= din(0) xor din(2) xor din(3);
  p3 <= din(1) xor din(2) xor din(3);

  -- paridade global: numero par de 1s na palavra de 8 bits
  p0 <= din(0) xor din(1) xor din(2) xor din(3) xor p1 xor p2 xor p3;

  -- montagem: posicoes 1..7 do Hamming + p0 no fim
  c(0) <= p1;
  c(1) <= p2;
  c(2) <= din(0);
  c(3) <= p3;
  c(4) <= din(1);
  c(5) <= din(2);
  c(6) <= din(3);
  c(7) <= p0;

  code <= c;

  -- 2) canal ruidoso (injecao controlada de erro)
  r(0) <= c(0) xor emask(0);
  r(1) <= c(1) xor emask(1);
  r(2) <= c(2) xor emask(2);
  r(3) <= c(3) xor emask(3);
  r(4) <= c(4) xor emask(4);
  r(5) <= c(5) xor emask(5);
  r(6) <= c(6) xor emask(6);
  r(7) <= c(7) xor emask(7);

  rx <= r;

  -- 3) decodificador (mesmas equacoes de hamming_dec.vhd)
  -- sindrome: cada bit cobre as posicoes de mesmo peso binario
  s(0) <= r(0) xor r(2) xor r(4) xor r(6);
  s(1) <= r(1) xor r(2) xor r(5) xor r(6);
  s(2) <= r(3) xor r(4) xor r(5) xor r(6);

  -- paridade global recebida (0 quando nao ha erro)
  par <= r(0) xor r(1) xor r(2) xor r(3) xor
         r(4) xor r(5) xor r(6) xor r(7);

  -- decodificacao da sindrome em 7 sinais "one-hot"
  f0 <= (not s(2)) and (not s(1)) and (     s(0));
  f1 <= (not s(2)) and (     s(1)) and (not s(0));
  f2 <= (not s(2)) and (     s(1)) and (     s(0));
  f3 <= (     s(2)) and (not s(1)) and (not s(0));
  f4 <= (     s(2)) and (not s(1)) and (     s(0));
  f5 <= (     s(2)) and (     s(1)) and (not s(0));
  f6 <= (     s(2)) and (     s(1)) and (     s(0));

  -- correcao: so' quando "par" = 1 (numero impar de erros).
  -- r(7) = p0 nunca precisa ser corrigido.
  rc(0) <= r(0) xor (f0 and par);
  rc(1) <= r(1) xor (f1 and par);
  rc(2) <= r(2) xor (f2 and par);
  rc(3) <= r(3) xor (f3 and par);
  rc(4) <= r(4) xor (f4 and par);
  rc(5) <= r(5) xor (f5 and par);
  rc(6) <= r(6) xor (f6 and par);
  rc(7) <= r(7);

  -- extracao do dado (posicoes 3, 5, 6 e 7)
  dout(0) <= rc(2);
  dout(1) <= rc(4);
  dout(2) <= rc(5);
  dout(3) <= rc(6);

  -- sinalizacoes
  any        <= s(2) or s(1) or s(0);
  err_double <= any and (not par);   -- 2 erros: sindrome /= 0 e paridade par
  err_single <= par;                 -- 1 erro (ou 3: limitacao do SECDED)

  syn <= s;

end dataflow;
