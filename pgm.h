#ifndef PGM_H
#define PGM_H

typedef struct
{
    char magic[3];          /* "P2" or "P5" plus null terminator '\0' */
    int width;              /* number of columns */
    int height;             /* number of rows */
    int max_val;            /* maximum gray value (1..255 for 8-bit) */
    unsigned char **pixels; /* 2D array: height rows x width columns */
} PGMImage;

/* Memory management (memory.c) */
PGMImage *create_image(int width, int height, int max_val, const char *magic);
void free_image(PGMImage *img);

/* File I/O (io.c) */
PGMImage *read_pgm(const char *filename);
int write_pgm(const char *filename, const PGMImage *img);

/* Image transformations (transform.c) */
PGMImage *invert_image(const PGMImage *src);
PGMImage *flip_horizontal(const PGMImage *src);
PGMImage *flip_vertical(const PGMImage *src);
PGMImage *rotate_90_cw(const PGMImage *src);
PGMImage *rotate_90_ccw(const PGMImage *src);
PGMImage *adjust_brightness(const PGMImage *src, int delta);
PGMImage *adjust_contrast(const PGMImage *src, double factor);

#endif /* PGM_H */