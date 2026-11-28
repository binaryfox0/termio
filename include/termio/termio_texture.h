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
        const uint32_t width,
        const uint32_t height,
        const termio_pixel_format_t pixel_format);

termio_error_t termio_texture_create_view(
        termio_texture_t **out_texture,
        const void *data,
        const uint32_t width,
        const uint32_t height,
        const size_t stride,
        const termio_pixel_format_t pixel_format);

termio_error_t termio_texture_get(
        termio_texture_t *texture,
        const void **out_data,
        uint32_t *out_width,
        uint32_t *out_height,
        size_t *out_stride,
        termio_pixel_format_t *out_pixel_format);


void termio_texture_destroy(
        termio_texture_t **texture);

#endif /* TERMIO_TEXTURE_H */
