----------------------------------------------------------------------------------
-- [ESP] myShiftReg_dir.vhd
-- Registro de desplazamiento con carga paralela y dirección seleccionable.
--  - PL = '1'  -> carga paralela PI en 1 ciclo de clk
--  - PL = '0'  -> desplaza 1 bit cuando ENA = '1'
--  - msb_first = '1' -> MSB sale primero (shift izquierda, SO = Out_S(N-1))
--  - msb_first = '0' -> LSB sale primero (shift derecha,  SO = Out_S(0))  [UART típico]
-- [ENG] Shift register with parallel load and selectable direction.
-- - PL = '1' -> parallel load of PI in 1 clk cycle
-- - PL = '0' -> shifts 1 bit when ENA = '1'
-- - msb_first = '1' -> MSB goes out first (shift left, SO = Out_S(N-1))
-- - msb_first = '0' -> LSB goes out first (shift right, SO = Out_S(0)) [typical UART]
----------------------------------------------------------------------------------
library IEEE;
use IEEE.STD_LOGIC_1164.ALL;
use IEEE.NUMERIC_STD.ALL;

entity myShiftReg_dir is
  generic (N : integer := 10);                                  -- [ESP] ancho del registro / [ENG] register width
  port (
    clk       : in  std_logic;
    rst       : in  std_logic;
    ena       : in  std_logic;                         -- [ESP] habilita el shift (un tick) / [ENG] enables the shift (one tick)
    si        : in  std_logic;                         -- [ESP] bit que ingresa por el extremo opuesto / [ENG] bit that enters at the opposite end
    so        : out std_logic;                         -- [ESP] salida serie (bit extremo) / [ENG] serial output (end bit)
    po        : out std_logic_vector (N - 1 downto 0);
    pi        : in std_logic_vector (N - 1 downto 0);  -- [ESP] carga paralela / [ENG] parallel load
    pl        : in  std_logic;                         -- [ESP] '1' => carga paralela PI / [ENG] '1' => parallel load of PI    
    msb_first : in  std_logic);                        -- '1' MSB-first, '0' LSB-first
 
end entity;

architecture Behavioral of myShiftReg_dir is
  signal Out_S : std_logic_vector(N-1 downto 0);
begin

 

  process(clk)
  begin
    if rising_edge(clk) then
      if (rst = '1') then
            Out_S <= (others => '0');    
      elsif(ena = '1') then
            if(pl = '0') then
                -- [ESP] Desplazamiento de 1 bit en la dirección seleccionada
                -- [ENG] Shift 1 bit in the selected direction
                if (msb_first = '1') then
                    -- [ESP] MSB-first: corre a izquierda, SI entra por LSB
                    -- [ENG] MSB-first: shifts left, SI enters at the LSB
                    Out_S <= Out_S(N-2 downto 0) & si;
                else
                    -- [ESP] LSB-first: corre a derecha, SI entra por MSB
                    -- [ENG] LSB-first: shifts right, SI enters at the MSB
                    Out_S <= si & Out_S(N-1 downto 1);
                end if;
            else
                -- [ESP] Carga paralela sin desplazamiento / [ENG] Parallel load without shifting
                Out_S <= pi;
            end if;
      end if;
    end if;
  end process;

 -- [ESP] Bit que sale depende de la dirección elegida
 -- [ENG] The output bit depends on the selected direction
  so <= Out_S(N-1) when (msb_first = '1') else Out_S(0);
 -- [ESP] Salida paralelo / [ENG] Parallel output 
  po  <= Out_S;

end Behavioral;
