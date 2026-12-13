#!/bin/bash

# stop if compile fails
set -e

gcc -DDEBUG_MODE main.c bitreader.c decompress.c huffman_tree.c decoder.c -lm -o png_main_executable -g

./png_main_executable "basn6a08.png"
#./png_main_executable "basn0g01.png"
