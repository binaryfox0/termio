#include <termio/termio_texture.h>

#include <stdbool.h>
#include "termio_alloc_priv.h"

typedef struct termio_texture
{
    void *data;
    uint32_t width;
    uint32_t height;
    size_t stride;
    termio_pixel_format_t pixel_format;
    bool read_only;
} termio_texture_t;

static size_t termio__pixel_size(
        const termio_pixel_format_t pixel_format)
{
    switch(pixel_format)
    {
        case TERMIO_PIXEL_FORMAT_BGRA32:
            return sizeof(uint8_t) * 4;

        default:
            return 0;
    }
}

termio_error_t termio_texture_create(
        termio_texture_t **out_texture,
        const uint32_t width,
        const uint32_t height,
        const termio_pixel_format_t pixel_format)
{
    termio_error_t ret = TERMIO_ERR_OK;
    termio_texture_t *texture = NULL;
    size_t texture_size = 0;
    if(!out_texture || width == 0 || height == 0 ||
            pixel_format < 0 || pixel_format >= TERMIO_PIXEL_FORMAT_COUNT)
        return TERMIO_ERR_PARAM;

    texture = termio__calloc(1, sizeof(*texture));
    if(!texture)
        return TERMIO_ERR_NO_MEM;

    texture_size = width * height * termio__pixel_size(pixel_format);
    if(texture_size == 0)
    {
        ret = TERMIO_ERR_UNHANDLED;
        goto fail;
    }

    texture->data = termio__calloc(texture_size, sizeof(uint8_t));
    if(!texture->data)
    {
        ret = TERMIO_ERR_NO_MEM;
        goto fail;
    }

    texture->width = width;
    texture->height = height;
    texture->stride = width * 4;
    *out_texture = texture;
    return TERMIO_ERR_OK;

fail:
    termio__free(texture);
    return ret;
}

termio_error_t termio_texture_create_view(
        termio_texture_t **out_texture,
        const void *data,
        const uint32_t width,
        const uint32_t height,
        const size_t stride,
        const termio_pixel_format_t pixel_format)
{
    termio_texture_t *texture = NULL;
    if(!out_texture || !data || width == 0 || height == 0 ||
            pixel_format < 0 || pixel_format >= TERMIO_PIXEL_FORMAT_COUNT)
        return TERMIO_ERR_PARAM;

    texture = termio__calloc(1, sizeof(*texture));
    if(!texture)
        return TERMIO_ERR_NO_MEM;

    texture->data = (void*)(uintptr_t)data;
    texture->width = width;
    texture->height = height;
    texture->stride = stride;
    texture->read_only = true;
    *out_texture = texture;
    return TERMIO_ERR_OK;
}

termio_error_t termio_texture_get(
        termio_texture_t *texture,
        const void **out_data,
        uint32_t *out_width,
        uint32_t *out_height,
        size_t *out_stride,
        termio_pixel_format_t *out_pixel_format)
{
    if(!texture)
        return TERMIO_ERR_PARAM;

    if(out_data)
        *out_data = texture->data;
    if(out_width)
        *out_width = texture->width;
    if(out_height)
        *out_height = texture->height;
    if(out_stride)
        *out_stride = texture->stride;
    if(out_pixel_format)
        *out_pixel_format = texture->pixel_format;

    return TERMIO_ERR_OK;
}

void termio_texture_destroy(
        termio_texture_t **texture)
{
    if(!texture || !*texture)
        return;

    if(!(*texture)->read_only)
        termio__free((*texture)->data);
    termio__free(*texture);
    *texture = NULL;
}
