#[ESP] Basado en / [ENG] Based on: https://github.com/Digilent/digilent-xdc/blob/master/Zybo-Master.xdc

#-- [ESP] Creo el clock / [ENG] Create the clock --
set_property -dict {PACKAGE_PIN L16 IOSTANDARD LVCMOS33} [get_ports ena]
#create_clock -period 5.000 -name sys_clk_pin -waveform {0.000 2.500} -add [get_ports clk]

#-- [ESP] Restricciones de los I/O / [ENG] I/O constraints --
set_property -dict {PACKAGE_PIN V15 IOSTANDARD LVCMOS33} [get_ports d]
set_property -dict {PACKAGE_PIN W15 IOSTANDARD LVCMOS33} [get_ports q]