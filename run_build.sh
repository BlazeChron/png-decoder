#!/bin/bash

# stop if compile fails
set -e

gcc -DDEBUG_MODE -DBYTES_PER_PIXEL=4 main.c bitreader.c decompress.c huffman_tree.c decoder.c -lm -o png_main_executable -g

#./png_main_executable "tbbn0g04.png"
./png_main_executable "tbrn2c08.png"
