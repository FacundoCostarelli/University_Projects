----------------------------------------------------------------------------------
-- Company: UTN BA
-- Engineer: Facundo Costarelli
-- 
-- Create Date: 26.05.2025 14:35:57
-- Design Name: ejemplo01
-- Module Name: Cascade_And_N_Inputs_Cascade_Or_N_Inputs - Behavioral
-- Project Name: guia_7
-- Target Devices: 
-- Tool Versions: 
-- Description: [ESP] AND de N entradas y OR de M entradas en cascada.
--              [ENG] Cascaded N-input AND and M-input OR.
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

-- [ESP] Entidad: ejemplo01
-- Implementa un AND en cascada (N entradas) y un OR en cascada (M entradas)
-- Parámetros genéricos:
-- N: cantidad de entradas del AND (por defecto = 4)
-- M: cantidad de entradas del OR (por defecto = 8)
-- [ENG] Entity: ejemplo01
-- Implements a cascaded AND circuit (N inputs) and cascaded OR circuit (M inputs)
-- Generic parameters:
--   N: Number of inputs for AND operation (default = 4)
--   M: Number of inputs for OR operation (default = 8)
entity ejemplo01 is
    generic (
        N : integer := 4;  -- [ESP] Cantidad de entradas del AND / [ENG] AND circuit input size
        M : integer := 8   -- [ESP] Cantidad de entradas del OR / [ENG] OR circuit input size
    );
    port (
        a    : in  std_logic_vector(N-1 downto 0);  -- [ESP] Entradas del AND / [ENG] AND circuit inputs
        b    : in  std_logic_vector(M-1 downto 0);  -- [ESP] Entradas del OR / [ENG] OR circuit inputs
        yOr  : out std_logic;                       -- [ESP] Salida del OR / [ENG] OR circuit output
        yAnd : out std_logic                        -- [ESP] Salida del AND / [ENG] AND circuit output
    );
end ejemplo01;

architecture Behavioral of ejemplo01 is
    -- [ESP] Señales internas de las operaciones en cascada
    -- [ENG] Internal signals for cascaded operations
    signal a_S : std_logic_vector(N-1 downto 0);  -- [ESP] Avance de la operación AND / [ENG] AND operation progression
    signal b_S : std_logic_vector(M-1 downto 0);  -- [ESP] Avance de la operación OR / [ENG] OR operation progression

begin
    -- ==============================================
    -- [ESP] AND en cascada (compuerta AND de N entradas)
    -- Primera etapa: comienza con la primera entrada
    -- [ENG] Cascaded AND Implementation (N-input AND gate)
    -- ==============================================
    -- First stage: Initialize with first input
    a_S(0) <= a(0);
    
    -- [ESP] Generate de la operación AND de N entradas
    -- [ENG] Generate statement for N-input AND operation
    andInst : for i in 1 to N-1 generate
    begin
        -- [ESP] AND en cascada: cada etapa opera el resultado anterior con la entrada siguiente
        -- [ENG] Cascade AND operation: each stage ANDs previous result with next input
        a_S(i) <= a_S(i-1) and a(i);
    end generate;
    
    -- [ESP] Resultado final del AND, desde la última etapa
    -- [ENG] Final AND result from last cascade stage
    yAnd <= a_S(N-1);

    -- =============================================
    -- [ESP] OR en cascada (compuerta OR de M entradas)
    -- Primera etapa: comienza con la primera entrada
    -- [ENG] Cascaded OR Implementation (M-input OR gate)
    -- =============================================
    -- First stage: Initialize with first input
    b_S(0) <= b(0);
    
    -- [ESP] Generate de la operación OR de M entradas
    -- [ENG] Generate statement for M-input OR operation
    orInst : for i in 1 to M-1 generate
    begin
        -- [ESP] OR en cascada: cada etapa opera el resultado anterior con la entrada siguiente
        -- [ENG] Cascade OR operation: each stage ORs previous result with next input
        b_S(i) <= b_S(i-1) or b(i);  -- [ESP] Corregido respecto del original (AND cambiado por OR) / [ENG] Fixed from original (changed AND to OR)
    end generate;
    
    -- [ESP] Resultado final del OR, desde la última etapa
    -- [ENG] Final OR result from last cascade stage
    yOr <= b_S(M-1);  -- [ESP] Corregido respecto del original (N cambiado por M) / [ENG] Fixed from original (changed N to M)

end Behavioral;