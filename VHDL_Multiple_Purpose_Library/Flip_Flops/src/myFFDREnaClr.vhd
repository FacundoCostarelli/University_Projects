----------------------------------------------------------------------------------
-- Company: 
-- Engineer: 
-- 
-- Create Date: 18.06.2025 11:31:35
-- Design Name: 
-- Module Name: myFFDREnaClr - Behavioral
-- Project Name: 
-- Target Devices: 
-- Tool Versions: 
-- Description: [ESP] Flip-flop D con reset, enable y clear.
--              [ENG] D flip-flop with reset, enable and clear.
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

entity myFFDREnaClr is
    Port ( clk : in std_logic;
           rst : in std_logic;
           ena : in std_logic;
           clr : in std_logic;
             d : in std_logic;
             q : out std_logic);
end myFFDREnaClr;

architecture Behavioral of myFFDREnaClr is

begin

  process(clk, clr)
        begin
            if(clr = '1') then -- [ESP] Clear asincronico / [ENG] Asynchronous clear
                q <= '0';
            elsif(rising_edge(clk)) then
                if(ena = '1') then -- [ESP] Enable, para FFD Sinc --> va justo debajo del if que evalua el "clk" / [ENG] Synchronous enable --> goes right under the if that checks "clk"
                    if (rst = '1') then -- [ESP] Reset Sinc --> va justo debajo del if que evalua "clk" / [ENG] Synchronous reset --> goes right under the if that checks "clk"
                        q <= '0';
                    else
                        q <= d;
                    end if;
                end if;
            end if;
        end process;  
end Behavioral;
