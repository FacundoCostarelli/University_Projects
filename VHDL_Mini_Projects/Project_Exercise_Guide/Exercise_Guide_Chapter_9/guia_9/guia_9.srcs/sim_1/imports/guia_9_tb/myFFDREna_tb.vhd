-- [ESP] Banco de pruebas de myFFDREna.
-- [ENG] Testbench for myFFDREna.
library IEEE;
use IEEE.STD_LOGIC_1164.ALL;

entity myFFDREna_tb is
--  Port ( );
end myFFDREna_tb;

architecture Behavioral of myFFDREna_tb is
component myFFDREna is
    Port ( clk : in std_logic;
           rst : in std_logic;
           ena : in std_logic;
           d : in std_logic;
           q : out std_logic);
end component;

signal rst : std_logic;
signal ena : std_logic;
signal d : std_logic;
signal q : std_logic;

    -- Clk --
    signal clk : std_logic := '0';
    constant clk_period : time := 10 ns;
begin

-- [ESP] Instancia de la unidad bajo prueba (UUT) / [ENG] Instantiate the Unit Under Test (UUT) --
uut: myFFDREna 
    Port map ( clk => clk,
               rst => rst,
               ena => ena,
               d => d,
               q => q);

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
    ena <= '0'; d <= '0';
    wait until falling_edge (rst); 
    ena <= '1'; d <= '0'; wait for 100 ns;
    ena <= '1'; d <= '1'; wait for 100 ns;
    ena <= '0'; d <= '0'; wait for 100 ns;
    ena <= '0'; d <= '1'; wait for 100 ns;
    wait;    
end process;


end Behavioral;
