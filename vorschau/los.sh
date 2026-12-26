#!/bin/zsh
# Zeichnet die Seiten am Mac: vorschau/seiten-de.png und seiten-en.png
set -e
cd "$(dirname "$0")"; mkdir -p bau
U=../.pio/libdeps/twc/U8g2_for_TFT_eSPI/src
[ -f bau/schrift.o ] || clang -w -c -DU8X8_FONT_SECTION\(n\)= -Iattrappe "$U/u8g2_fonts.c" -o bau/schrift.o
clang++ -std=c++17 -w -O2 -DU8X8_FONT_SECTION\(n\)= -Iattrappe -I"$U" vorschau.cpp ../src/anzeige.cpp "$U/U8g2_for_TFT_eSPI.cpp" bau/schrift.o -o bau/vorschau
for s in de en; do bau/vorschau bau/$s.ppm $s; python3 - bau/$s.ppm seiten-$s.png <<'P'
import sys,zlib,struct
d=open(sys.argv[1],'rb').read();k,r=d.split(b'\n',1);_,w,h,_=k.split();w=int(w);h=int(h)
c=lambda t,b:struct.pack('>I',len(b))+t+b+struct.pack('>I',zlib.crc32(t+b))
z=zlib.compress(b''.join(b'\0'+r[y*w*3:(y+1)*w*3] for y in range(h)))
open(sys.argv[2],'wb').write(b'\x89PNG\r\n\x1a\n'+c(b'IHDR',struct.pack('>IIBBBBB',w,h,8,2,0,0,0))+c(b'IDAT',z)+c(b'IEND',b''))
P
done
