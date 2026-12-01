#ifndef TERMIO_CONFIG_H
#define TERMIO_CONFIG_H

#include <stdbool.h>
#include <stdint.h>
#include <termio/termio_error.h>

typedef enum termio_render_mode
{
    TERMIO_RENDER_MODE_COMPACT,
    TERMIO_RENDER_MODE_NORMAL,
    TERMIO_RENDER_MODE_ASCII,
    TERMIO_RENDER_MODE_BRAILLE,
    TERMIO_RENDER_MODE_COUNT
} termio_render_mode_t;

typedef enum termio_keyboard_mode
{
    TERMIO_KEYBOARD_MODE_LEGACY,
    TERMIO_KEYBOARD_MODE_KITTY,
    TERMIO_KEYBOARD_MODE_COUNT
} termio_keyboard_mode_t;

typedef struct termio_config
{
    termio_render_mode_t render_mode;
    termio_keyboard_mode_t keyboard_mode;
    uint32_t pixel_width;
    uint32_t pixel_height;
    bool mouse_enabled;
} termio_config_t;

termio_error_t termio_config_init(
        termio_config_t *out_config);

termio_error_t termio_set_config(
        const termio_config_t *config);
termio_error_t termio_get_config(
        termio_config_t *config);
termio_error_t termio_set_render_mode(
        const termio_render_mode_t render_mode);
termio_error_t termio_get_render_mode(
        termio_render_mode_t *out_render_mode);
termio_error_t termio_set_pixel_size(
        const uint32_t width,
        const uint32_t height);
termio_error_t termio_get_pixel_size(
        uint32_t *out_width,
        uint32_t *out_height);
termio_error_t termio_set_keyboard_mode(
        const termio_keyboard_mode_t keyboard_mode);
termio_error_t termio_get_keyboard_mode(
        termio_keyboard_mode_t *out_keyboard_mode);
termio_error_t termio_set_mouse_enabled(
        const bool enabled);
termio_error_t termio_get_mouse_enabled(
        bool *out_enabled);

#endif /* TERMIO_CONFIG_H */
