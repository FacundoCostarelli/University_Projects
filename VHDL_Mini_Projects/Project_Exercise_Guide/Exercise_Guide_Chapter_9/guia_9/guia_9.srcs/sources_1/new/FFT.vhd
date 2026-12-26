----------------------------------------------------------------------------------
-- Company: 
-- Engineer: 
-- 
-- Create Date: 18.06.2025 12:33:43
-- Design Name: 
-- Module Name: FFT - Behavioral
-- Project Name: 
-- Target Devices: 
-- Tool Versions: 
-- Description: [ESP] Flip-flop T con reset sincrónico y enable.
--              [ENG] T flip-flop with synchronous reset and enable.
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

-- [ESP] flip-flop T con reset sincronico / [ENG] T flip-flop with synchronous reset

entity FFT is
    Port ( clk : in std_logic;
           rst : in std_logic;
             t : in std_logic;
             q : out std_logic);
end FFT;

architecture Behavioral of FFT is
    signal q_s: std_logic;

begin

    q <= q_s;
    process(clk)
    begin
        if(rising_edge (clk)) then
            if(rst = '1') then
                q_s <= '0';
            elsif(t = '1') then -- [ESP] t en 1 implica "negar" el dato "q" y mandarlo ese dato al cable de "q" / [ENG] t = 1 means the "q" data is inverted and sent back to "q"
                q_s <= not q_s; -- [ESP] solo con una signal puedo negar un dato de un cable y que en ese mismo cable se asigne el dato negado / [ENG] only a signal allows inverting a value and assigning it back to the same signal
            end if;
        end if;
    end process;

end Behavioral;
