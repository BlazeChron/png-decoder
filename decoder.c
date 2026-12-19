//#include <stdio.h>
#include <stdlib.h>

#include "bitreader.h"
#include "decompress.h"

#include "decoder.h"
#include "logger.h"

#define MAX_CHUNKS 1000 //idk how large

struct chunk {
        unsigned int chunk_length;
        unsigned int chunk_type;
        unsigned char *chunk_data;
};

int read_chunk(struct bitreader *br, struct chunk *c);
void print_chunk_type(unsigned int chunk_type);
unsigned int read_four_bytes(struct bitreader *br);
int paeth_predictor(int row, int col, unsigned char recon[], int stride, int bytes_per_pixel);
int recon_a(int r, int c, unsigned char recon[], int width, int bytes_per_pixel);
int recon_b(int r, int c, unsigned char recon[], int width);
int recon_c(int r, int c, unsigned char recon[], int stride, int bytes_per_pixel);
void free_chunks(struct chunk *chunks, int valid_chunks);

int decode_png_file(char *filename, unsigned char **bytes, unsigned int* w,
                    unsigned int* h, int *n)
{
        if (*bytes != NULL) {
                DEBUG_PRINT("bytes pointer is not NULL\n");
                return -2;
        }
        struct bitreader *br = make_bitreader(filename); 

        // .png signature validation
        unsigned char png_signature[] = "\x89PNG\r\n\x1a\n";
        for (int i = 0; i < 8; i++) {
                if (png_signature[i] != read_byte(br)) {
                        DEBUG_PRINT("Invalid PNG Signature\n");
                        free_bitreader(br);
                        return -1;
                }
        }

        // reading chunks
        // TODO MAX_CHUNKS should probably be dynamically calculated
        struct chunk chunks[MAX_CHUNKS];
        int valid_chunks = 0;
        struct chunk *chunksptr = chunks;
        // idk if there's a better way to do this
        unsigned int IEND = 'I' << 24 | 'E' << 16 | 'N' << 8 | 'D';
        unsigned int tRNS = 't' << 24 | 'R' << 16 | 'N' << 8 | 'S';
        struct chunk *trns_chunkptr = NULL;
        while (1) {
                read_chunk(br, chunksptr);
                print_chunk_type(chunksptr->chunk_type);
                valid_chunks++;
                if (chunksptr->chunk_type == tRNS) {
                        // set alpha channel color here
                        trns_chunkptr = chunksptr;
                }
                if (chunksptr->chunk_type == IEND) {
                        break;
                }
                *chunksptr++;
        }
        DEBUG_PRINT("chunk count found: %d\n", valid_chunks);

        // reading IHDR chunk
        int ihdr_index = 0;
        unsigned int width = 0;
        unsigned int height = 0;
        unsigned int bitd = 0;
        unsigned int colort = 0;
        unsigned int compm = 0;
        unsigned int filterm = 0;
        unsigned int interlacem = 0;

        for (int i = 3; i >= 0; i--) {
                width |= *(chunks[0].chunk_data + ihdr_index++) << (i * 8);
        }
        for (int i = 3; i >= 0; i--) {
                height |= *(chunks[0].chunk_data + ihdr_index++) << (i * 8);
        }
        bitd = *(chunks[0].chunk_data + ihdr_index++);
        colort = *(chunks[0].chunk_data + ihdr_index++);
        compm = *(chunks[0].chunk_data + ihdr_index++);
        filterm = *(chunks[0].chunk_data + ihdr_index++);
        interlacem = *(chunks[0].chunk_data + ihdr_index++);
        if (compm != 0)  {
                DEBUG_PRINT("invalid compression method");
                free_bitreader(br);
                free_chunks(chunks, valid_chunks);
                return -1;
        }
        if (filterm != 0)  {
                DEBUG_PRINT("invalid filter method");
                free_bitreader(br);
                free_chunks(chunks, valid_chunks);
                return -1;
        }

        {
            int valid = 0;
            switch(colort) {
                case 0: {
                    // flags don't collide so it doesn't matter
                    unsigned int allowed_bitd = 1 + 2 + 4 + 8 + 16;
                    valid = (bitd & allowed_bitd) != 0;
                    *n = 1;
                } break;
                case 2: {
                    unsigned int allowed_bitd = 8 + 16;
                    valid = (bitd & allowed_bitd) != 0;
                    *n = 3;
                } break;
                case 3: {
                    unsigned int allowed_bitd = 1 + 2 + 4 + 8;
                    valid = (bitd & allowed_bitd) != 0;
                } break;
                case 4: {
                    unsigned int allowed_bitd = 8 + 16;
                    valid = (bitd & allowed_bitd) != 0;
                    *n = 2;
                } break;
                case 6: {
                    unsigned int allowed_bitd = 8 + 16;
                    valid = (bitd & allowed_bitd) != 0;
                    *n = 4;
                } break;
                default: {
                    // invalid colort bitd combination
                } break;
            }
            if (!valid) {
                DEBUG_PRINT("colort + bitd combination is invalid\n");
                free_bitreader(br);
                free_chunks(chunks, valid_chunks);
                return -1;
            }

            // TODO enable bitd = 16
            if (bitd == 16) {
                DEBUG_PRINT("bitd 16 not yet implemented\n");
                free_bitreader(br);
                free_chunks(chunks, valid_chunks);
                return -1;
            }
        }

        if (interlacem != 0)  {
                DEBUG_PRINT("interlacing not supported");
                free_bitreader(br);
                free_chunks(chunks, valid_chunks);
                return -1;
        }
        DEBUG_PRINT("width: %u height: %u\n", width, height);


        // compiling IDAT chunks
        FILE *tmp = tmpfile();
        int idat_chunk_lengths = 0;
        if (tmp == NULL) {
                DEBUG_PRINT("unable to create tmp file for IDAT chunks\n");
                free_bitreader(br);
                free_chunks(chunks, valid_chunks);
                return -1;
        }
        // taking advantage of PNG spec requiring consecutive IDAT chunks
        unsigned int IDAT = 'I' << 24 | 'D' << 16 | 'A' << 8 | 'T';
        for (int i = 0; i < valid_chunks; i++) {
                if (chunks[i].chunk_type != IDAT) {
                        continue;
                }
                DEBUG_PRINT("found IDAT of length: %d\n", chunks[i].chunk_length);
                idat_chunk_lengths += chunks[i].chunk_length;
                for (unsigned int j = 0; j < chunks[i].chunk_length;
                     j++) {
                        fputc(*(chunks[i].chunk_data + j), tmp);
                }
        }

        int num_color_channels = *n; // number of color channels

        // TODO output is fixed at 8 bits per color channel
        // Should it be adjustable?
        int bytes_per_pixel = num_color_channels;

        DEBUG_PRINT("num_color_channels: %d bitd: %d bytesperpixel: %d\n", num_color_channels, bitd, bytes_per_pixel);

        int stride = width * bytes_per_pixel;
        // this is an over/underestimate when bitd != 8
        char *decompressed_bytes = malloc(sizeof(char) * (stride + 1) * height);

        fflush(tmp);
        rewind(tmp);
        struct bitreader *idat_br = malloc(sizeof(struct bitreader));
        idat_br->fptr = tmp;
        idat_br->numbits = 0;
        idat_br->b = 0;
        decompress(idat_br, decompressed_bytes);
        DEBUG_PRINT("decompress finished\n");
        if (decompressed_bytes == NULL) {
                DEBUG_PRINT("failed decompress\n");
                free_chunks(chunks, valid_chunks);
                free_bitreader(idat_br);
                free_bitreader(br);
                *bytes = NULL;
        }

        // Reconstructed array of pixels
        int recon_size;
        if (trns_chunkptr == NULL) {
                recon_size = sizeof(unsigned char) * height * stride;
        } else {
                // note that the extra space is left to accomodate tRNS optional alpha channel
                recon_size = sizeof(unsigned char) * height * (width * (bytes_per_pixel + 1));
        }

        // changing filter per line relies on unfiltered image data
        // TODO make this more efficient, also free it
        unsigned char *recon_init = malloc(recon_size);
        //int idat_iterator0 = 0;
        //for (int r = 0; r < height; r++) {
        //        // Leading filter byte
        //        unsigned char filter_type = decompressed_bytes[idat_iterator0++];
        //        int c = 0;
        //        while (c < stride) {
        //                unsigned int curr_byte = decompressed_bytes[idat_iterator0++];
        //                for (int i = 8 / bitd - 1; i >= 0; i--) {
        //                        unsigned int filter_x = curr_byte >> (i * bitd);
        //                        filter_x = filter_x & bitd_mask;
        //                        recon_init[r * stride + c] = filter_x & 255;
        //                        c++;
        //                }
        //        }
        //}
        unsigned char *recon = malloc(recon_size);
        unsigned int bitd_mask = (1 << bitd) - 1;
        int idat_iterator = 0;
        for (int r = 0; r < height; r++) {
                // Leading filter byte
                unsigned char filter_type = decompressed_bytes[idat_iterator++];
                DEBUG_PRINT("filter type %d\n", filter_type);
                int c = 0;
                while (c < stride) {
                        unsigned int curr_byte = decompressed_bytes[idat_iterator++];
                        if (filter_type == 0) {
                                curr_byte = curr_byte;
                        } else if (filter_type == 1) {
                                curr_byte = curr_byte + recon_a(r, c, recon, stride, bytes_per_pixel);
                        } else if (filter_type == 2) {
                                curr_byte = curr_byte + recon_b(r, c, recon, stride);
                        } else if (filter_type == 3) {
                                int ave = (recon_a(r, c, recon, stride, bytes_per_pixel) + recon_b(r, c, recon, stride)) / 2;
                                curr_byte = curr_byte + ave;
                        } else if (filter_type == 4) {
                                curr_byte = curr_byte + paeth_predictor(r, c, recon, stride, bytes_per_pixel);
                        } else {
                                DEBUG_PRINT("Unknown filter type %d\n", filter_type);
                        }

                        //int intended_output_format = 255; //8 bits
                        //unsigned int tmp = (unsigned int)((recon_x & 255) * intended_output_format / ((1 << bitd) - 1));
                        //DEBUG_PRINT("idx:%d recon_x &255 %d tmp & 255 %d\n", r * stride + c, recon_x & 255, tmp & 255);
                        for (int i = 8 / bitd - 1; i >= 0; i--) {
                                unsigned int filter_x = curr_byte >> (i * bitd);
                                filter_x = filter_x & bitd_mask;
                                recon[r * stride + c] = filter_x & 255;
                                c++;
                        }
                }
        }

        // POST PROCESSING
        // tRNS ancillary chunk
        if (trns_chunkptr != NULL) {
                if (colort == 0) {
                        // This is 2 bytes big
                        unsigned char transparent = *(trns_chunkptr->chunk_data + 1);
                        DEBUG_PRINT("transparent: %u chunk_data: %u %u", transparent, *(trns_chunkptr->chunk_data), *(trns_chunkptr->chunk_data + 1));
                        for (int i = recon_size / 2 - 1; i >= 0; i--) {
                                // shift everything by 1, max alpha value follows bitd
                                recon[i * 2 + 1] = (recon[i] == transparent ? 0 : ~0) & ((1 << bitd) - 1);
                                recon[i * 2] = recon[i];
                        }
                } else if (colort == 2) {
                        // This is RGB 3 * 2 bytes big
                        unsigned char transparent_r = *(trns_chunkptr->chunk_data + 1);
                        unsigned char transparent_g = *(trns_chunkptr->chunk_data + 3);
                        unsigned char transparent_b = *(trns_chunkptr->chunk_data + 5);
                        DEBUG_PRINT("transparent_r: %u ", transparent_r);
                        DEBUG_PRINT("transparent_g: %u ", transparent_g);
                        DEBUG_PRINT("transparent_b: %u \n", transparent_b);
                        DEBUG_PRINT("recon_size: %u \n", recon_size);
                        for (int i = recon_size * 3 / 4 - 3; i >= 0; i-=3) {
                                // shift everything by 1, max alpha value follows bitd
                                if (recon[i] == transparent_r
                                    && recon[i + 1] == transparent_g
                                    && recon[i + 2] == transparent_b) {
                                        recon[i * 4 / 3 + 3] = 0;
                                } else {
                                        recon[i * 4 / 3 + 3] = (~0) & ((1 << bitd) - 1);
                                }
                                recon[i * 4 / 3] = recon[i];
                                recon[i * 4 / 3 + 1] = recon[i + 1];
                                recon[i * 4 / 3 + 2] = recon[i + 2];
                        }
                } else {
                        // TODO should this return an error?
                        DEBUG_PRINT("Invalid presence of tRNS chunk\n");
                }
        }

        // normalise values to 255
        int intended_output_format = 255; //8 bits
        for (int i = 0; i < recon_size; i++) {
                unsigned int tmp = (unsigned int)recon[i] * intended_output_format / ((1 << bitd) - 1);
                recon[i] = tmp & 255;
        }

        *w = width;
        *h = height;
        *bytes = recon;

        // cleanup
        free_chunks(chunks, valid_chunks);
        free(decompressed_bytes);
        free_bitreader(idat_br);
        free_bitreader(br);

        return 0;
}

