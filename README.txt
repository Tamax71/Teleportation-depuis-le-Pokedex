Téléportation depuis le Pokédex — Version 1.0.0
Créateur : Lunark
Licence : MIT

Pokémon Pokopia 3.0.0 • Recompia Windows x64 • Modtopia API 12 • Solo

Consultez README.md pour les fonctionnalités, l'installation et l'utilisation.

Compilation depuis les sources sous Linux x86-64
GCC, GNU ld compatible PE et Python 3.11 ou plus récent sont nécessaires.
sh build.sh

Tests de simulation
gcc -shared -fPIC -mabi=ms -Ivendor/modtopia/sdk/include -o mock.so mock.c
for i in $(seq 0 47); do python3 verify.py "$i" || exit 1; done

Le fichier compilé se trouve dans bin/windows-x64/mod.dll.
Le SDK Modtopia est fourni avec sa licence d'origine dans vendor/modtopia.
LICENSE contient la licence MIT du mod.
