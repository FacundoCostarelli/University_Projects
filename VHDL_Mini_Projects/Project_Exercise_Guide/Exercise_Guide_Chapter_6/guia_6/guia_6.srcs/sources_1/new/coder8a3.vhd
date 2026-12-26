----------------------------------------------------------------------------------
-- Company: UTN BA
-- Engineer: Facundo Costarelli
-- 
-- Create Date: 12.05.2025 21:09:35
-- Design Name: Coder 8 to 3
-- Module Name: coder8a3 con prioridad - Behavioral
-- Project Name: Exercise 6
-- Target Devices: 
-- Tool Versions: 
-- Description: [ESP] Codificador de prioridad de 8 a 3.
--              [ENG] 8-to-3 priority encoder.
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

entity coder8a3 is
    Port ( w : in STD_LOGIC_VECTOR (7 downto 0);
           y : out STD_LOGIC_VECTOR (2 downto 0));
end coder8a3;

architecture Behavioral of coder8a3 is

begin

-- [ESP] Prioridad => Orden descendente (salidas mayor a menor)  según tabla de verdad
-- [ENG] Priority => descending order (highest output first) according to the truth table
y <= "111" when (w(7) = '1') else
     "110" when (w(6) = '1') else
     "101" when (w(5) = '1') else
     "100" when (w(4) = '1') else
     "011" when (w(3) = '1') else
     "010" when (w(2) = '1') else
     "001" when (w(1) = '1') else
     "000" when (w(0) = '1') else
     "000";


end Behavioral;
