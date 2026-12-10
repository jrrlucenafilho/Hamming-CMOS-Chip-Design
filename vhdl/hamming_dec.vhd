-- hamming_dec.vhd
--
-- Decodificador do codigo SECDED (Hamming (7,4) + paridade global).
--
-- Entrada : r(7:0)   -> palavra recebida (p1 p2 d0 p3 d1 d2 d3 p0)
-- Saidas  : d(3:0)   -> dado corrigido (se houve erro simples)
--           single   -> '1' quando o numero de erros e' IMPAR (1 ou 3)
--           double   -> '1' quando o numero de erros e' PAR e nao nulo (2)
--           syn(2:0) -> sindrome (= posicao do erro, 1..7, se erro simples)
--
-- Sindrome (cada bit cobre as posicoes de mesmo peso binario):
--
--    s(0) = r(0) xor r(2) xor r(4) xor r(6)     (posicoes 1,3,5,7)
--    s(1) = r(1) xor r(2) xor r(5) xor r(6)     (posicoes 2,3,6,7)
--    s(2) = r(3) xor r(4) xor r(5) xor r(6)     (posicoes 4,5,6,7)
--
-- Paridade global:
--
--    par = r(0) xor r(1) xor ... xor r(7)
--
-- Regra de decisao:
--
--    s = 0, par = 0  -> sem erro
--    s = 0, par = 1  -> erro no p0 (dado correto, sinaliza erro simples)
--    s != 0, par = 1 -> erro simples: corrige o bit indicado por s
--    s != 0, par = 0 -> erro duplo: NAO corrige, apenas sinaliza
--
-- So' aplicamos a correcao quando par = 1 (numero impar de erros). Num erro
-- duplo a sindrome aponta para uma posicao qualquer, sem relacao com os
-- bits realmente errados, e corrigir ali pioraria a palavra.

library IEEE;
use IEEE.std_logic_1164.all;

entity hamming_dec is
  port (
    vdd    : in  std_logic;                     -- alimentacao (exigida pela sxlib)
    vss    : in  std_logic;                     -- terra
    r      : in  std_logic_vector(7 downto 0);  -- palavra recebida
    d      : out std_logic_vector(3 downto 0);  -- dado corrigido
    single : out std_logic;                     -- erro simples (corrigido)
    double : out std_logic;                     -- erro duplo (detectado)
    syn    : out std_logic_vector(2 downto 0)   -- sindrome
  );
end hamming_dec;

architecture dataflow of hamming_dec is

  signal s   : std_logic_vector(2 downto 0);  -- sindrome
  signal par : std_logic;                     -- paridade global recebida
  signal any : std_logic;                     -- '1' se sindrome /= 000

  -- mascaras de correcao: f(i) = '1' quando s aponta a posicao i+1
  signal f0, f1, f2, f3, f4, f5, f6 : std_logic;

  -- palavra corrigida
  signal rc : std_logic_vector(7 downto 0);

begin

  -- 1) sindrome
  s(0) <= r(0) xor r(2) xor r(4) xor r(6);
  s(1) <= r(1) xor r(2) xor r(5) xor r(6);
  s(2) <= r(3) xor r(4) xor r(5) xor r(6);

  -- 2) paridade global recebida (deve ser 0 quando nao ha erro)
  par <= r(0) xor r(1) xor r(2) xor r(3) xor
         r(4) xor r(5) xor r(6) xor r(7);

  -- 3) decodificacao da sindrome: um "one-hot" de 7 bits.
  --    Escrito como equacoes (e nao como comparacao com vetor) para
  --    gerar diretamente portas AND/INV no mapeamento para a sxlib.
  f0 <= (not s(2)) and (not s(1)) and (s(0));   -- posicao 1
  f1 <= (not s(2)) and (     s(1)) and (not s(0));   -- posicao 2
  f2 <= (not s(2)) and (     s(1)) and (     s(0));   -- posicao 3
  f3 <= (     s(2)) and (not s(1)) and (not s(0));   -- posicao 4
  f4 <= (     s(2)) and (not s(1)) and (     s(0));   -- posicao 5
  f5 <= (     s(2)) and (     s(1)) and (not s(0));   -- posicao 6
  f6 <= (s(2)) and (s(1)) and (s(0));           -- posicao 7

  -- 4) correcao bit a bit. O AND com "par" habilita a correcao apenas
  --    quando o numero de erros e' impar. O bit p0 (r(7)) nunca e'
  --    corrigido: se ele for o unico errado, o dado ja esta correto.
  rc(0) <= r(0) xor (f0 and par);
  rc(1) <= r(1) xor (f1 and par);
  rc(2) <= r(2) xor (f2 and par);
  rc(3) <= r(3) xor (f3 and par);
  rc(4) <= r(4) xor (f4 and par);
  rc(5) <= r(5) xor (f5 and par);
  rc(6) <= r(6) xor (f6 and par);
  rc(7) <= r(7);

  -- 5) extracao dos 4 bits de dado (posicoes 3, 5, 6 e 7)
  d(0) <= rc(2);
  d(1) <= rc(4);
  d(2) <= rc(5);
  d(3) <= rc(6);

  -- 6) sinalizacoes
  any    <= s(2) or s(1) or s(0);
  double <= any and (not par);   -- sindrome != 0 e paridade par -> 2 erros
  single <= par;                 -- paridade impar -> 1 erro (ou 3, limitacao)

  syn <= s;

end dataflow;
