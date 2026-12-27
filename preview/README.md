# Air English preview

Open Air-English.gba in mGBA. Up and Down move through the sample list.
L or R switches to settings and back. Use A to edit, Left and Right to
select a field, and A on OK to finish. The clock and settings are simulated.
Restart to reset them. This demo cannot launch games or test cartridge I/O.

From D:\Emulation\ezairkernel, run Python 3 on preview/build.py preview.
The local dependencies in ../Air-tools are xPack ARM GCC 10.3.1-2.3,
devkitPro libgba and devkitarm-crtls. The preview links the actual browser
and settings functions with a sample entry point and simulated hardware.
Only the graphics portion of image.bin is included, with the unused
Chinese manual image blanked to preserve addresses.

Omit the preview argument for a compile check of the kernel. build/air.gba
is an intermediate file without the resource image or a hardware-ready
header. Neither output is a cartridge update. No hardware testing was done.

The font data is a subset of ter-u12n.bdf from
https://github.com/adafruit/circuitpython/blob/main/tools/fonts/ter-u12n.bdf
with the license in ../Terminus-OFL.txt. File paths still use FatFs CP936.
Only Latin accents available in that encoding can be shown.
