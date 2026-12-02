.PHONY: all clean

CALICO := $(DEVKITPRO)/calico
LIBNDS := $(DEVKITPRO)/libnds
CC := $(DEVKITARM)/bin/arm-none-eabi-gcc

all:
	python3 assets.py
	$(CC) -std=gnu11 -O2 -DARM9 -D__NDS__ -march=armv5te -mtune=arm946e-s -mthumb -mthumb-interwork -specs=$(CALICO)/share/ds9.specs -I$(LIBNDS)/include -I$(CALICO)/include source/main.c -L$(LIBNDS)/lib -L$(CALICO)/lib -Wl,--start-group -lfat -lnds9 -lcalico_ds9 -Wl,--end-group -o BatESSA.elf
	$(DEVKITPRO)/tools/bin/ndstool -c BatESSA.nds -9 BatESSA.elf -7 $(CALICO)/bin/ds7_maine.elf -d nitrofiles -b BatESSA-NDS-icon.bmp "BatESSA;An ESSAzLife Game;Raising Floofz"

clean:
	rm -f BatESSA.elf BatESSA.nds
