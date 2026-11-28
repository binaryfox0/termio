#include <termio/termio_renderer.h>

#include <stdlib.h>
#include <unistd.h>
#include <sys/ioctl.h>

#include <termio/termio_texture.h>
#include "termio_alloc_priv.h"

typedef struct termio_renderer
{
    termio_renderer_config_t config;
    termio_texture_t *current_frame;
    termio_texture_t *last_frame;
} termio_renderer_t;

termio_renderer_config_t termio_renderer_config_default(void)
{
    termio_renderer_config_t config = {0};
    config.pixel_width = 1;
    config.pixel_height = 1;
    return config;
}

termio_error_t termio_get_fit_size(
        const termio_renderer_config_t *config,
        uint32_t *out_width,
        uint32_t *out_height)
{
    struct winsize ws = {0};
    if(!config || !out_width || !out_height)
        return TERMIO_ERR_PARAM;

    if(ioctl(STDERR_FILENO, TIOCGWINSZ, &ws) == -1)
        return TERMIO_ERR_TERMINAL;

    *out_width = ws.ws_col / config->pixel_width;
    *out_height = (uint32_t)(ws.ws_row / ((double)config->pixel_height / 2.0));
    return TERMIO_ERR_OK;
}

termio_error_t termio_renderer_create(
        termio_renderer_t **out_renderer,
        const void *data,
        const uint32_t width,
        const uint32_t height,
        const size_t bytes_per_row,
        const termio_pixel_format_t pixel_format,
        const termio_renderer_config_t *config)
{
    termio_error_t ret = TERMIO_ERR_OK;
    termio_renderer_t *renderer = NULL;
    if(!out_renderer || !data || width == 0 || height == 0 ||
            pixel_format < 0 || pixel_format >= TERMIO_PIXEL_FORMAT_COUNT)
        return TERMIO_ERR_PARAM;

    renderer = termio__calloc(1, sizeof(*renderer));
    if(!renderer)
        return TERMIO_ERR_NO_MEM;

    ret = termio_texture_create_view(
            &renderer->current_frame,
            data,
            width, height, 
            bytes_per_row,
            pixel_format);
    if(ret != TERMIO_ERR_OK)
        goto fail;
    
    ret = termio_texture_create(
            &renderer->last_frame,
            width, height, 
            pixel_format);
    if(ret != TERMIO_ERR_OK)
        goto fail;

    renderer->config = *config;
    *out_renderer = renderer;
    return TERMIO_ERR_OK;

fail:
    termio_renderer_destroy(&renderer);
    return ret;
}

termio_error_t termio_renderer_render(
        termio_renderer_t *renderer)
{
    const void *data = NULL;
    uint32_t width = 0;
    uint32_t height = 0;
    size_t stride = 0;
    termio_pixel_format_t pixel_format = TERMIO_PIXEL_FORMAT_COUNT;

    const uint8_t *data_u8 = NULL;
    if(!renderer)
        return TERMIO_ERR_PARAM;

    termio_texture_get(
            renderer->current_frame,
            &data,
            &width, &height,
            &stride,
            &pixel_format);
  
    data_u8 = data;
    fputs("\x1b[H", stderr);
    for(uint32_t y = 0; y < height / 2; y++)
    {
        for(uint32_t x = 0; x < width; x++)
        {
            fprintf(stderr,
                    "\x1b[38;2;%d;%d;%dm\u2580"
                    "\x1b[48;2;%d;%d;%dm",
                    data_u8[y * stride + (x * 4)],
                    data_u8[y * stride + (x * 4) + 1],
                    data_u8[y * stride + (x * 4) + 2],
                    data_u8[(y + 1) * stride + (x * 4)],
                    data_u8[(y + 1) * stride + (x * 4) + 1],
                    data_u8[(y + 1) * stride + (x * 4) + 2]);
        }
        fputc('\n', stderr);
    }
    return TERMIO_ERR_OK;
}

void termio_renderer_destroy(
        termio_renderer_t **renderer)
{
    if(!renderer || !*renderer)
        return;

    termio_texture_destroy(&(*renderer)->current_frame);
    termio_texture_destroy(&(*renderer)->last_frame);
    termio__free(*renderer);
    *renderer = NULL;
}
