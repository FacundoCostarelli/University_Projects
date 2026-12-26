----------------------------------------------------------------------------------
-- Company: 
-- Engineer: 
-- 
-- Create Date: 16.07.2025 19:50:17
-- Design Name: 
-- Module Name: detectorSecuencia - Behavioral
-- Project Name: 
-- Target Devices: 
-- Tool Versions: 
-- Description: [ESP] Detecta la secuencia 1010 con un registro de desplazamiento.
--              [ENG] Detects the 1010 sequence with a shift register.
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

entity detectorSecuencia is
    Port ( clk : in std_logic;
           rst : in std_logic;
             d : in std_logic;
        salida : out std_logic);
end detectorSecuencia;

architecture Behavioral of detectorSecuencia is

component myShiftReg
        Generic (N : integer := 4);
        Port (
            clk : in std_logic;
            rst : in std_logic;
            ena : in std_logic;
            si  : in std_logic;
            so  : out std_logic;
            po  : out std_logic_vector(N - 1 downto 0);
            pi  : in std_logic_vector(N - 1 downto 0);
            pl  : in std_logic
        );
    end component;

    signal q, q_sync : std_logic_vector(3 downto 0);

begin

-- [ESP] Instancia del registro de desplazamiento / [ENG] Shift register instance
    shift_inst : myShiftReg
        generic map ( N => 4 )
        port map (
            clk => clk,
            rst => rst,
            ena => '1',              -- [ESP] Habilito por defecto / [ENG] Enabled by default
            si  => d,
            so  => open,             -- [ESP] Salida serial abierta, no interesa solamente Q(3) / [ENG] Serial output left open; only Q(3) matters
            po  => q,                -- [ESP] Salida de todos los Qn / [ENG] Output of all the Qn
            pi  => (others => '0'),  -- [ESP] Cargo todos 0 en pi, no uso carga paralela / [ENG] Load all zeros in pi; parallel load is not used
            pl  => '0'               -- [ESP] Desplazamiento serial sin carga paralela / [ENG] Serial shift without parallel load
        );

-- [ESP] Comparación de secuencia / [ENG] Sequence comparison
    process(clk)
    begin
        if rising_edge(clk) then
            q_sync <= q; -- [ESP] copio el vaor ya actualizado para meter un delay de 1 ciclo de clk / [ENG] copy the updated value to add a delay of 1 clk cycle
            if (q_sync = "1010") then
                salida <= '1';
            else
                salida <= '0';
            end if;
        end if;
    end process;

end Behavioral;
