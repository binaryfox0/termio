#include "common.h"

#include <stdio.h>
#include <string.h>

#include <termio/termio_event.h>
#include <termio/termio_renderer.h>

bool common_handle_key(
        const termio_keyboard_event_t *event,
        bool *running)
{
    if(!event || !running)
        return false;

    if(event->key == TERMIO_KEY_ESCAPE ||
       (event->key == TERMIO_KEY_C &&
        (event->modifiers & TERMIO_MOD_CTRL)))
    {
        *running = false;
        return true;
    }

    return false;
}

static const char *render_mode_strings[TERMIO_RENDER_MODE_COUNT] =
{
    [TERMIO_RENDER_MODE_COMPACT] = "compact",
    [TERMIO_RENDER_MODE_NORMAL] = "normal",
    [TERMIO_RENDER_MODE_ASCII] = "ascii",
    [TERMIO_RENDER_MODE_BRAILLE] = "braille"
};

static aparse_verify_result_t verify_render_mode(
        void *userdata,
        const aparse_argument_t *arg,
        const void *value)
{
    (void)userdata;
    const char *string = *(const char**)value;
    for(size_t i = 0; i < COMMON_ARRSZ(render_mode_strings); i++)
    {
        if(strcmp(render_mode_strings[i], string) == 0)
            return NULL;
    }
    return "unknown render mode, expected: compact, normal, ascii, braille";
}

static termio_render_mode_t get_render_mode(
        const char *string)
{
    for(size_t i = 0; i < COMMON_ARRSZ(render_mode_strings); i++)
    {
        if(strcmp(render_mode_strings[i], string) == 0)
            return (termio_render_mode_t)i;
    }
    return TERMIO_RENDER_MODE_COMPACT;
}

bool common_args_parse(
        const int argc, 
        char *const *argv,
        const aparse_argument_t *extend_args,
        const size_t extend_args_count,
        common_args_t *out_args)
{
    const char *render_mode = NULL;
    const aparse_argument_t args[] =
    {
        {
            .kind = APARSE_ARGUMENT_OPTION,
            .shortopt = "-render",
            .longopt = "--render-mode",
            .type = APARSE_TYPE_STRING,
            .size = APARSE_STRING_UNBOUNDED,
            .out_val = &render_mode,
            .default_val = APARSE_PTR(const char*, "compact"),
            .help = "Rendering mode (compact, normal, ascii, braille)"
        },
        {
            .kind = APARSE_ARGUMENT_OPTION,
            .shortopt = "-pxw",
            .longopt = "--pixel-width",
            .type = APARSE_TYPE_UINT,
            .size = sizeof(out_args->pixel_width),
            .out_val = &out_args->pixel_width,
            .default_val = APARSE_PTR(uint32_t, 1),
            .help = "Horizontal logical pixel scale"
        },
        {
            .kind = APARSE_ARGUMENT_OPTION,
            .shortopt = "-pxh",
            .longopt = "--pixel-height",
            .type = APARSE_TYPE_UINT,
            .size = sizeof(out_args->pixel_height),
            .out_val = &out_args->pixel_height,
            .default_val = APARSE_PTR(uint32_t, 1),
            .help = "Vertical logical pixel scale"
        },
        {
            .kind = APARSE_ARGUMENT_OPTION,
            .shortopt = "-x",
            .longopt = NULL,
            .type = APARSE_TYPE_INT,
            .size = sizeof(out_args->render_x),
            .out_val = &out_args->render_x,
            .default_val = APARSE_PTR(int32_t, 0),
            .help = "Horizontal rendering offset"
        },
        {
            .kind = APARSE_ARGUMENT_OPTION,
            .shortopt = "-y",
            .longopt = NULL,
            .type = APARSE_TYPE_INT,
            .size = sizeof(out_args->render_y),
            .out_val = &out_args->render_y,
            .default_val = APARSE_PTR(int32_t, 0),
            .help = "Vertical rendering offset"
        },
        {
            .kind = APARSE_ARGUMENT_EXTENSION,
            .children = extend_args,
            .children_count = extend_args_count
        }
    };
    aparse_error_t aparse_rc = APARSE_ERR_OK;
    aparse_config_t config = {0};

    if(!out_args)
        return false;

    config = aparse_default_config;
    config.version.longopt = NULL;
    config.version.shortopt = NULL;

    out_args->config = config;
    aparse_rc = aparse_parse_from_argv(argc, argv, args, COMMON_ARRSZ(args), &config, &out_args->result);

    if(aparse_rc == APARSE_ERR_USER && out_args->result.user_error == APARSE_UERR_HELP)
    {
        aparse_print_usage(&out_args->result);
        fputc('\n', stderr);
        fputs("libtermio example", stderr);
        fputc('\n', stderr);
        aparse_print_help(&out_args->result);
        return false;
    }
    else if(aparse_rc != APARSE_ERR_OK)
    {
        if(aparse_rc == APARSE_ERR_USER)
            aparse_print_error(&out_args->result);
        else
            fprintf(stderr, "error: %s\n", aparse_strerror(aparse_rc));
        return false;
    }

    out_args->render_mode = get_render_mode(render_mode);
    return true;
}

void common_args_pre_apply(
        const common_args_t *args)
{
    termio_set_render_mode(args->render_mode);
    termio_set_pixel_size(args->pixel_width, args->pixel_height);
}

void common_args_post_apply(
        const common_args_t *args,
        termio_renderer_t *renderer)
{
    termio_renderer_set_position(renderer, args->render_x, args->render_y);
}

void common_args_destroy(common_args_t *args)
{
    aparse_destroy_result(&args->result, &args->config);
    *args = (common_args_t){0};
}
