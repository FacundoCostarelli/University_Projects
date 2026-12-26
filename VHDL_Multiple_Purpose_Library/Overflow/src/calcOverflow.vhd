----------------------------------------------------------------------------------
-- Company: 
-- Engineer: 
-- 
-- Create Date: 26.05.2025 00:49:43
-- Design Name: 
-- Module Name: calcOverflow - Behavioral
-- Project Name: 
-- Target Devices: 
-- Tool Versions: 
-- Description: [ESP] Calcula el overflow de una suma o resta a partir de los signos.
--              [ENG] Computes the overflow of an addition or subtraction from the signs.
-- 
-- Dependencies: 
-- 
-- Revision:
-- Revision 0.01 - File Created
-- Additional Comments:
-- 
----------------------------------------------------------------------------------


library IEEE;
use IEEE.STD_LOGIC_1164.ALL;
use IEEE.NUMERIC_STD.ALL;

-- Uncomment the following library declaration if instantiating
-- any Xilinx leaf cells in this code.
--library UNISIM;
--use UNISIM.VComponents.all;

entity calcOverflow is
    Port ( a : in STD_LOGIC;  -- [ESP] operando a (Sign bit) / [ENG] operand a (sign bit)
           b : in STD_LOGIC;  -- [ESP] operando b (Sign bit) / [ENG] operand b (sign bit)
           r : in STD_LOGIC;  -- [ESP] resultado de operacion (Sign bit) / [ENG] operation result (sign bit)
           op : in STD_LOGIC; -- [ESP] Si vale 0 es suma, si vale 1 es resta / [ENG] 0 means addition, 1 means subtraction
           ov : out STD_LOGIC); -- [ESP] Flag de overflow / [ENG] Overflow flag
end calcOverflow;

architecture Behavioral of calcOverflow is
    signal in_S: std_logic_vector (3 downto 0);
begin

in_S <= op & r & b & a; -- [ESP] Posiciones de los bits: [3][2][1][0] / [ENG] Bit positions: [3][2][1][0]

with in_S select
    ov <= '1' when "0011" | "0100" | "1010" | "1101", -- [ESP] La barra | siginifica or / [ENG] The | bar means or 
          '0' when others;


end Behavioral;
