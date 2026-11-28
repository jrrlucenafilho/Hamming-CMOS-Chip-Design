-- hamming_enc.vhd
--
-- Codificador Hamming (7,4) com bit extra de paridade global (SECDED).
--
-- Entrada : d(3:0)  -> 4 bits de dado  (d0 = d(0) ... d3 = d(3))
-- Saida   : c(7:0)  -> 8 bits transmitidos, na ordem:
--
--        c(0) = p1   c(1) = p2   c(2) = d0   c(3) = p3
--        c(4) = d1   c(5) = d2   c(6) = d3   c(7) = p0
--
-- Sendo p1, p2 e p3 os bits de paridade do Hamming (7,4):
--
--        p1 = d0 xor d1 xor d3
--        p2 = d0 xor d2 xor d3
--        p3 = d1 xor d2 xor d3
--
-- e p0 a paridade global (paridade par de toda a palavra transmitida):
--
--        p0 = d0 xor d1 xor d2 xor d3 xor p1 xor p2 xor p3
--
-- Sem p0 tem-se o Hamming (7,4) classico, que corrige 1 erro mas NAO
-- detecta 2 erros. Com p0 (8 bits no total) o codigo vira SECDED:
-- corrige 1 erro (SEC) e detecta 2 erros (DED).
--
-- O codigo e' puramente combinacional e escrito em VHDL dataflow, que e'
-- o subconjunto aceito pelo vasy (sem process, sem numeric_std).

library IEEE;
use IEEE.std_logic_1164.all;

entity hamming_enc is
  port (
    vdd : in  std_logic;                    -- alimentacao (exigida pela sxlib)
    vss : in  std_logic;                    -- terra
    d   : in  std_logic_vector(3 downto 0); -- dado de 4 bits
    c   : out std_logic_vector(7 downto 0)  -- palavra codificada de 8 bits
  );
end hamming_enc;

architecture dataflow of hamming_enc is

  -- bits de paridade calculados internamente
  signal p1 : std_logic;
  signal p2 : std_logic;
  signal p3 : std_logic;
  signal p0 : std_logic;

begin

  -- paridades de Hamming (cada uma cobre as posicoes 1,2,4 do codigo)
  p1 <= d(0) xor d(1) xor d(3);   -- posicao 1: d0(3), d1(5), d3(7)
  p2 <= d(0) xor d(2) xor d(3);   -- posicao 2: d0(3), d2(6), d3(7)
  p3 <= d(1) xor d(2) xor d(3);   -- posicao 4: d1(5), d2(6), d3(7)

  -- paridade global: XOR de todos os bits (inclusive as paridades).
  -- Garante numero par de 1s na palavra de 8 bits.
  p0 <= d(0) xor d(1) xor d(2) xor d(3) xor p1 xor p2 xor p3;

  -- montagem da palavra transmitida. A ordem das posicoes e' a do
  -- Hamming padrao (1,2,3,4,5,6,7) mais o bit global no fim:
  --   1=p1  2=p2  3=d0  4=p3  5=d1  6=d2  7=d3  8=p0
  c(0) <= p1;
  c(1) <= p2;
  c(2) <= d(0);
  c(3) <= p3;
  c(4) <= d(1);
  c(5) <= d(2);
  c(6) <= d(3);
  c(7) <= p0;

end dataflow;
