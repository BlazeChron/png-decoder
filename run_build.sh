#!/bin/bash

# stop if compile fails
set -e

gcc -DDEBUG_MODE -DBYTES_PER_PIXEL=1 main.c bitreader.c decompress.c huffman_tree.c decoder.c -lm -o png_main_executable -g

#./png_main_executable "f99n0g04.png"
./png_main_executable "basn6a08.png"
