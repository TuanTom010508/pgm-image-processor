#include "pgm.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

PGMImage *create_image(int width, int height, int max_val, const char *magic) {
    /* 1. Validate dimensions, max pixel value, and format */
    if (width <= 0 || height <= 0 || max_val <= 0 || max_val > 255) {
        fprintf(stderr, "Error: Invalid image parameters (%dx%d, max_val=%d).\n",
                width, height, max_val);
        return NULL;
    }

    if (magic == NULL || (strcmp(magic, "P2") != 0 && strcmp(magic, "P5") != 0)) {
        fprintf(stderr, "Error: Unsupported PGM format.\n");
        return NULL;
    }

    if ((size_t)height > SIZE_MAX / sizeof(unsigned char *)) {
        fprintf(stderr, "Error: Image height is too large.\n");
        return NULL;
    }

    /* 2. Allocate the PGMImage struct */
    PGMImage *img = (PGMImage *)malloc(sizeof(PGMImage));
    if (img == NULL) {
        fprintf(stderr, "Error: Failed to allocate PGMImage struct.\n");
        return NULL;
    }

    img->width = width;
    img->height = height;
    img->max_val = max_val;
    img->magic[0] = magic[0];
    img->magic[1] = magic[1];
    img->magic[2] = '\0';
    img->pixels = NULL;

    /* 3. Allocate the vertical array of row pointers */
    img->pixels = (unsigned char **)malloc((size_t)height * sizeof(unsigned char *));
    if (img->pixels == NULL) {
        fprintf(stderr, "Error: Failed to allocate row pointer array.\n");
        free(img);
        return NULL;
    }

    /* 4. Allocate each row initialized to 0 (black) */
    for (int i = 0; i < height; i++) {
        img->pixels[i] = (unsigned char *)calloc((size_t)width, sizeof(unsigned char));
        if (img->pixels[i] == NULL) {
            fprintf(stderr, "Error: Failed to allocate row %d.\n", i);
            /* Roll back all rows allocated so far (0 .. i-1) */
            for (int j = 0; j < i; j++) {
                free(img->pixels[j]);
            }
            free(img->pixels);
            free(img);
            return NULL;
        }
    }

    return img;
}

void free_image(PGMImage *img) {
    if (img == NULL) {
        return;
    }

    if (img->pixels != NULL) {
        /* Free every individual row FIRST */
        for (int i = 0; i < img->height; i++) {
            free(img->pixels[i]);
            img->pixels[i] = NULL;
        }
        /* Then free the array of row pointers */
        free(img->pixels);
        img->pixels = NULL;
    }

    /* Finally free the struct container */
    free(img);
}