#include "pgm.h"
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void print_usage(const char *prog_name)
{
    fprintf(stderr,
            "Usage:\n"
            "  %s <input.pgm> <output.pgm> <operation> [value]\n\n"
            "Operations:\n"
            "  invert              Invert colors (max_val - pixel)\n"
            "  flip_h              Flip horizontally (left <-> right)\n"
            "  flip_v              Flip vertically (top <-> bottom)\n"
            "  rotate_cw           Rotate 90 degrees clockwise\n"
            "  rotate_ccw          Rotate 90 degrees counter-clockwise\n"
            "  brightness <delta>  Shift brightness by integer delta (e.g., 40 or -40)\n"
            "  contrast <factor>   Scale contrast by factor >= 0.0 (e.g., 1.5 or 0.5)\n",
            prog_name);
}

static int parse_int_strict(const char *str, int *out)
{
    if (str == NULL || str[0] == '\0' || isspace((unsigned char)str[0]))
    {
        return 0;
    }

    char *end = NULL;
    errno = 0;
    long val = strtol(str, &end, 10);

    if (errno == ERANGE || end == str || *end != '\0' ||
        val < INT_MIN || val > INT_MAX)
    {
        return 0;
    }

    *out = (int)val;
    return 1;
}

static int parse_double_strict(const char *str, double *out)
{
    if (str == NULL || str[0] == '\0' || isspace((unsigned char)str[0]))
    {
        return 0;
    }

    char *end = NULL;
    errno = 0;
    double val = strtod(str, &end);

    if (errno == ERANGE || end == str || *end != '\0')
    {
        return 0;
    }

    *out = val;
    return 1;
}

int main(int argc, char *argv[])
{
    if (argc < 4)
    {
        fprintf(stderr, "Error: Missing required arguments.\n\n");
        print_usage(argv[0]);
        return 1;
    }

    const char *input_path = argv[1];
    const char *output_path = argv[2];
    const char *op = argv[3];

    int delta = 0;
    double factor = 0.0;
    int needs_value = 0;

    /* Validate operation and CLI arguments BEFORE loading large files */
    if (strcmp(op, "brightness") == 0)
    {
        needs_value = 1;
        if (argc != 5)
        {
            fprintf(stderr, "Error: 'brightness' requires exactly 1 integer value.\n");
            return 1;
        }
        if (!parse_int_strict(argv[4], &delta))
        {
            fprintf(stderr, "Error: Invalid integer delta '%s'.\n", argv[4]);
            return 1;
        }
    }
    else if (strcmp(op, "contrast") == 0)
    {
        needs_value = 1;
        if (argc != 5)
        {
            fprintf(stderr, "Error: 'contrast' requires exactly 1 numeric factor.\n");
            return 1;
        }
        if (!parse_double_strict(argv[4], &factor) ||
            !(factor >= 0.0 && factor <= 1e6))
        {
            fprintf(stderr, "Error: Contrast factor '%s' must be in [0.0, 1000000.0].\n",
                    argv[4]);
            return 1;
        }
    }
    else if (strcmp(op, "invert") == 0 ||
             strcmp(op, "flip_h") == 0 ||
             strcmp(op, "flip_v") == 0 ||
             strcmp(op, "rotate_cw") == 0 ||
             strcmp(op, "rotate_ccw") == 0)
    {
        needs_value = 0;
        if (argc != 4)
        {
            fprintf(stderr, "Error: Operation '%s' does not take extra arguments.\n", op);
            return 1;
        }
    }
    else
    {
        fprintf(stderr, "Error: Unknown operation '%s'.\n\n", op);
        print_usage(argv[0]);
        return 1;
    }

    (void)needs_value;

    /* 1. Load source image */
    PGMImage *src = read_pgm(input_path);
    if (src == NULL)
    {
        return 1;
    }

    /* 2. Apply selected transformation (allocates a new pixel grid) */
    PGMImage *result = NULL;
    if (strcmp(op, "invert") == 0)
    {
        result = invert_image(src);
    }
    else if (strcmp(op, "flip_h") == 0)
    {
        result = flip_horizontal(src);
    }
    else if (strcmp(op, "flip_v") == 0)
    {
        result = flip_vertical(src);
    }
    else if (strcmp(op, "rotate_cw") == 0)
    {
        result = rotate_90_cw(src);
    }
    else if (strcmp(op, "rotate_ccw") == 0)
    {
        result = rotate_90_ccw(src);
    }
    else if (strcmp(op, "brightness") == 0)
    {
        result = adjust_brightness(src, delta);
    }
    else if (strcmp(op, "contrast") == 0)
    {
        result = adjust_contrast(src, factor);
    }

    if (result == NULL)
    {
        free_image(src);
        return 1;
    }

    /* 3. Write result image to disk */
    if (write_pgm(output_path, result) != 0)
    {
        free_image(result);
        free_image(src);
        return 1;
    }

    printf("Success: %s | %s | %dx%d -> %dx%d | saved to '%s'\n",
           op, result->magic, src->width, src->height,
           result->width, result->height, output_path);

    /* 4. Free every dynamically allocated matrix cleanly */
    free_image(result);
    free_image(src);
    return 0;
}