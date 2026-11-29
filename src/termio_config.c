#include <termio/termio_config.h>

#include <stddef.h>
#include "termio_init_priv.h"
#include "termio_renderer_priv.h"

#define TERMIO__CONFIG_IMPL(cond, code) \
    { \
        termio__instance_t *instance = NULL; \
        if(!(cond)) \
            return TERMIO_ERR_PARAM; \
        instance = termio__get_instance(); \
        if(!instance) \
            return TERMIO_ERR_UNINITIALIZED; \
        code \
        return TERMIO_ERR_OK; \
    }

#define TERMIO__CONFIG_GET_IMPL(dest, src) \
    { \
        termio__instance_t *instance = NULL; \
        if(!(dest)) \
            return TERMIO_ERR_PARAM; \
        instance = termio__get_instance(); \
        if(!instance) \
            return TERMIO_ERR_UNINITIALIZED; \
        *(dest) = instance->src; \
        return TERMIO_ERR_OK; \
    }

termio_error_t termio_config_init(
        termio_config_t *out_config)
{
    if(!out_config)
        return TERMIO_ERR_PARAM;

    out_config->render_mode = TERMIO_RENDER_MODE_COMPACT;
    out_config->pixel_width = 1;
    out_config->pixel_height = 1;
    return TERMIO_ERR_OK;
}

termio_error_t termio_set_config(
        const termio_config_t *config)
    TERMIO__CONFIG_IMPL(config,
        {
            termio_error_t err = termio__renderer_set_mode(
                    config->render_mode);
            if(err != TERMIO_ERR_OK)
                return err;

            instance->config = *config;
        })

termio_error_t termio_get_config(
        termio_config_t *config)
    TERMIO__CONFIG_GET_IMPL(config, config)

termio_error_t termio_set_render_mode(
        const termio_render_mode_t render_mode)
    TERMIO__CONFIG_IMPL(
            render_mode >= 0 &&
            render_mode < TERMIO_RENDER_MODE_COUNT,
        {
            termio_error_t err = termio__renderer_set_mode(render_mode);
            if(err != TERMIO_ERR_OK)
                return err;

            instance->config.render_mode = render_mode;
        })

termio_error_t termio_get_render_mode(
        termio_render_mode_t *out_render_mode)
    TERMIO__CONFIG_GET_IMPL(out_render_mode, config.render_mode)

termio_error_t termio_set_pixel_size(
        const uint32_t width,
        const uint32_t height)
    TERMIO__CONFIG_IMPL(width > 0 && height > 0,
        {
            instance->config.pixel_width = width;
            instance->config.pixel_height = height;
        })

termio_error_t termio_get_pixel_size(
        uint32_t *out_width,
        uint32_t *out_height)
    TERMIO__CONFIG_IMPL(out_width && out_height,
        {
            *out_width = instance->config.pixel_width;
            *out_height = instance->config.pixel_height;
        })