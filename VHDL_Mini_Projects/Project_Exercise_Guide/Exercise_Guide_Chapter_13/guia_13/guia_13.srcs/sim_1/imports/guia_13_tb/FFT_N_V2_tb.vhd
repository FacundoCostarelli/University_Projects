----------------------------------------------------------------------------------
-- Company: 
-- Engineer: 
-- 
-- Create Date: 24.07.2025 15:09:15
-- Design Name: 
-- Module Name: FFT_N_V2_tb - Behavioral
-- Project Name: 
-- Target Devices: 
-- Tool Versions: 
-- Description: [ESP] Banco de pruebas de FFT_N_V2.
--              [ENG] Testbench for FFT_N_V2.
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


entity FFT_N_V2_tb is
end FFT_N_V2_tb;

architecture Behavioral of FFT_N_V2_tb is

    constant N : integer := 4;

  signal clk : std_logic := '0';
  signal rst, ena : std_logic := '0';
  signal t : std_logic_vector(N-1 downto 0) := (others => '0');
  signal q : std_logic_vector(N-1 downto 0);

  -- [ESP] Período del reloj / [ENG] Clock period definition
  constant clk_period : time := 10 ns;

begin

    -- [ESP] Instancia del DUT / [ENG] DUT instantiation
    DUT: entity work.FFT_N_V2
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

-- [ESP] Proceso principal de estímulos
-- Estímulos
-- [ENG] Main stimuli process
-- Stimuli
    stim_proc: process
    begin
        -- [ESP] Reset inicial / [ENG] Initial reset
        rst <= '1'; ena <= '0'; t <= (others => '0');
        wait for clk_period;

        -- [ESP] Fin del reset / [ENG] End of reset
        rst <= '0'; wait for clk_period;

        -- [ESP] Activar enable y aplicar estímulos / [ENG] Enable and apply the stimuli
        ena <= '1';
        t <= "1010"; wait for clk_period;
        t <= "0101"; wait for clk_period;
        t <= "1111"; wait for clk_period;
        t <= "0000"; wait for clk_period;

        -- [ESP] Reset durante operación / [ENG] Reset during operation
        rst <= '1'; wait for clk_period;
        rst <= '0'; wait for clk_period;

        -- [ESP] Otro patrón / [ENG] Another pattern
        t <= "1100"; wait for clk_period;
        t <= "0011"; wait for clk_period;

        -- [ESP] Final / [ENG] End
        wait for 2*clk_period;
        assert false report "Fin de la simulación" severity failure;
        wait;
    end process;

end Behavioral;
