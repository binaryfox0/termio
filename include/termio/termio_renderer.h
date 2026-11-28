#ifndef TERMIO_RENDERER_H
#define TERMIO_RENDERER_H

#include <stdint.h>
#include <termio/termio_error.h>
#include <termio/termio_texture.h>

typedef struct termio_renderer termio_renderer_t;

termio_error_t termio_renderer_create(
        termio_renderer_t **out_renderer,
        const void *data,
        const uint32_t width,
        const uint32_t height,
        const size_t bytes_per_row,
        const termio_pixel_format_t pixel_format);

termio_error_t termio_renderer_render(
        termio_renderer_t *renderer);

void termio_renderer_destroy(
        termio_renderer_t **renderer);

#endif /* TERMIO_RENDERER_H */
