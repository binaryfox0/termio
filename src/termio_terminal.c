#include <termio/termio_terminal.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#include <unistd.h>
#include <sys/ioctl.h>

#include <termio/termio_config.h>
#include "termio_init_priv.h"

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

termio_error_t termio_get_fit_size(
        uint32_t *out_width,
        uint32_t *out_height)
{
    termio_error_t err = TERMIO_ERR_OK;
    termio__instance_t *instance = NULL;
    termio_config_t *config = NULL;
    uint32_t width = 0, height = 0;
    if(!out_width || !out_height)
        return TERMIO_ERR_PARAM;

    instance = termio__get_instance();
    if(!instance)
        return TERMIO_ERR_UNINITIALIZED;
    
    config = &instance->config;
    err = termio_get_terminal_size(&width, &height);
    if(err != TERMIO_ERR_OK)
        return err;
   
    switch(config->render_mode)
    {
        case TERMIO_RENDER_MODE_COMPACT:
            *out_width = width / config->pixel_width;
            *out_height = (uint32_t)(((uint64_t)height * 2U) / config->pixel_height);
            break;

        case TERMIO_RENDER_MODE_NORMAL:
        case TERMIO_RENDER_MODE_ASCII:
        case TERMIO_RENDER_MODE_BRAILLE:
            *out_width = width / config->pixel_width;
            *out_height = height / config->pixel_height;
            break;

        default:
            return TERMIO_ERR_UNHANDLED;
    }
    return TERMIO_ERR_OK;
}

void termio_clear_terminal(void)
{
    /* clear entire screen */
    fputs("\x1b[2J", stderr); 
}
