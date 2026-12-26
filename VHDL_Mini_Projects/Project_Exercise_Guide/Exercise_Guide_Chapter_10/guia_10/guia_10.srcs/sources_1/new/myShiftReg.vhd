----------------------------------------------------------------------------------
-- Company: 
-- Engineer: 
-- 
-- Create Date: 15.07.2025 18:38:33
-- Design Name: 
-- Module Name: myShiftReg - Behavioral
-- Project Name: 
-- Target Devices: 
-- Tool Versions: 
-- Description: [ESP] Registro de desplazamiento de N bits con carga paralela y enable.
--              [ENG] N-bit shift register with parallel load and enable.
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

entity myShiftReg is
    Generic (N: integer := 4);
    Port ( clk : in std_logic;
           rst : in std_logic; -- [ESP] rst sincronico / [ENG] synchronous rst
           ena : in std_logic;
           si : in std_logic;
           so : out std_logic;
           po : out std_logic_vector (N - 1 downto 0);-- [ESP] dato q / [ENG] q data
           pi : in std_logic_vector (N - 1 downto 0); -- [ESP] dato d / [ENG] d data
           pl : in std_logic);
end myShiftReg;

architecture Behavioral of myShiftReg is
signal Out_S:std_logic_vector (N - 1 downto 0);

begin
    
process (clk)   
begin
    if (rising_edge (clk)) then
        if (rst = '1') then -- [ESP] rst tiene prioridad frente a ena siempre / [ENG] rst always takes priority over ena
            Out_S <= (others => '0');
        else
            if (ena = '1') then
                if (pl = '0') then
                    Out_S <= Out_S (N - 2 downto 0) & si; -- [ESP] > Salida serie / [ENG] > Serial output
                else
                    Out_S <= pi; -- [ESP] > Salida carga paralelo / [ENG] > Parallel output
                end if;
            end if;
        end if;
    end if;
end process;
    
    so <= Out_S(N-1); 
    po <= Out_S;
    
end Behavioral;