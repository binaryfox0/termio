#ifndef EXAMPLE_COMMON_H
#define EXAMPLE_COMMON_H

#include <stdint.h>
#include <stdbool.h>
#include <aparse/aparse.h>
#include <termio/termio_config.h>

#define COMMON_ARRSZ(arr) (sizeof((arr)) / sizeof((arr)[0]))

typedef struct termio_keyboard_event termio_keyboard_event_t;
typedef struct termio_renderer termio_renderer_t;

typedef struct
{
    aparse_config_t config;
    aparse_result_t result;
    termio_render_mode_t render_mode;
    uint32_t pixel_width;
    uint32_t pixel_height;
    int32_t render_x;
    int32_t render_y;
} common_args_t;

bool common_handle_key(
        const termio_keyboard_event_t *event,
        bool *running);

bool common_args_parse(
        const int argc, 
        char *const *argv,
        const aparse_argument_t *extend_args,
        const size_t extend_args_count,
        common_args_t *out_args);

void common_args_pre_apply(
        const common_args_t *args);

void common_args_post_apply(
        const common_args_t *args,
        termio_renderer_t *renderer);

void common_args_destroy(common_args_t *args);

#endif /* EXAMPLE_COMMON_H */
