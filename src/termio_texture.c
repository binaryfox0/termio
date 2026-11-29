#include "termio_texture.h"

#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include "termio_alloc_priv.h"

static size_t termio__texture_pixel_size(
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

static bool termio__texture_get_size(
        const uint32_t width,
        const uint32_t height,
        const size_t pixel_size,
        size_t *out_stride,
        size_t *out_size)
{
    size_t stride = 0;

    if(width == 0 || height == 0 || pixel_size == 0 ||
            (size_t)width > SIZE_MAX / pixel_size)
        return false;

    stride = (size_t)width * pixel_size;
    if((size_t)height > SIZE_MAX / stride)
        return false;

    if(out_stride)
        *out_stride = stride;
    if(out_size)
        *out_size = stride * (size_t)height;
    return true;
}

termio_error_t termio__texture_create(
        termio__texture_t **out_texture,
        const uint32_t width,
        const uint32_t height,
        const termio_pixel_format_t pixel_format)
{
    termio__texture_t *texture = NULL;
    size_t texture_size = 0;
    size_t stride = 0;

    if(!out_texture ||
            pixel_format < 0 || pixel_format >= TERMIO_PIXEL_FORMAT_COUNT)
        return TERMIO_ERR_PARAM;

    if(!termio__texture_get_size(width, height,
            termio__texture_pixel_size(pixel_format), &stride, &texture_size))
        return TERMIO_ERR_PARAM;

    texture = termio__calloc(1, sizeof(*texture));
    if(!texture)
        return TERMIO_ERR_NO_MEM;

    texture->data = termio__calloc(texture_size, sizeof(uint8_t));
    if(!texture->data)
    {
        termio__free(texture);
        return TERMIO_ERR_NO_MEM;
    }

    texture->width = width;
    texture->height = height;
    texture->stride = stride;
    texture->pixel_format = pixel_format;
    *out_texture = texture;
    return TERMIO_ERR_OK;
}

termio_error_t termio__texture_create_view(
        termio__texture_t **out_texture,
        const void *data,
        const uint32_t width,
        const uint32_t height,
        const size_t stride,
        const termio_pixel_format_t pixel_format)
{
    termio__texture_t *texture = NULL;
    size_t min_stride = 0;

    if(!out_texture || !data ||
            pixel_format < 0 || pixel_format >= TERMIO_PIXEL_FORMAT_COUNT ||
            !termio__texture_get_size(width, height,
                termio__texture_pixel_size(pixel_format), &min_stride, NULL) ||
            stride < min_stride || (size_t)height > SIZE_MAX / stride)
        return TERMIO_ERR_PARAM;

    texture = termio__calloc(1, sizeof(*texture));
    if(!texture)
        return TERMIO_ERR_NO_MEM;

    texture->data = (void *)(uintptr_t)data;
    texture->width = width;
    texture->height = height;
    texture->stride = stride;
    texture->pixel_format = pixel_format;
    texture->read_only = true;
    *out_texture = texture;
    return TERMIO_ERR_OK;
}

termio_error_t termio__texture_get(
        termio__texture_t *texture,
        void **out_data,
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

termio_error_t termio__texture_resize(
        termio__texture_t *texture,
        const uint32_t width,
        const uint32_t height)
{
    void *data = NULL;
    size_t stride = 0;
    size_t size = 0;

    if(!texture || texture->read_only)
        return TERMIO_ERR_PARAM;

    if(!termio__texture_get_size(width, height,
            termio__texture_pixel_size(texture->pixel_format), &stride, &size))
        return TERMIO_ERR_PARAM;

    data = termio__realloc(texture->data, size);
    if(!data)
        return TERMIO_ERR_NO_MEM;

    memset(data, 0, size);
    texture->data = data;
    texture->width = width;
    texture->height = height;
    texture->stride = stride;
    return TERMIO_ERR_OK;
}

termio_error_t termio__texture_validate_view(
        const termio__texture_t *texture,
        const void *data,
        const uint32_t width,
        const uint32_t height,
        const size_t stride)
{
    size_t min_stride = 0;

    if(!texture || !texture->read_only || !data || stride == 0 ||
            !termio__texture_get_size(width, height,
                termio__texture_pixel_size(texture->pixel_format),
                &min_stride, NULL) || stride < min_stride ||
            (size_t)height > SIZE_MAX / stride)
        return TERMIO_ERR_PARAM;

    return TERMIO_ERR_OK;
}

termio_error_t termio__texture_set_view(
        termio__texture_t *texture,
        const void *data,
        const uint32_t width,
        const uint32_t height,
        const size_t stride)
{
    termio_error_t ret = TERMIO_ERR_OK;

    ret = termio__texture_validate_view(texture, data, width, height, stride);
    if(ret != TERMIO_ERR_OK)
        return ret;

    texture->data = (void *)(uintptr_t)data;
    texture->width = width;
    texture->height = height;
    texture->stride = stride;
    return TERMIO_ERR_OK;
}

void termio__texture_destroy(
        termio__texture_t **texture)
{
    if(!texture || !*texture)
        return;

    if(!(*texture)->read_only)
        termio__free((*texture)->data);
    termio__free(*texture);
    *texture = NULL;
}
