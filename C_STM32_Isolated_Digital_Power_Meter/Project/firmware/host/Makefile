# Makefile del host Linux/WSL para ejecutar la cadena DSP real de STM32.

FW_DIR    = ../stm32-f446re-power-meter
BUILD_DIR = build
BIN_DIR   = bin
EXEC      = $(BIN_DIR)/app

LOCAL_SRCS = main.c
FW_SRCS = \
	Core/Src/signal_tools.c \
	Core/Src/signal_processor.c \
	Core/Src/range_selector.c \
	Core/Src/fractional_delay.c \
	Core/Src/calibration_record.c \
	Core/Src/calibration_table.c \
	Core/Src/calibration_data.c \
	Drivers/CMSIS/DSP/Source/StatisticsFunctions/arm_rms_f32.c \
	Drivers/CMSIS/DSP/Source/StatisticsFunctions/arm_mean_f32.c \
	Drivers/CMSIS/DSP/Source/BasicMathFunctions/arm_dot_prod_f32.c \
	Drivers/CMSIS/DSP/Source/BasicMathFunctions/arm_offset_f32.c \
	Core/Src/cmsis_rfft/arm_mult_f32.c \
	Core/Src/cmsis_rfft/arm_rfft_fast_f32.c \
	Core/Src/cmsis_rfft/arm_rfft_fast_init_f32.c \
	Core/Src/cmsis_rfft/arm_cfft_f32.c \
	Core/Src/cmsis_rfft/arm_cfft_init_f32.c \
	Core/Src/cmsis_rfft/arm_cfft_radix8_f32.c \
	Core/Src/cmsis_rfft/arm_bitreversal2.c \
	Core/Src/cmsis_rfft/arm_common_tables.c \
	Core/Src/cmsis_rfft/arm_const_structs.c

OBJS = \
	$(patsubst %.c,$(BUILD_DIR)/%.o,$(LOCAL_SRCS)) \
	$(patsubst %.c,$(BUILD_DIR)/fw/%.o,$(FW_SRCS))

CC       = gcc
CFLAGS   = -std=c11 -Wall -Wextra -O2 \
           -DARM_MATH_CM4 -DARM_MATH_LOOPUNROLL \
           -I$(FW_DIR)/Core/Inc \
           -I$(FW_DIR)/tests/host_stubs \
           -I$(FW_DIR)/Drivers/CMSIS/Include \
           -I$(FW_DIR)/Drivers/CMSIS/DSP/Include \
           -I$(FW_DIR)/Drivers/CMSIS/DSP/PrivateInclude
LDFLAGS  = -lm

.PHONY: all run test clean

all: $(EXEC)

$(EXEC): $(OBJS)
	@mkdir -p $(BIN_DIR)
	$(CC) $(OBJS) $(LDFLAGS) -o $@

$(BUILD_DIR)/%.o: %.c Makefile
	@mkdir -p $(dir $@)
	$(CC) -c $(CFLAGS) $< -o $@

$(BUILD_DIR)/fw/%.o: $(FW_DIR)/%.c Makefile
	@mkdir -p $(dir $@)
	$(CC) -c $(CFLAGS) $< -o $@

run: $(EXEC)
	./$(EXEC)

test:
	python3 ../../tools/build_firmware.py --test

clean:
	rm -rf $(BUILD_DIR) $(BIN_DIR)
