#include <stdio.h>
#include <stdlib.h>

#include "decoder.h"
#define STB_IMAGE_IMPLEMENTATION
#include "test/third_party/stb_image.h"

// Compares with stb_image, returns 0 on success and 1 on failed test
int compare_with_stb_image(char *full_filepath) {
    int width, height, n0, n1;

    // own api
    unsigned char *bytes = NULL;
    decode_png_file(full_filepath, &bytes, &width, &height, &n0);

    // stb_image.h implementation
    unsigned char *data = stbi_load(full_filepath, &width, &height, &n1, 0);
    int n = n1;
    //printf("n0: %d, n1: %d\n", n0, n1);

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
                        printf("idx: %d Expected: %d Output: %d\n", idx, data[idx], bytes[idx]);
                        //printf("?");
                    } else {
                        //printf(data[idx] ? "1" : " ");
                    }
            }
            printf("\n");
        }
    } else {
        test_failed = 1;
    }

        printf("\n");
        printf("\n");
    for (int i = 0; i < height; i++) {
        for (int j = 0; j < width * n; j++) {
                int idx = i * width * n + j;
                printf(bytes[idx] ? "1" : " ");
        }
        printf("\n");
    }
        printf("\n");
        printf("\n");

    for (int i = 0; i < height; i++) {
        for (int j = 0; j < width * n; j++) {
                int idx = i * width * n + j;
                printf(data[idx] ? "1" : " ");
        }
        printf("\n");
    }

    stbi_image_free(data);
    free(bytes);

    return test_failed;
}

int main(int argc, char *argv[])
{
        if (argc < 2) {
                printf("Usage: [filepath]\n");
                return -1;
        }

        char filedir[] = "./test/pngsuite/png/";
        char fullpath[sizeof(filedir) + 13];
        snprintf(fullpath, sizeof(fullpath),"%s%.13s", filedir, argv[1]);
        int test_failed = compare_with_stb_image(fullpath);
        printf(test_failed ? "test failed\n" : "test passed\n");


        // test output
        unsigned char *bytes = NULL;
        unsigned int width;
        unsigned int height;
        int n0;
        decode_png_file(fullpath, &bytes, &width, &height, &n0);
        printf("width: %u height: %u\n", width, height);

        FILE *outfile = fopen("thingy.txt", "w");
        char pixel[18];

        unsigned char *data = stbi_load(fullpath, &width, &height, &n0, 0);
        printf("width: %u height: %u\n", width, height);
        FILE *outfile2 = fopen("thingy2.txt", "w");
#if BYTES_PER_PIXEL == 1
        for (int i = 0; i < height; i++) {
                for (int j = 0; j < width * 1; j+= 1) {
                        int idx = i * width * 1 + j;
                        sprintf(pixel, "[%hhu]", 
                                bytes[idx]);
                        fputs(pixel, outfile);
                }
                fputs("\n", outfile);
        }

        for (int i = 0; i < height; i++) {
                for (int j = 0; j < width * 1; j+= 1) {
                        int idx = i * width * 1 + j;
                        sprintf(pixel, "[%hhu]", 
                                data[idx]);
                        fputs(pixel, outfile2);
                }
                fputs("\n", outfile2);
        }
#endif
#if BYTES_PER_PIXEL == 2
        for (int i = 0; i < height; i++) {
                for (int j = 0; j < width * 2; j+= 2) {
                        int idx = i * width * 2 + j;
                        sprintf(pixel, "[%hhu,%hhu]", 
                                bytes[idx],
                                bytes[idx + 1]);
                        fputs(pixel, outfile);
                }
                fputs("\n", outfile);
        }

        for (int i = 0; i < height; i++) {
                for (int j = 0; j < width * 2; j+= 2) {
                        int idx = i * width * 2 + j;
                        sprintf(pixel, "[%hhu,%hhu]", 
                                data[idx],
                                data[idx + 1]);
                        fputs(pixel, outfile2);
                }
                fputs("\n", outfile2);
        }
#endif
#if BYTES_PER_PIXEL == 3
        for (int i = 0; i < height; i++) {
                for (int j = 0; j < width * 3; j+= 3) {
                        int idx = i * width * 3 + j;
                        sprintf(pixel, "[%hhu,%hhu,%hhu]", 
                                bytes[idx],
                                bytes[idx + 1],
                                bytes[idx + 2]);
                        fputs(pixel, outfile);
                }
                fputs("\n", outfile);
        }
        
        for (int i = 0; i < height; i++) {
                for (int j = 0; j < width * 3; j+= 3) {
                        int idx = i * width * 3 + j;
                        sprintf(pixel, "[%hhu,%hhu,%hhu]", 
                                data[idx],
                                data[idx + 1],
                                data[idx + 2]);
                        fputs(pixel, outfile2);
                }
                fputs("\n", outfile2);
        }
#endif
#if BYTES_PER_PIXEL == 4
        for (int i = 0; i < height; i++) {
                for (int j = 0; j < width * 4; j+= 4) {
                        int idx = i * width * 4 + j;
                        sprintf(pixel, "[%hhu,%hhu,%hhu,%hhu]", 
                                bytes[idx],
                                bytes[idx + 1],
                                bytes[idx + 2],
                                bytes[idx + 3]);
                        fputs(pixel, outfile);
                }
                fputs("\n", outfile);
        }
        
        for (int i = 0; i < height; i++) {
                for (int j = 0; j < width * 4; j+= 4) {
                        int idx = i * width * 4 + j;
                        sprintf(pixel, "[%hhu,%hhu,%hhu,%hhu]", 
                                data[idx],
                                data[idx + 1],
                                data[idx + 2],
                                data[idx + 3]);
                        fputs(pixel, outfile2);
                }
                fputs("\n", outfile2);
        }
#endif
        fclose(outfile);
        free(bytes);
        fclose(outfile2);
        free(data);
}
