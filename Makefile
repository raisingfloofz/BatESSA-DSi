include $(DEVKITARM)/ds_rules

.PHONY: all

all:
	python3 assets.py
	$(CC) -std=gnu11 -O2 -DARM9 -D__NDS__ -march=armv5te -mtune=arm946e-s -specs=ds_arm9.specs -I$(DEVKITPRO)/libnds/include -I$(DEVKITPRO)/calico/include source/main.c -L$(DEVKITPRO)/libnds/lib -L$(DEVKITPRO)/calico/lib -lnds9 -lcalico_ds9 -o BatESSA.elf
	$(DEVKITPRO)/tools/bin/ndstool -c BatESSA.nds -9 BatESSA.elf -b BatESSA-NDS-icon.bmp "BatESSA;An ESSAzLife Game;Raising Floofz"
