#!/bin/sh
set -eu
mkdir -p bin/windows-x64
gcc -std=c11 -Ivendor/modtopia/sdk/include -O2 -Wall -Wextra -Werror -Wno-missing-field-initializers -ffreestanding -mabi=ms -mno-red-zone -fno-stack-protector -fno-asynchronous-unwind-tables -fno-ident -fno-pie -mcmodel=large -c mod.c -o mod.o
printf 'EXPORTS\nmod_init\nmodtopia_api_version DATA\n' > mod.def
ld -mi386pep --enable-reloc-section --dynamicbase --nxcompat -shared --entry 0 -s -o bin/windows-x64/mod.dll mod.o mod.def
