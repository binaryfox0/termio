#include <termio/termio_terminal.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#include <unistd.h>
#include <sys/ioctl.h>

#include <termio/termio_config.h>
#include "termio_init_priv.h"
#include "termio_terminal_priv.h"

termio_error_t termio_get_terminal_size(
        uint32_t *out_width,
        uint32_t *out_height)
{
    struct winsize ws = {0};
    const char *width = NULL;
    const char *height = NULL;
    unsigned long parsed_width = 0;
    unsigned long parsed_height = 0;

    if(!out_width || !out_height)
        return TERMIO_ERR_PARAM;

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
            return TERMIO_ERR_OK;
        }
    }

    if(ioctl(STDERR_FILENO, TIOCGWINSZ, &ws) == 0 &&
            ws.ws_col && ws.ws_row)
    {
        *out_width = ws.ws_col;
        *out_height = ws.ws_row;
        return TERMIO_ERR_OK;
    }

    return TERMIO_ERR_UNHANDLED;
}

termio_error_t termio__terminal_to_logical_pixel(
        uint32_t x,
        uint32_t y,
        uint32_t *out_x,
        uint32_t *out_y)
{
    termio__instance_t *instance = NULL;
    termio_config_t *config = NULL;
    uint64_t logical_x = 0;
    uint64_t logical_y = 0;
    uint32_t y_scale = 1U;

    if(!out_x || !out_y)
        return TERMIO_ERR_PARAM;

    instance = termio__get_instance();
    if(!instance)
        return TERMIO_ERR_UNINITIALIZED;

    config = &instance->config;

    if(!config->pixel_width || !config->pixel_height)
        return TERMIO_ERR_PARAM;

    switch(config->render_mode)
    {
        case TERMIO_RENDER_MODE_COMPACT:
            y_scale = 2U;
            break;

        case TERMIO_RENDER_MODE_NORMAL:
        case TERMIO_RENDER_MODE_ASCII:
        case TERMIO_RENDER_MODE_BRAILLE:
            break;

        default:
            return TERMIO_ERR_UNHANDLED;
    }

    logical_x = x / config->pixel_width;
    logical_y = ((uint64_t)y * y_scale) / config->pixel_height;
    if(logical_x > UINT32_MAX || logical_y > UINT32_MAX)
        return TERMIO_ERR_UNHANDLED;

    *out_x = (uint32_t)logical_x;
    *out_y = (uint32_t)logical_y;
    return TERMIO_ERR_OK;
}

termio_error_t termio_get_fit_size(
        uint32_t *out_width,
        uint32_t *out_height)
{
    termio_error_t err = TERMIO_ERR_OK;
    termio__instance_t *instance = NULL;
    uint32_t width = 0;
    uint32_t height = 0;

    if(!out_width || !out_height)
        return TERMIO_ERR_PARAM;

    instance = termio__get_instance();
    if(!instance)
        return TERMIO_ERR_UNINITIALIZED;

    err = termio_get_terminal_size(&width, &height);
    if(err != TERMIO_ERR_OK)
        return err;

    return termio__terminal_to_logical_pixel(width, height, out_width, out_height);
}

void termio_clear_terminal(void)
{
    /* clear entire screen */
    fputs("\x1b[2J", stderr); 
}
