----------------------------------------------------------------------------------
-- Company: 
-- Engineer: 
-- 
-- Create Date: 16.07.2025 16:34:33
-- Design Name: 
-- Module Name: myEdgeDetector - Behavioral
-- Project Name: 
-- Target Devices: 
-- Tool Versions: 
-- Description: [ESP] Detecta flancos ascendentes y descendentes de d.
--              [ENG] Detects rising and falling edges of d.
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


entity myEdgeDetector is
    Port (  clk : in std_logic;
            rst : in std_logic;
              d : in std_logic;
    ascendente : out std_logic;
    descendente : out std_logic);
end myEdgeDetector;

architecture Behavioral of myEdgeDetector is
    signal d_anterior: std_logic;
    

begin

process(clk)
begin
    if(rising_edge(clk)) then
        if(rst = '1') then
            d_anterior  <= '0';
            ascendente  <= '0';
            descendente <= '0';
        else            
            if(d = '1' and d_anterior = '0') then 
                ascendente  <= '1';
                descendente <= '0';
            elsif(d = '0' and d_anterior = '1') then
                ascendente  <= '0';
                descendente <= '1';
            else
                ascendente  <= '0';
                descendente <= '0';               
            end if;
            
            d_anterior <= d;  -- [ESP] Actualiza al final del proceso / [ENG] Updated at the end of the process
            
        end if;
    end if;

end process;

end Behavioral;
