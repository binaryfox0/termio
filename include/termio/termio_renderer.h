#ifndef TERMIO_RENDERER_H
#define TERMIO_RENDERER_H

#include <stdint.h>
#include <stddef.h>
#include <termio/termio_error.h>

typedef struct termio_renderer termio_renderer_t;

typedef enum
{
    TERMIO_PIXEL_FORMAT_GRAY8,
    TERMIO_PIXEL_FORMAT_RGB24,
    TERMIO_PIXEL_FORMAT_BGRA32,
    TERMIO_PIXEL_FORMAT_COUNT
} termio_pixel_format_t;

termio_error_t termio_renderer_create(
        termio_renderer_t **out_renderer,
        const void *data,
        const uint32_t width,
        const uint32_t height,
        const size_t bytes_per_row,
        const termio_pixel_format_t pixel_format);

/* Update the source framebuffer and resize the internal comparison frame.
 * The pixel format is fixed by termio_renderer_create(). The caller retains
 * ownership of data and must keep it valid until the next resize or destroy. */
termio_error_t termio_renderer_resize(
        termio_renderer_t *renderer,
        const void *data,
        const uint32_t width,
        const uint32_t height,
        const size_t bytes_per_row);

/* Position is measured in logical framebuffer pixels, independent of render mode. */
termio_error_t termio_renderer_set_position(
        termio_renderer_t *renderer,
        const int32_t x,
        const int32_t y);

termio_error_t termio_renderer_get_position(
        termio_renderer_t *renderer,
        int32_t *out_x,
        int32_t *out_y);

termio_error_t termio_renderer_invalidate(
        termio_renderer_t *renderer);

termio_error_t termio_renderer_render(
        termio_renderer_t *renderer);

void termio_renderer_destroy(
        termio_renderer_t **renderer);

#endif /* TERMIO_RENDERER_H */
