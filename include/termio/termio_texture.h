#ifndef TERMIO_TEXTURE_H
#define TERMIO_TEXTURE_H

#include <stdint.h>
#include <stddef.h>
#include <termio/termio_error.h>

typedef struct termio_texture termio_texture_t;

typedef enum
{
    TERMIO_PIXEL_FORMAT_BGRA32,
    TERMIO_PIXEL_FORMAT_COUNT
} termio_pixel_format_t;

termio_error_t termio_texture_create(
        termio_texture_t **out_texture,
        const void *data,
        const uint32_t width,
        const uint32_t height,
        const size_t bytes_per_row,
        const termio_pixel_format_t pixel_format);

void termio_texture_destroy(
        termio_texture_t **texture);

#endif /* TERMIO_TEXTURE_H */
