.PHONY: all clean

all:
	python3 assets.py
	$(DEVKITARM)/bin/arm-none-eabi-gcc -std=gnu11 -O2 -DARM9 -D__NDS__ -march=armv5te -mtune=arm946e-s -specs=calico_ds9.specs -I$(DEVKITPRO)/libnds/include -I$(DEVKITPRO)/calico/include source/main.c -L$(DEVKITPRO)/libnds/lib -L$(DEVKITPRO)/calico/lib -Wl,--start-group -lnds9 -lcalico_ds9 -Wl,--end-group -o BatESSA.elf
	$(DEVKITPRO)/tools/bin/ndstool -c BatESSA.nds -9 BatESSA.elf -b BatESSA-NDS-icon.bmp "BatESSA;An ESSAzLife Game;Raising Floofz"

clean:
	rm -f BatESSA.elf BatESSA.nds
