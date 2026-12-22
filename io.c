#include "pgm.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>

/* Skip whitespace and '# ...' comment lines in PGM headers */
static void skip_ws_and_comments(FILE *fp) {
    int ch;
    while ((ch = fgetc(fp)) != EOF) {
        if (isspace(ch)) {
            continue;
        }
        if (ch == '#') {
            while ((ch = fgetc(fp)) != EOF && ch != '\n') {
                /* Consume comment until end of line */
            }
            continue;
        }
        /* Put back the first meaningful character for fscanf */
        ungetc(ch, fp);
        break;
    }
}

PGMImage *read_pgm(const char *filename) {
    if (filename == NULL) {
        fprintf(stderr, "Error: Input filename is NULL.\n");
        return NULL;
    }

    /* Open in binary mode for both P2 and P5 to avoid Windows CRLF/EOF quirks */
    FILE *fp = fopen(filename, "rb");
    if (fp == NULL) {
        fprintf(stderr, "Error: Cannot open file '%s' for reading.\n", filename);
        return NULL;
    }

    /* 1. Read and validate magic number ("P2" or "P5") */
    char magic[3] = {0};
    if (fscanf(fp, "%2s", magic) != 1 ||
        (strcmp(magic, "P2") != 0 && strcmp(magic, "P5") != 0)) {
        fprintf(stderr, "Error: Invalid or unsupported PGM magic header.\n");
        fclose(fp);
        return NULL;
    }

    /* Ensure magic token is not glued to trailing garbage like "P24" */
    int next_ch = fgetc(fp);
    if (next_ch == EOF || (!isspace(next_ch) && next_ch != '#')) {
        fprintf(stderr, "Error: Malformed PGM magic header.\n");
        fclose(fp);
        return NULL;
    }
    if (next_ch == '#') {
        ungetc(next_ch, fp);
    }

    /* 2. Read width, height, and max_val */
    int width = 0, height = 0, max_val = 0;

    skip_ws_and_comments(fp);
    if (fscanf(fp, "%d", &width) != 1) {
        fprintf(stderr, "Error: Failed to read image width.\n");
        fclose(fp);
        return NULL;
    }

    skip_ws_and_comments(fp);
    if (fscanf(fp, "%d", &height) != 1) {
        fprintf(stderr, "Error: Failed to read image height.\n");
        fclose(fp);
        return NULL;
    }

    skip_ws_and_comments(fp);
    if (fscanf(fp, "%d", &max_val) != 1) {
        fprintf(stderr, "Error: Failed to read max pixel value.\n");
        fclose(fp);
        return NULL;
    }

    /* 3. Allocate 2D pixel grid */
    PGMImage *img = create_image(width, height, max_val, magic);
    if (img == NULL) {
        fclose(fp);
        return NULL;
    }

    /* 4. Read raw pixel matrix */
    if (strcmp(magic, "P2") == 0) {
        for (int i = 0; i < img->height; i++) {
            for (int j = 0; j < img->width; j++) {
                int val = 0;
                if (fscanf(fp, "%d", &val) != 1) {
                    fprintf(stderr, "Error: Incomplete or invalid P2 pixel data at (%d, %d).\n",
                            i, j);
                    free_image(img);
                    fclose(fp);
                    return NULL;
                }
                if (val < 0 || val > img->max_val) {
                    fprintf(stderr, "Error: P2 pixel value %d out of range [0, %d] at (%d, %d).\n",
                            val, img->max_val, i, j);
                    free_image(img);
                    fclose(fp);
                    return NULL;
                }
                *(*(img->pixels + i) + j) = (unsigned char)val;
            }
        }
    } else {
        /* P5: consume EXACTLY ONE whitespace byte right after max_val */
        int sep = fgetc(fp);
        if (sep == EOF || !isspace(sep)) {
            fprintf(stderr, "Error: Missing single whitespace after max_val in P5 header.\n");
            free_image(img);
            fclose(fp);
            return NULL;
        }

        for (int i = 0; i < img->height; i++) {
            size_t read_count = fread(*(img->pixels + i), sizeof(unsigned char),
                                      (size_t)img->width, fp);
            if (read_count != (size_t)img->width) {
                fprintf(stderr, "Error: Unexpected end of P5 pixel data at row %d.\n", i);
                free_image(img);
                fclose(fp);
                return NULL;
            }
            for (int j = 0; j < img->width; j++) {
                if (*(*(img->pixels + i) + j) > img->max_val) {
                    fprintf(stderr, "Error: P5 pixel value out of range [0, %d] at (%d, %d).\n",
                            img->max_val, i, j);
                    free_image(img);
                    fclose(fp);
                    return NULL;
                }
            }
        }
    }

    fclose(fp);
    return img;
}

int write_pgm(const char *filename, const PGMImage *img) {
    if (filename == NULL || img == NULL || img->pixels == NULL) {
        fprintf(stderr, "Error: Invalid argument passed to write_pgm.\n");
        return -1;
    }

    if (img->width <= 0 || img->height <= 0 || img->max_val <= 0 || img->max_val > 255) {
        fprintf(stderr, "Error: Cannot write image with invalid metadata.\n");
        return -1;
    }

    if (strcmp(img->magic, "P2") != 0 && strcmp(img->magic, "P5") != 0) {
        fprintf(stderr, "Error: Unsupported output format '%s'.\n", img->magic);
        return -1;
    }

    FILE *fp = fopen(filename, "wb");
    if (fp == NULL) {
        fprintf(stderr, "Error: Cannot open file '%s' for writing.\n", filename);
        return -1;
    }

    if (fprintf(fp, "%s\n%d %d\n%d\n",
                img->magic, img->width, img->height, img->max_val) < 0) {
        fprintf(stderr, "Error: Failed to write PGM header.\n");
        fclose(fp);
        return -1;
    }

    if (strcmp(img->magic, "P2") == 0) {
        for (int i = 0; i < img->height; i++) {
            if (*(img->pixels + i) == NULL) {
                fprintf(stderr, "Error: NULL row pointer at row %d.\n", i);
                fclose(fp);
                return -1;
            }
            for (int j = 0; j < img->width; j++) {
                int written = fprintf(fp, "%d%c",
                                      (int)(*(*(img->pixels + i) + j)),
                                      (j == img->width - 1) ? '\n' : ' ');
                if (written < 0) {
                    fprintf(stderr, "Error: Failed to write P2 pixel data.\n");
                    fclose(fp);
                    return -1;
                }
            }
        }
    } else {
        for (int i = 0; i < img->height; i++) {
            if (*(img->pixels + i) == NULL) {
                fprintf(stderr, "Error: NULL row pointer at row %d.\n", i);
                fclose(fp);
                return -1;
            }
            size_t written = fwrite(*(img->pixels + i), sizeof(unsigned char),
                                    (size_t)img->width, fp);
            if (written != (size_t)img->width) {
                fprintf(stderr, "Error: Failed to write P5 pixel data at row %d.\n", i);
                fclose(fp);
                return -1;
            }
        }
    }

    if (fclose(fp) != 0) {
        fprintf(stderr, "Error: Failed to close output file '%s'.\n", filename);
        return -1;
    }

    return 0;
}