-- [ESP] Banco de pruebas de ejemploMoore.
-- [ENG] Testbench for ejemploMoore.
library IEEE;
use IEEE.STD_LOGIC_1164.ALL;
use IEEE.NUMERIC_STD.ALL;

entity ejemploMoore_tb is

end ejemploMoore_tb;

architecture Behavioral of ejemploMoore_tb is
component ejemploMoore is
    Port ( clk : in std_logic;
           rst : in std_logic;
           entrada : in std_logic;
           salida : out std_logic;
           salidaR : out std_logic
           );    
end component;

    signal rst : std_logic;
    signal entrada : std_logic;
    signal salida : std_logic;
    signal salidaR : std_logic;

    -- Clk --
    signal clk : std_logic := '0';
    constant clk_period : time := 10 ns;
    
begin

uut: ejemploMoore 
    Port map( clk => clk,
              rst => rst,
              entrada => entrada,
              salida => salida,
              salidaR => salidaR);    

-- [ESP] Proceso de reloj / [ENG] Clock process --
clk_process :process
begin
    clk <= '0';     wait for clk_period/2;
    clk <= '1';     wait for clk_period/2;
end process;

-- [ESP] Proceso de reset / [ENG] Reset process --
resetProc :process
begin      
    rst <= '1';     wait for 50 ns;
    rst <= '0';     wait;
end process;

-- [ESP] Proceso de estímulos / [ENG] Stimulus process --
stimProc :process
begin      
    entrada <= '0';
    wait until falling_edge (rst); 
    wait until rising_edge (clk);
    wait until falling_edge (clk);
    entrada <= '1';
    wait until rising_edge (clk);
    entrada <= '0';
    wait;    
end process;


end Behavioral;
