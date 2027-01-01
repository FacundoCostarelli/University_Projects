-- [ESP] Banco de pruebas de sumadorRestador.
-- [ENG] Testbench for sumadorRestador.
library IEEE;
use IEEE.STD_LOGIC_1164.ALL;

entity sumadorRestador_tb is
Generic (N: integer := 4);
--  Port ( );
end sumadorRestador_tb;

architecture Behavioral of sumadorRestador_tb is

component SumadorRestador_N_Bits_Signed_Overflow is
    Generic (N: integer := 4);
    Port ( a : in STD_LOGIC_VECTOR (N - 1 downto 0);
           b : in STD_LOGIC_VECTOR (N - 1 downto 0);
           sel : in STD_LOGIC;
           ov : out STD_LOGIC;
           res : out STD_LOGIC_VECTOR (N - 1 downto 0));
end component;

    signal a : STD_LOGIC_VECTOR (N - 1 downto 0);
    signal b : STD_LOGIC_VECTOR (N - 1 downto 0);
    signal s_r : STD_LOGIC;
    signal ov : STD_LOGIC;
    signal resultado : STD_LOGIC_VECTOR (N - 1 downto 0);

begin

uut: SumadorRestador_N_Bits_Signed_Overflow PORT MAP (
      a => a,          
      b => b,
      sel => s_r,
      ov => ov,
      res => resultado
    );

stim_proc: process
begin
	
	-- [ESP] SUMA / [ENG] ADDITION --
	b <= X"1"; a <= X"1"; s_r <='1';    wait for 100 ns; -- 1 + 1
	b <= X"7"; a <= X"1"; s_r <='1';    wait for 100 ns; -- 7 + 1 (overflow)
	b <= X"7"; a <= X"F"; s_r <='1';    wait for 100 ns; -- 7 + - 1
    
    -- [ESP] Resta / [ENG] Subtraction --
	b <= X"F"; a <= X"F"; s_r <='0';    wait for 100 ns; -- -1 - -1
	b <= X"8"; a <= X"F"; s_r <='0';    wait for 100 ns; -- -8 - -1 
	b <= X"8"; a <= X"1"; s_r <='0';    wait for 100 ns; -- -8 - 1 (overflow)
    wait;
    
end process;


end Behavioral;
