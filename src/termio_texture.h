#ifndef TERMIO__TEXTURE_H
#define TERMIO__TEXTURE_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <termio/termio_renderer.h>

typedef struct termio__texture
{
    void *data;
    uint32_t width;
    uint32_t height;
    size_t stride;
    termio_pixel_format_t pixel_format;
    bool read_only;
} termio__texture_t;

termio_error_t termio__texture_create(
        termio__texture_t **out_texture,
        const uint32_t width,
        const uint32_t height,
        const termio_pixel_format_t pixel_format);

termio_error_t termio__texture_create_view(
        termio__texture_t **out_texture,
        const void *data,
        const uint32_t width,
        const uint32_t height,
        const size_t stride,
        const termio_pixel_format_t pixel_format);

termio_error_t termio__texture_get(
        termio__texture_t *texture,
        void **out_data,
        uint32_t *out_width,
        uint32_t *out_height,
        size_t *out_stride,
        termio_pixel_format_t *out_pixel_format);

termio_error_t termio__texture_resize(
        termio__texture_t *texture,
        const uint32_t width,
        const uint32_t height);

termio_error_t termio__texture_validate_view(
        const termio__texture_t *texture,
        const void *data,
        const uint32_t width,
        const uint32_t height,
        const size_t stride);

termio_error_t termio__texture_set_view(
        termio__texture_t *texture,
        const void *data,
        const uint32_t width,
        const uint32_t height,
        const size_t stride);

void termio__texture_destroy(
        termio__texture_t **texture);

#endif /* TERMIO__TEXTURE_H */
