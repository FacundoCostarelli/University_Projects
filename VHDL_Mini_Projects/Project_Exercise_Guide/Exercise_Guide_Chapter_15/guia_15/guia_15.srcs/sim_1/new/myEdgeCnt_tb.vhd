-- [ESP] Banco de pruebas de myEdgeCnt.
-- [ENG] Testbench for myEdgeCnt.
library IEEE;
use IEEE.STD_LOGIC_1164.ALL;

entity myEdgeCnt_tb is
end myEdgeCnt_tb;

architecture Behavioral of myEdgeCnt_tb is

    -- [ESP] Parámetros del diseño / [ENG] Design parameters
    constant N : integer := 8;
    constant clk_period : time := 10 ns;
    -- [ESP] Señales de prueba / [ENG] Test signals
    signal clk_tb : std_logic := '0';
    signal rst_tb : std_logic := '0';
    signal d_tb   : std_logic := '0';
    signal q_tb   : std_logic_vector(N-1 downto 0);

    -- [ESP] Declaracion del component / [ENG] Component declaration
    component myEdgeCnt
        generic (N : integer := 8);
        port (
            clk : in std_logic;
            rst : in std_logic;
            d   : in std_logic;
            q   : out std_logic_vector (N-1 downto 0)
        );
    end component;

begin

    -- [ESP] Instanciar el diseño / [ENG] Design instance
    DUT: myEdgeCnt
        generic map (N => N)
        port map (
            clk => clk_tb,
            rst => rst_tb,
            d   => d_tb,
            q   => q_tb
        );

    -- [ESP] Generador de reloj con clk_period / [ENG] Clock generator with clk_period
    clk_process : process
       -- variable clk_period : time := 10 ns;
    begin
        while true loop
            clk_tb <= '0';
            wait for clk_period / 2;
            clk_tb <= '1';
            wait for clk_period / 2;
        end loop;
    end process;

    -- [ESP] Estímulo de señales / [ENG] Signal stimuli
    stim_proc : process
       -- variable clk_period : time := 10 ns;
    begin
        -- [ESP] Reset activo / [ENG] Active reset
        rst_tb <= '1';
        wait for 2 * clk_period;
        rst_tb <= '0';

        -- [ESP] Flanco ascendente en d (de 0 a 1): cuenta / [ENG] Rising edge on d (0 to 1): counts
        d_tb <= '0'; wait for clk_period;
        d_tb <= '1'; wait for clk_period; -- [ESP] ↑ flanco 1 / [ENG] ↑ edge 1
        d_tb <= '1'; wait for clk_period; -- [ESP] sin flanco / [ENG] no edge
        d_tb <= '0'; wait for clk_period; -- ↓
        d_tb <= '0'; wait for clk_period; -- [ESP] sin flanco / [ENG] no edge
        d_tb <= '1'; wait for clk_period; -- [ESP] ↑ flanco 2 / [ENG] ↑ edge 2
        d_tb <= '0'; wait for clk_period; -- ↓
        d_tb <= '1'; wait for clk_period; -- [ESP] ↑ flanco 3 / [ENG] ↑ edge 3
        d_tb <= '0'; wait for clk_period; -- ↓
        d_tb <= '1'; wait for clk_period; -- [ESP] ↑ flanco 4 / [ENG] ↑ edge 4

        wait for 2 * clk_period; -- [ESP] Esperar y terminar / [ENG] Wait and finish
        wait;
    end process;

end Behavioral;
