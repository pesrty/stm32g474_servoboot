TARGET   = stm32g474_servoboot
CC       = arm-none-eabi-gcc
OBJCOPY  = arm-none-eabi-objcopy
SIZE     = arm-none-eabi-size

MCU_FLAGS = -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard
WARN_FLAGS = -std=c11 -Wall -Wextra -Werror -Wconversion -Wshadow -Wstrict-prototypes
OPT_FLAGS = -Os -ffunction-sections -fdata-sections

DEFS = -DSTM32G474xx -DUSE_FULL_LL_DRIVER
INCS = -Iinc -IDrivers/CMSIS/Device/ST/STM32G4xx/Include -IDrivers/CMSIS/Include -IDrivers/STM32G4xx_HAL_Driver/Inc

CFLAGS  = $(MCU_FLAGS) $(WARN_FLAGS) $(OPT_FLAGS) $(DEFS) $(INCS)
ASFLAGS = $(MCU_FLAGS) -x assembler-with-cpp
LDFLAGS = $(MCU_FLAGS) --specs=nano.specs -Tld/STM32G474VETx_BOOT.ld -Wl,--gc-sections -Wl,-Map=build/$(TARGET).map

SRCS = \
  src/main.c \
  src/crc32_hw.c \
  src/flash_dualbank.c \
  src/aes128_ctr.c \
  src/oled_ssd1306.c \
  src/modbus_iap.c \
  Core/Src/system_stm32g4xx.c \
  Core/Src/syscalls.c

ASM_SRCS = Core/Startup/startup_stm32g474vetx.s

OBJS = $(patsubst %.c,build/%.o,$(SRCS)) $(patsubst %.s,build/%.o,$(ASM_SRCS))

all: build/$(TARGET).bin

build/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

build/%.o: %.s
	@mkdir -p $(dir $@)
	$(CC) $(ASFLAGS) -c $< -o $@

build/$(TARGET).elf: $(OBJS)
	$(CC) $(OBJS) $(LDFLAGS) -o $@
	$(SIZE) $@

build/$(TARGET).bin: build/$(TARGET).elf
	$(OBJCOPY) -O binary $< $@

clean:
	rm -rf build
