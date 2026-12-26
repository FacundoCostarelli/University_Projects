----------------------------------------------------------------------------------
-- Company: 
-- Engineer: 
-- 
-- Create Date: 16.07.2025 12:05:54
-- Design Name: 
-- Module Name: myCntRing - Behavioral
-- Project Name: 
-- Target Devices: 
-- Tool Versions: 
-- Description: [ESP] Contador en anillo de N bits con reset sincrónico y enable.
--              [ENG] N-bit ring counter with synchronous reset and enable.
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

-- Uncomment the following library declaration if using
-- arithmetic functions with Signed or Unsigned values
--use IEEE.NUMERIC_STD.ALL;

-- Uncomment the following library declaration if instantiating
-- any Xilinx leaf cells in this code.
--library UNISIM;
--use UNISIM.VComponents.all;

entity myCntRing is
    Generic (N: integer := 4);
    Port ( clk : in std_logic;
           rst : in std_logic;
           ena : in std_logic;
           q : out std_logic_vector (N - 1 downto 0));
end myCntRing;

architecture Behavioral of myCntRing is
    signal q_S :std_logic_vector (N - 1 downto 0);

begin

process (clk)   
begin
    if (rising_edge (clk)) then
        if (rst = '1') then -- [ESP] rst tiene prioridad frente a ena siempre / [ENG] rst always takes priority over ena
            q_S <= ('1',others => '0'); -- [ESP] inicializa con solo un bit en '1' / [ENG] starts with a single bit at '1'
        else
            if (ena = '1') then
                q_S <= q_S (N - 2 downto 0) & q_S(N - 1); -- [ESP] rotación / [ENG] rotation          
            end if;
        end if;
    end if;    
end process;
            
    q <= q_S;

end Behavioral;

