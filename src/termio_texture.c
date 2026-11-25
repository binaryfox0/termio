#include <termio/termio_texture.h>

#include "termio_alloc_priv.h"

typedef struct termio_texture
{
    const void *data;
    uint32_t width;
    uint32_t height;
    size_t bytes_per_row;
    termio_pixel_format_t pixel_format;
} termio_texture_t;

termio_error_t termio_texture_create(
        termio_texture_t **out_texture,
        const void *data,
        const uint32_t width,
        const uint32_t height,
        const size_t bytes_per_row,
        const termio_pixel_format_t pixel_format)
{
    termio_texture_t *texture = NULL;
    if(!out_texture || !data || width == 0 || height == 0 ||
            pixel_format < 0 || pixel_format >= TERMIO_PIXEL_FORMAT_COUNT)
        return TERMIO_ERR_PARAM;

    texture = termio__calloc(1, sizeof(*texture));
    if(!texture)
        return TERMIO_ERR_NO_MEM;

    texture->data = data;
    texture->width = width;
    texture->height = height;
    *out_texture = texture;
    return TERMIO_ERR_OK;
}

void termio_texture_destroy(
        termio_texture_t **texture)
{
    if(!texture || !*texture)
        return;

    termio__free(*texture);
    *texture = NULL;
}
