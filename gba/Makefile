DEVKITPRO ?= /opt/devkitpro
DEVKITARM ?= $(DEVKITPRO)/devkitARM
CC := $(DEVKITARM)/bin/arm-none-eabi-gcc
OBJCOPY := $(DEVKITARM)/bin/arm-none-eabi-objcopy
GBAFIX := $(DEVKITPRO)/tools/bin/gbafix
CFLAGS := -std=c99 -O2 -Wall -Wextra -Werror -mcpu=arm7tdmi -mthumb -mthumb-interwork -I../include
LINKFLAGS := -mthumb -mthumb-interwork -specs=gba.specs
.PHONY: all clean
all: build/pokednd-poc.gba
build/pokednd-poc.elf: main.c ../src/d20.c ../include/d20.h
	mkdir -p build
	$(CC) $(CFLAGS) main.c ../src/d20.c $(LINKFLAGS) -o $@
build/pokednd-poc.gba: build/pokednd-poc.elf
	$(OBJCOPY) -O binary $< $@
	$(GBAFIX) $@ -tPOKEDND -cPD20 -m00
clean:
	rm -rf build

.PHONY: workshop
workshop: main.c workshop.h npc_scene.h ../src/d20.c ../include/d20.h
	mkdir -p build
	$(CC) $(CFLAGS) -DPDN_SCENE main.c ../src/d20.c $(LINKFLAGS) -o build/workshop.elf
	$(OBJCOPY) -O binary build/workshop.elf build/workshop.gba
	$(GBAFIX) build/workshop.gba -tPOKEDND -cPD20 -m00
