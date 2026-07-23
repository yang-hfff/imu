

LIB_PATH := /home/yhf/Documents/stsw-stm32054_v3-6-0/STM32F10x_StdPeriph_Lib_V3.6.0

CMSIS_CORE  := $(LIB_PATH)/Libraries/CMSIS/CM3/CoreSupport
CMSIS_DEV   := $(LIB_PATH)/Libraries/CMSIS/CM3/DeviceSupport/ST/STM32F10x
PERIPH_SRC  := $(LIB_PATH)/Libraries/STM32F10x_StdPeriph_Driver/src
PERIPH_INC  := $(LIB_PATH)/Libraries/STM32F10x_StdPeriph_Driver/inc

STARTUP     := $(CMSIS_DEV)/startup/gcc_ride7/startup_stm32f10x_hd.s

PREFIX      := arm-none-eabi-
CC          := $(PREFIX)gcc
LD          := $(PREFIX)gcc
OBJCOPY     := $(PREFIX)objcopy
SIZE        := $(PREFIX)size

TARGET      := blink

BUILD_DIR   := build
APP_DIR     := App

INCLUDES    := -I$(CMSIS_CORE) \
               -I$(CMSIS_DEV) \
               -I$(PERIPH_INC) \
               -I$(APP_DIR) \
               -I.

DEFINES     := -DSTM32F10X_HD -DUSE_STDPERIPH_DRIVER

CFLAGS      := -mcpu=cortex-m3 -mthumb $(DEFINES) $(INCLUDES)
CFLAGS      += -Wall -Wextra -Werror -Wno-unused-parameter
CFLAGS      += -Os -g3 -ffunction-sections -fdata-sections

LDFLAGS     := -mcpu=cortex-m3 -mthumb
LDFLAGS     += -Tstm32_flash.ld
LDFLAGS     += -Wl,--gc-sections -Wl,--start-group -lc -lm -Wl,--end-group
LDFLAGS     += -specs=nano.specs -u _printf_float

C_SRC       := $(APP_DIR)/delay.c \
               $(APP_DIR)/led.c \
               $(APP_DIR)/uart.c \
               $(APP_DIR)/i2c.c \
               $(APP_DIR)/mpu6050.c \
               $(APP_DIR)/qmc5883p.c \
               $(APP_DIR)/Quaternion.c \
               $(APP_DIR)/mpuExti.c \
               $(APP_DIR)/main.c \
               $(APP_DIR)/stm32f10x_it.c \
               $(APP_DIR)/syscalls.c \
               $(CMSIS_DEV)/system_stm32f10x.c \
               $(PERIPH_SRC)/stm32f10x_gpio.c \
               $(PERIPH_SRC)/stm32f10x_rcc.c \
               $(PERIPH_SRC)/stm32f10x_usart.c \
               $(PERIPH_SRC)/stm32f10x_exti.c \
               $(LIB_PATH)/Libraries/STM32F10x_StdPeriph_Driver/src/misc.c

ASM_SRC     := $(STARTUP)

C_OBJS      := $(C_SRC:%c=$(BUILD_DIR)/%o)
ASM_OBJS    := $(ASM_SRC:%s=$(BUILD_DIR)/%o)
OBJS        := $(C_OBJS) $(ASM_OBJS)

ELF         := $(BUILD_DIR)/$(TARGET).elf
BIN         := $(BUILD_DIR)/$(TARGET).bin
HEX         := $(BUILD_DIR)/$(TARGET).hex

all: $(BIN) $(HEX)
	$(SIZE) $(ELF)

$(BUILD_DIR)/%.o: %.c Makefile | $(BUILD_DIR)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/%.o: %.s Makefile | $(BUILD_DIR)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -x assembler-with-cpp -c $< -o $@

$(ELF): $(OBJS) stm32_flash.ld
	$(LD) $(LDFLAGS) $(OBJS) -o $@

$(BIN): $(ELF)
	$(OBJCOPY) -O binary $< $@

$(HEX): $(ELF)
	$(OBJCOPY) -O ihex $< $@

$(BUILD_DIR):
	@mkdir -p $(BUILD_DIR)

help:  ## 显示帮助信息
	@echo "用法: make <目标>"
	@echo ""
	@echo "编译与烧录:"
	@echo "  all             编译生成 bin/hex (默认)"
	@echo "  flash           烧录到 STM32"
	@echo "  clean           清理编译产物"
	@echo ""
	@echo "完整目标列表:"
	@awk -F':.*## ' '/^[a-zA-Z_-]+:.*## / {printf "  %-15s %s\n", $$1, $$2}' $(MAKEFILE_LIST)

.PHONY: help all flash clean

flash: $(BIN)
	openocd -f openocd.cfg -c "program $(BIN) 0x08000000 reset exit"

clean:
	rm -rf $(BUILD_DIR)
