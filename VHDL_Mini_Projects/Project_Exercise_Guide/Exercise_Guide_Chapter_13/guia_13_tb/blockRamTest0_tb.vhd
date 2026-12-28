----------------------------------------------------------------------------------
-- Company: 
-- Engineer: 
-- 
-- Create Date: 27.08.2024 20:36:03
-- Design Name: 
-- Module Name: blockRamTest0_tb - Behavioral
-- Project Name: 
-- Target Devices: 
-- Tool Versions: 
-- Description: [ESP] Banco de pruebas de blockRamTest0.
--              [ENG] Testbench for blockRamTest0.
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

entity blockRamTest0_tb is
--  Port ( );
end blockRamTest0_tb;

architecture Behavioral of blockRamTest0_tb is
component blockRamTest0
port (
clka : in std_logic;
wea : in std_logic_vector(0 DOWNTO 0);
addra : in std_logic_vector(9 DOWNTO 0);
dina : in std_logic_vector(15 DOWNTO 0);
douta : out std_logic_vector(15 DOWNTO 0)
);
end component;

    -- [ESP] Declaración de señales en el testbench / [ENG] Testbench signal declarations
    signal wea   : std_logic_vector(0 downto 0);
    signal addra : std_logic_vector(9 downto 0); -- [ESP] depende del tamaño de tu BRAM / [ENG] depends on the BRAM size
    signal dina  : std_logic_vector(15 downto 0); -- [ESP] depende del ancho de datos / [ENG] depends on the data width
    signal douta : std_logic_vector(15 downto 0);

-- Clk --
signal clka : std_logic := '0';
constant clk_period : time := 10 ns;

begin

-- [ESP] Instancia de la unidad bajo prueba (UUT) / [ENG] Instantiate the Unit Under Test (UUT) --
uut: blockRamTest0 port map (
        clka => clka,
        wea => wea,
        addra => addra,
        dina => dina,
        douta => douta
    );

-- [ESP] Proceso de reloj / [ENG] Clock process --
clk_process :process
begin
    clka <= '0';     wait for clk_period/2;
    clka <= '1';     wait for clk_period/2;
end process;

StimProcess : process
begin
    -- [ESP] Lecturas iniciales (antes de escribir) / [ENG] Initial reads (before writing)
    wea <= "0";
    dina <= (others => '0');

    addra <= "00" & X"00";
    wait until rising_edge(clka);
    
    addra <= "00" & X"01";
    wait until rising_edge(clka);
    
    addra <= "00" & X"02";
    wait until rising_edge(clka);

    addra <= "00" & X"03";
    wait until rising_edge(clka);

    addra <= "00" & X"04";
    wait until rising_edge(clka);

    -- [ESP] Escritura en 0x004 / [ENG] Write to 0x004
    wea   <= "1";
    addra <= "00" & X"04";
    dina  <= X"5555";
    wait until rising_edge(clka);

    -- [ESP] Desactiva escritura y lee 0x005 / [ENG] Disable writing and read 0x005
    wea   <= "0";
    addra <= "00" & X"05";
    dina  <= (others => '0');
    wait until rising_edge(clka);

    -- [ESP] Escritura en 0x05 / [ENG] Write to 0x05
    wea   <= "1";
    addra <= "00" & X"05";
    dina  <= X"5555";
    wait until rising_edge(clka);

    -- [ESP] Lectura en 0x04 / [ENG] Read from 0x04
    wea   <= "0";
    addra <= "00" & X"04";
    dina  <= (others => '0');
    wait until rising_edge(clka);

    -- [ESP] Listo, detenemos el proceso / [ENG] Done, stop the process
    wait;
end process;

end Behavioral;