void free_chunks(struct chunk *chunks, int valid_chunks)
{
        // cleanup
        for (int i = 0; i < valid_chunks; i++) {
                if (chunks[i].chunk_data != NULL) {
                        free(chunks[i].chunk_data);
                }
        }
}


int paeth_predictor(int row, int col, unsigned char recon[], int stride, int bytes_per_pixel) {
        int a = recon_a(row, col, recon, stride, bytes_per_pixel);
        int b = recon_b(row, col, recon, stride);
        int c = recon_c(row, col, recon, stride, bytes_per_pixel);
        int p = a + b - c;
        int pa = p - a > 0 ? p - a : a - p;
        int pb = p - b > 0 ? p - b : b - p;
        int pc = p - c > 0 ? p - c : c - p;
        if (pa <= pb && pa <= pc) {
                return a;
        } else if (pb <= pc) {
                return b;
        } else {
                return c;
        }
}

int recon_a(int r, int c, unsigned char recon[], int stride, int bytes_per_pixel) {
        if (c >= bytes_per_pixel) {
                return recon[r * stride + c - bytes_per_pixel];
        } else {
                return 0;
        }
}
int recon_b(int r, int c, unsigned char recon[], int stride) {
        if (r > 0) {
                return recon[(r - 1) * stride + c];
        } else {
                return 0;
        }
}
int recon_c(int r, int c, unsigned char recon[], int stride, int bytes_per_pixel) {
        if (r > 0 && c >= bytes_per_pixel) {
                return recon[(r - 1) * stride + c - bytes_per_pixel];
        } else {
                return 0;
        }
}

unsigned int read_four_bytes(struct bitreader *br)
{
        unsigned int value = 0;
        for (int i = 3; i >= 0; i--) {
                value |= read_byte(br) << (i * 8);
        }
        return value;
}

void print_chunk_type(unsigned int chunk_type) {
        char letters[5];
        for (int i = 0; i < 4; i++) {
                letters[i] = (chunk_type >> ((3 - i) * 8)) & 255;
        }
        letters[4] = '\0';
        DEBUG_PRINT("chunk_type: %s\n", letters);
}

int read_chunk(struct bitreader *br, struct chunk *c)
{
        // Reading chunks
        // File is big endian, so need to hack it with bitreader
        c->chunk_length = read_four_bytes(br);
        DEBUG_PRINT("chunk length: %u\n", c->chunk_length);

        c->chunk_type = read_four_bytes(br);

        c->chunk_data = malloc(c->chunk_length * sizeof(unsigned char));
        for (int i = 0; i < c->chunk_length; i++) {
                c->chunk_data[i] = read_byte(br);
        }

        // yea I'm not doing CRC maybe another time
        unsigned int chunk_crc = read_four_bytes(br);

        return 0;
}
