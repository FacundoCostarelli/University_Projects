----------------------------------------------------------------------------------
-- Company: 
-- Engineer: 
-- 
-- Create Date: 23.07.2025 09:19:46
-- Design Name: 
-- Module Name: FFT_N_tb - Behavioral
-- Project Name: 
-- Target Devices: 
-- Tool Versions: 
-- Description: [ESP] Banco de pruebas de FFT_N.
--              [ENG] Testbench for FFT_N.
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

entity FFT_N_tb is
end FFT_N_tb;

architecture Behavioral of FFT_N_tb is

  constant N : integer := 4;

  signal clk : std_logic := '0';
  signal rst, ena : std_logic := '0';
  signal t : std_logic_vector(N-1 downto 0) := (others => '0');
  signal q : std_logic_vector(N-1 downto 0);

  -- [ESP] Período del reloj / [ENG] Clock period definition
  constant clk_period : time := 10 ns;

begin

  -- [ESP] Instancia del DUT / [ENG] DUT instantiation
  DUT: entity work.FFT_N
    generic map (N => N)
    port map (
      clk => clk,
      rst => rst,
      ena => ena,
      t   => t,
      q   => q
    );

  -- [ESP] Generación del reloj / [ENG] Clock generation
  clk_proc: process
  begin
    while true loop
      clk <= '0'; wait for clk_period / 2;
      clk <= '1'; wait for clk_period / 2;
    end loop;
  end process;

  

  -- [ESP] Proceso principal de estímulos / [ENG] Main stimuli process
  stim_proc: process
  
  -- [ESP] Estímulos: procedimiento para aplicar un vector T
  -- [ENG] Stimuli: procedure that applies a T vector
  procedure aplicar_t_vector (
    constant vec : in std_logic_vector(N-1 downto 0);
    constant dur : in time := clk_period
  ) is
  begin
    t <= vec;
    wait for dur;
  end procedure;
  
  begin

    -- [ESP] Inicialización / [ENG] Initialization
    rst <= '1';
    ena <= '0';
    t <= (others => '0');
    wait for clk_period;
    
    -- [ESP] Fin del reset / [ENG] End of reset
    rst <= '0';
    wait for clk_period;

    -- [ESP] Activar enable y probar toggles con vectores distintos
    -- [ENG] Enable and test toggles with different vectors
    ena <= '1';

    aplicar_t_vector("1010");  -- [ESP] toggle en bits 3 y 1 / [ENG] toggle on bits 3 and 1
    aplicar_t_vector("0101");  -- [ESP] toggle en bits 2 y 0 / [ENG] toggle on bits 2 and 0
    aplicar_t_vector("0000");  -- [ESP] nada cambia / [ENG] nothing changes
    aplicar_t_vector("1111");  -- [ESP] toggle todos los bits / [ENG] toggle every bit
    aplicar_t_vector("0001");  -- [ESP] toggle solo LSB / [ENG] toggle only the LSB
    aplicar_t_vector("1101");  -- [ESP] toggle bits 3, 2, 0 / [ENG] toggle bits 3, 2 and 0

    -- [ESP] Reset en medio de funcionamiento / [ENG] Reset in the middle of operation
    rst <= '1';
    wait for clk_period;
    rst <= '0';

    aplicar_t_vector("1111");  -- [ESP] toggle todos de nuevo tras reset / [ENG] toggle all again after reset

    -- [ESP] Fin de simulación / [ENG] End of simulation
    wait for 2*clk_period;
    assert false report "Fin de la simulación - FFT_N_tb" severity failure;

  end process;

end Behavioral;

