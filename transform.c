#include "pgm.h"
#include <stdio.h>

/* Verify that an image struct and all of its row pointers are usable */
static int is_valid_image(const PGMImage *img)
{
    if (img == NULL || img->pixels == NULL ||
        img->width <= 0 || img->height <= 0 ||
        img->max_val <= 0 || img->max_val > 255)
    {
        return 0;
    }

    for (int i = 0; i < img->height; i++)
    {
        if (*(img->pixels + i) == NULL)
        {
            return 0;
        }
    }

    return 1;
}

PGMImage *invert_image(const PGMImage *src)
{
    if (!is_valid_image(src))
    {
        fprintf(stderr, "Error: Invalid source image for invert.\n");
        return NULL;
    }

    PGMImage *dst = create_image(src->width, src->height, src->max_val, src->magic);
    if (dst == NULL)
    {
        return NULL;
    }

    for (int i = 0; i < src->height; i++)
    {
        for (int j = 0; j < src->width; j++)
        {
            int val = (int)(*(*(src->pixels + i) + j));
            *(*(dst->pixels + i) + j) = (unsigned char)(src->max_val - val);
        }
    }

    return dst;
}

PGMImage *flip_horizontal(const PGMImage *src)
{
    if (!is_valid_image(src))
    {
        fprintf(stderr, "Error: Invalid source image for horizontal flip.\n");
        return NULL;
    }

    PGMImage *dst = create_image(src->width, src->height, src->max_val, src->magic);
    if (dst == NULL)
    {
        return NULL;
    }

    for (int i = 0; i < src->height; i++)
    {
        for (int j = 0; j < src->width; j++)
        {
            *(*(dst->pixels + i) + j) =
                *(*(src->pixels + i) + (src->width - 1 - j));
        }
    }

    return dst;
}

PGMImage *flip_vertical(const PGMImage *src)
{
    if (!is_valid_image(src))
    {
        fprintf(stderr, "Error: Invalid source image for vertical flip.\n");
        return NULL;
    }

    PGMImage *dst = create_image(src->width, src->height, src->max_val, src->magic);
    if (dst == NULL)
    {
        return NULL;
    }

    for (int i = 0; i < src->height; i++)
    {
        for (int j = 0; j < src->width; j++)
        {
            *(*(dst->pixels + i) + j) =
                *(*(src->pixels + (src->height - 1 - i)) + j);
        }
    }

    return dst;
}

PGMImage *rotate_90_cw(const PGMImage *src)
{
    if (!is_valid_image(src))
    {
        fprintf(stderr, "Error: Invalid source image for clockwise rotation.\n");
        return NULL;
    }

    /* New dimensions are swapped: new_width = old_height, new_height = old_width */
    PGMImage *dst = create_image(src->height, src->width, src->max_val, src->magic);
    if (dst == NULL)
    {
        return NULL;
    }

    for (int r = 0; r < dst->height; r++)
    {
        for (int c = 0; c < dst->width; c++)
        {
            *(*(dst->pixels + r) + c) =
                *(*(src->pixels + (src->height - 1 - c)) + r);
        }
    }

    return dst;
}

PGMImage *rotate_90_ccw(const PGMImage *src)
{
    if (!is_valid_image(src))
    {
        fprintf(stderr, "Error: Invalid source image for counter-clockwise rotation.\n");
        return NULL;
    }

    /* New dimensions are swapped: new_width = old_height, new_height = old_width */
    PGMImage *dst = create_image(src->height, src->width, src->max_val, src->magic);
    if (dst == NULL)
    {
        return NULL;
    }

    for (int r = 0; r < dst->height; r++)
    {
        for (int c = 0; c < dst->width; c++)
        {
            *(*(dst->pixels + r) + c) =
                *(*(src->pixels + c) + (src->width - 1 - r));
        }
    }

    return dst;
}

PGMImage *adjust_brightness(const PGMImage *src, int delta)
{
    if (!is_valid_image(src))
    {
        fprintf(stderr, "Error: Invalid source image for brightness adjustment.\n");
        return NULL;
    }

    PGMImage *dst = create_image(src->width, src->height, src->max_val, src->magic);
    if (dst == NULL)
    {
        return NULL;
    }

    for (int i = 0; i < src->height; i++)
    {
        for (int j = 0; j < src->width; j++)
        {
            /* Use long long so (pixel + delta) can never overflow int */
            long long val = (long long)(*(*(src->pixels + i) + j)) + (long long)delta;
            if (val < 0)
            {
                val = 0;
            }
            else if (val > (long long)src->max_val)
            {
                val = (long long)src->max_val;
            }
            *(*(dst->pixels + i) + j) = (unsigned char)val;
        }
    }

    return dst;
}

PGMImage *adjust_contrast(const PGMImage *src, double factor)
{
    if (!is_valid_image(src))
    {
        fprintf(stderr, "Error: Invalid source image for contrast adjustment.\n");
        return NULL;
    }

    /* Reject NaN, infinity, negative factors, and absurd values */
    if (!(factor >= 0.0 && factor <= 1e6))
    {
        fprintf(stderr, "Error: Contrast factor must be in [0.0, 1000000.0].\n");
        return NULL;
    }

    PGMImage *dst = create_image(src->width, src->height, src->max_val, src->magic);
    if (dst == NULL)
    {
        return NULL;
    }

    /* Anchor around 128 for standard 8-bit images (max_val = 255) */
    double midpoint = (src->max_val == 255) ? 128.0 : ((double)src->max_val / 2.0);

    for (int i = 0; i < src->height; i++)
    {
        for (int j = 0; j < src->width; j++)
        {
            double pixel = (double)(*(*(src->pixels + i) + j));
            double scaled = factor * (pixel - midpoint) + midpoint;
            unsigned char clamped;

            /* Clamp as double first to avoid undefined float-to-int overflow */
            if (scaled <= 0.0)
            {
                clamped = 0;
            }
            else if (scaled >= (double)src->max_val)
            {
                clamped = (unsigned char)src->max_val;
            }
            else
            {
                clamped = (unsigned char)(scaled + 0.5);
            }

            *(*(dst->pixels + i) + j) = clamped;
        }
    }

    return dst;
}