#ifndef TERMIO_CONFIG_H
#define TERMIO_CONFIG_H

#include <stdint.h>
#include <termio/termio_error.h>

typedef enum termio_render_mode
{
    TERMIO_RENDER_MODE_COMPACT,
    TERMIO_RENDER_MODE_NORMAL,
    TERMIO_RENDER_MODE_COUNT
} termio_render_mode_t;

typedef struct termio_config
{
    termio_render_mode_t render_mode;
    uint32_t pixel_width;
    uint32_t pixel_height;
} termio_config_t;

termio_error_t termio_config_init(
        termio_config_t *out_config);

termio_error_t termio_set_config(
        const termio_config_t *config);
termio_error_t termio_get_config(
        termio_config_t *config);
termio_error_t termio_set_render_mode(
        const termio_render_mode_t render_mode);

#endif /* TERMIO_CONFIG_H */
