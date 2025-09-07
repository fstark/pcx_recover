# pcx_recover
A simple command line tool to recover PCX images from very very old floppies, predating the correct PCX standard.

## Problem

Here is a file found by Altomare in an old floppy dump:

```
fred$ file REQUIN.PCX 
REQUIN.PCX: PCX ver. 2.5 image data bounding box [0, 0] - [319, 199], 2-bit 320 x 200 dpi, RLE compressed
fred$ convert REQUIN.PCX REQUIN.bmp
convert-im6.q16: improper image header `REQUIN.PCX' @ error/pcx.c/ReadPCXImage/372.
convert-im6.q16: no images defined `REQUIN.bmp' @ error/convert.c/ConvertImageCommand/3234.
fred$ xxd REQUIN.PCX | head -10
00000000: 0a00 0102 0000 0000 3f01 c700 4001 c800  ........?...@...
00000010: aaaa aaaa aaaa aaaa aaaa aaaa aaaa aaaa  ................
00000020: aaaa aaaa aaaa aaaa aaaa aaaa aaaa aaaa  ................
00000030: aaaa aaaa aaaa aaaa aaaa aaaa aaaa aaaa  ................
00000040: 0000 5000 0050 00c8 00aa 5000 0000 0000  ..P..P....P.....
00000050: 3f01 c700 aaaa aaaa aaaa aaaa aaaa aaaa  ?...............
00000060: aaaa aaaa aaaa aaaa aaaa aaaa aaaa aaaa  ................
00000070: aaaa aaaa aaaa aaaa aaaa aaaa aaaa aaaa  ................
00000080: ff33 d133 ffcc d1cc ff33 d133 ffcc d1cc  .3.3.....3.3....
00000090: ff33 d133 ffcc d1cc ff33 d133 ffcc d1cc  .3.3.....3.3....
```

The file is an early PCX file, but cannot be read with modern tools

## Solution

A vibe-coded (I have no shame) pcx_recover.cpp program that can recover such files:

```
fred$ make
g++ -std=c++11 -Wall -Wextra -O2 -o pcx_recover pcx_recover.cpp
fred$ ./pcx_recover samples/REQUIN.PCX 
PCX Recovery - Processing: samples/REQUIN.PCX
================================================
Header Analysis:
• Manufacturer: 0xa ✅
• Version: 0
• Encoding: 1 (RLE) ✅
• Bits per pixel: 2 ✅
• Dimensions from header: 320x200
• Using fixed dimensions: 320x200 ✅

RLE Data Analysis:
• RLE compressed size: 1899 bytes
• Expected decoded size: 16000 bytes
• Actual decoded size: 16000 bytes ✅
• RLE bytes consumed: 1898 of 1899 ⚠️ (1 bytes unused)
• Converted to 64000 pixels

Color Usage:
• Color 0 RGB(0,0,0): 29337 pixels (45.8391%)
• Color 1 RGB(0,255,255): 7313 pixels (11.4266%)
• Color 2 RGB(255,0,255): 0 pixels (0%)
• Color 3 RGB(255,255,255): 27350 pixels (42.7344%)

🖼️  Image appears to contain actual content

Generating Output Files:
✅ PPM image saved as: samples/REQUIN.ppm
✅ BMP image saved as: samples/REQUIN.bmp

✅ Conversion complete!
View with: display samples/REQUIN.bmp (or any image viewer)
fred$ 
```

Here is the resulting image:

![Requin](samples/REQUIN.bmp)

(note: the other image in the sample directory is unfortunately blank)
