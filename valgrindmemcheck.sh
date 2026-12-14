#!/bin/bash
#TMPDIR=~/tmp valgrind -s --leak-check=full ./png_test_executable
TMPDIR=~/tmp valgrind -s --leak-check=full ./png_main_executable "tbbn0g04.png"
