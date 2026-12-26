----------------------------------------------------------------------------------
-- Company: 
-- Engineer: 
-- 
-- Create Date: 21.07.2025 11:27:18
-- Design Name: 
-- Module Name: myCnt4b - Behavioral
-- Project Name: 
-- Target Devices: 
-- Tool Versions: 
-- Description: [ESP] Generador de 4 bits con un solo '1' que rota según dir (Mealy).
--              [ENG] 4-bit generator with a single '1' that rotates according to dir (Mealy).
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

--------- [ESP] Generador de secuencia con MDE MEALY / [ENG] Sequence generator with a MEALY state machine----------
entity myCnt4b is
    Port ( clk : in std_logic;
           rst : in std_logic;
           dir : in std_logic;
             y : out std_logic_vector (3 downto 0));
end myCnt4b;

architecture Behavioral of myCnt4b is
    type state_type is (stA, stB, stC , stD);
    signal state, next_state : state_type;
    signal salida_s : std_logic_vector (3 downto 0);
begin

---------------------------------- [ESP] PARTE SECUENCIAL / [ENG] SEQUENTIAL PART------------------------------------------------
estadoProc: process (clk)
begin
    if (rising_edge (clk)) then
        if (rst = '1') then
            state <= stA;
            y <= "0000";
        else
            state <= next_state;
            y <= salida_s;
        end if;
    end if;
end process;

---------------------------------- [ESP] PARTE COMBINACIONAL ESTADO ACTUAL Y SALIDA------------------------------------------------
-- [ENG] COMBINATIONAL PART: CURRENT STATE AND OUTPUT
logicaSalida: process (state, dir)
begin
    case (state) is
        when stA =>
            if dir = '1' then
                salida_s <= "0010";
            else
                salida_s <= "1000";
            end if;
        when stB =>
            if dir = '1' then
                salida_S <= "0100"; 
            else
                salida_S <= "0001";
            end if;
        when stC =>
            if dir = '1' then
                salida_S <= "1000";
            else
                salida_S <= "0010";
            end if;
        when stD =>
            if dir = '1' then
                salida_S <= "0001";
            else 
                salida_S <= "0100"; 
            end if;
        when others =>
            salida_s <= "0000";
        end case;
end process;


---------------------------------- [ESP] PARTE COMBINACIONAL ESTADO FUTURO / [ENG] COMBINATIONAL PART: NEXT STATE------------------------------------------------
logicaEstadoFuturo: process (state, dir)
begin
    next_state <= state;
    case (state) is
        when stA =>
            if dir = '1' then
                next_state <= stB;
            else
                next_state <= stD;
            end if;
        when stB =>
            if dir = '1' then
                next_state <= stC;
            else
                next_state <= stA;
            end if;
        when stC =>
            if dir = '1' then
                next_state <= stD;
            else
                next_state <= stB;
            end if;
        when stD =>
            if dir = '1' then
                next_state <= stA;
            else
                next_state <= stC;
            end if;
        when others =>
            next_state <= stA;
        end case;
end process;


end Behavioral;
