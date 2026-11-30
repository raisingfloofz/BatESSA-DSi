all:
	python3 assets.py
	$(DEVKITARM)/bin/arm-none-eabi-gcc -std=gnu11 -O2 -DARM9 -march=armv5te -mtune=arm946e-s -mthumb -mthumb-interwork -specs=ds_arm9.specs -I$(DEVKITPRO)/libnds/include -I$(DEVKITPRO)/calico/include -L$(DEVKITPRO)/libnds/lib -L$(DEVKITPRO)/calico/lib source/main.c -lnds9 -lcalico_ds9 -o BatESSA.elf
	$(DEVKITPRO)/tools/bin/ndstool -c BatESSA.nds -9 BatESSA.elf -b BatESSA-NDS-icon.bmp 'BatESSA;An ESSAzLife Game;Raising Floofz'
