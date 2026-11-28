#include <termio/termio_renderer.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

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

static bool termio__get_terminal_size(
    uint32_t *out_width,
    uint32_t *out_height)
{
    struct winsize ws = {0};
    const char *width = NULL;
    const char *height = NULL;
    unsigned long parsed_width = 0;
    unsigned long parsed_height = 0;

    if(!out_width || !out_height)
        return false;

    width = getenv("WIDTH");
    height = getenv("HEIGHT");

    if(width && height)
    {
        parsed_width = strtoul(width, NULL, 10);
        parsed_height = strtoul(height, NULL, 10);

        if(parsed_width > 0 && parsed_width <= UINT32_MAX &&
           parsed_height > 0 && parsed_height <= UINT32_MAX)
        {
            *out_width = (uint32_t)parsed_width;
            *out_height = (uint32_t)parsed_height;
            return true;
        }
    }

    if(ioctl(STDERR_FILENO, TIOCGWINSZ, &ws) == 0 &&
       ws.ws_col && ws.ws_row)
    {
        *out_width = ws.ws_col;
        *out_height = ws.ws_row;
        return true;
    }

    return false;
}

termio_error_t termio_get_fit_size(
        const termio_renderer_config_t *config,
        uint32_t *out_width,
        uint32_t *out_height)
{
    uint32_t width = 0, height = 0;
    if(!config || !out_width || !out_height)
        return TERMIO_ERR_PARAM;

    if(!termio__get_terminal_size(&width, &height))
        return TERMIO_ERR_TERMINAL;

    *out_width = width / config->pixel_width;
    *out_height = (uint32_t)(height / ((double)config->pixel_height / 2.0));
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

termio_error_t termio_renderer_render(termio_renderer_t *renderer)
{
    void *data = NULL;
    uint32_t width = 0;
    uint32_t height = 0;
    size_t stride = 0;
    termio_pixel_format_t pixel_format = TERMIO_PIXEL_FORMAT_COUNT;

    uint8_t *data_u8 = NULL;
    uint8_t current_fg[3] = {0};
    uint8_t current_bg[3] = {0};
    bool fg_valid = false;
    bool bg_valid = false;

    if(!renderer)
        return TERMIO_ERR_PARAM;

    termio_texture_get(
            renderer->current_frame,
            &data,
            &width, &height,
            &stride,
            &pixel_format);

    data_u8 = data;

    fprintf(stderr, "\x1b[H");
    for(uint32_t y = 0; y + 1 < height; y += 2)
    {
        for(uint32_t x = 0; x < width; x++)
        {
            const uint8_t *top = data_u8 + y * stride + x * 4;
            const uint8_t *bottom = data_u8 + (y + 1) * stride + x * 4;
            uint8_t top_r = 0;
            uint8_t top_g = 0;
            uint8_t top_b = 0;
            uint8_t bottom_r = 0;
            uint8_t bottom_g = 0;
            uint8_t bottom_b = 0;

            if(pixel_format == TERMIO_PIXEL_FORMAT_BGRA32)
            {
                top_r = top[2];
                top_g = top[1];
                top_b = top[0];

                bottom_r = bottom[2];
                bottom_g = bottom[1];
                bottom_b = bottom[0];
            }

            if(!fg_valid || memcmp(current_fg, top, 3) != 0)
            {
                fprintf(
                    stderr,
                    "\x1b[38;2;%u;%u;%um",
                    (unsigned int)top_r,
                    (unsigned int)top_g,
                    (unsigned int)top_b
                );

                memcpy(current_fg, top, 3);
                fg_valid = true;
            }

            if(!bg_valid || memcmp(current_bg, bottom, 3) != 0)
            {
                fprintf(
                    stderr,
                    "\x1b[48;2;%u;%u;%um",
                    (unsigned int)bottom_r,
                    (unsigned int)bottom_g,
                    (unsigned int)bottom_b
                );

                memcpy(current_bg, bottom, 3);
                bg_valid = true;
            }

            fputs("\u2580", stderr);
        }

        if(y + 2 < height)
            fprintf(stderr, "\x1b[%u;1H", (unsigned int)(y / 2 + 2));
    }

    /* Reset style. */
    fputs("\x1b[0m", stderr);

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
