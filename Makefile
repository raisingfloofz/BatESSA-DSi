all:
	python3 assets.py
	$(DEVKITARM)/bin/arm-none-eabi-gcc -std=gnu11 -O2 -march=armv5te -mtune=arm946e-s -mthumb -mthumb-interwork -specs=ds_arm9.specs -I$(DEVKITPRO)/libnds/include -I$(DEVKITPRO)/libnds/include/nds -L$(DEVKITPRO)/libnds/lib source/main.c -lnds9 -o BatESSA.elf
	ndstool -c BatESSA.nds -9 BatESSA.elf -b BatESSA-NDS-icon.bmp 'BatESSA;An ESSAzLife Game;Raising Floofz'
