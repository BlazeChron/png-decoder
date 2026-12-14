#include <stdio.h>
#include <dirent.h>
#include <string.h>

#include "../decoder.h"

// TODO figure out what these do
//#define STBI_MALLOC
//#define STBI_REALLOC
//#define STBI_FREE
#define STB_IMAGE_IMPLEMENTATION
#include "third_party/stb_image.h"


/*
Features to test

test features:
- bas basic
- sXX odd sizes XX is XXxXX image (eg. s32 is 32x32)
- bga background colors
- gXX gamma //TODO not supported
- fXX filter
- psX palette //TODO not supported
- Ancillary chunks //TODO not supported
- zXX zlib compression level
- corrupted files //TODO add proper errors

interlacing
- n no interlacing
- i interlacing //TODO not supported

color-type
- 0g grayscale //TODO not supported
- 2c rgb //TODO not supported
- 3p paletted //TODO not supported
- 4a grayscale + alpha //TODO not supported
- 6a rgb + alpha

bit-depth
- 01 //TODO not supported
- 02 //TODO not supported
- 04 //TODO not supported
- 08
- 16 //TODO not supported
*/

// TODO Try adding flag bits? such as bas = 1, sXX = 2, BAS | SXX flag

int is_valid_test_image(char *fn) {
    // TODO add assert that it matches the length
    char filename[13];
    snprintf(filename, sizeof(filename),"%s", fn);

    //basi0g01.png
    //012345678901

    int valid = 1;
    // TODO currently only XXXn6a08 works
    if (filename[0] == 'x') {
        valid = 0;
    }

//    if (!(filename[0] == 'b' && filename[1] == 'a' && filename[2] == 's')) {
//        valid = 0;
//    }

    // -------------- Interlacing filter -------------- 
    if (filename[3] != 'n') {
        valid = 0;
    }

    // -------------- Color-type filter -------------- 
    if (filename[4] == '3' && filename[5] == 'p') {
        valid = 0;
    }
//    if (!(filename[4] == '6' && filename[5] == 'a')
//        && !(filename[4] == '0' && filename[5] == 'g')) {
//        valid = 0;
//    }

    if (filename[6] == '1' && filename[7] == '6') {
        valid = 0;
    }
    // -------------- Bit-depth filter -------------- 
    //if (!(filename[6] == '0' && filename[7] == '8')
    //    && !(filename[6] == '1' && filename[7] == '6')) {
    //    valid = 0;
    //}
    return valid;
}

// Compares with stb_image, returns 0 on success and 1 on failed test
int compare_with_stb_image(char *full_filepath) {
    int width, height, n0, n1;

    // own api
    unsigned char *bytes = NULL;
    decode_png_file(full_filepath, &bytes, &width, &height, &n0);

    // stb_image.h implementation
    unsigned char *data = stbi_load(full_filepath, &width, &height, &n1, 0);
    int n = n1;
    printf("n0: %d, n1: %d\n", n0, n1);

    // ... process data if not NULL ...
    // ... x = width, y = height, n = # 8-bit components per pixel ...
    // ... replace '0' with '1'..'4' to force that many components per pixel
    // ... but 'n' will always be the number that it would have been if you said 0
    int test_failed = 0;
    if (data != NULL && bytes != NULL) {
        char pixel[18];
        for (int i = 0; i < height; i++) {
            for (int j = 0; j < width * n; j++) {
                    int idx = i * width * n + j;
                    test_failed = (data[idx] != bytes[idx]) || test_failed;
                    if (data[idx] != bytes[idx]) {
                        printf("Expected: %d Output: %d\n", data[idx], bytes[idx]);
                    }
            }
        }
    } else {
        test_failed = 1;
    }

    stbi_image_free(data);
    free(bytes);

    return test_failed;
}

int main(int argc, char *argv[])
{
    //struct test_image test_images[175] = {0};
    // Look through test images in directory
    char filedir[] = "./test/pngsuite/png/";
    char fullpath[sizeof(filedir) + 13];
    DIR *dir;
    struct dirent *ent;
    if ((dir = opendir(filedir)) == NULL) {
        printf("Failed to open directory %s\n", filedir);
        return -1;
    }
    printf("Scanning directory %s\n", filedir);

    int total_tests = 0;
    int tests_passed = 0;
    while((ent = readdir(dir)) != NULL) {
        printf("%s", ent->d_name);
        fflush(stdout);
        if (strcmp(ent->d_name, ".") == 0 || strcmp(ent->d_name, "..") == 0) {
            printf(": not a file, skipping...\n");
            continue;
        }
        if (is_valid_test_image(ent->d_name)) {
            total_tests++;
            snprintf(fullpath, sizeof(fullpath),"%s%.13s", filedir, ent->d_name);
            if (compare_with_stb_image(fullpath) == 0) {
                tests_passed++;
                printf(": Passed %3d/%3d\n", tests_passed, total_tests);
            } else {
                printf(": Failed %3d/%3d\n", tests_passed, total_tests);
            }
        } else {
            printf(": Failed filter, skipping...\n");
        }
    } 
    printf("Passed %d / %d test cases\n", tests_passed, total_tests);
    closedir(dir);

/*
    // TODO optional print, remove for actual program
#ifndef GITHUB_ACTIONS
    printf("github actions is not active\n");
    if (data != NULL) {
        FILE *outfile = fopen("thingy.txt", "w");
        char pixel[18];
        for (int i = 0; i < height; i++) {
            for (int j = 0; j < width * n; j+= n) {
                int idx = i * width * n + j;
                fputc('[', outfile);
                for (int k = 0; k < n; k++) {
                    sprintf(pixel, "%hhu", data[idx + k]);
                    fputs(pixel, outfile);
                    if (k != n - 1) {
                        fputc(',', outfile);
                    }
                }
                fputc(']', outfile);
            }
            fputs("\n", outfile);
        }
        fclose(outfile);
    }
#endif
    stbi_image_free(data);
    free(bytes);
*/

    return tests_passed != total_tests; // return 1 if failed for github actions
}
