#include <termio/termio_config.h>

#include "termio_init_priv.h"
#include "termio_renderer_priv.h"

#define TERMIO__SETTER_IMPL(cond, dest, src, pre_set_code) \
    { \
        termio__instance_t *instance = NULL; \
        if(!(cond)) \
            return TERMIO_ERR_PARAM; \
        instance = termio__get_instance(); \
        if(!instance) \
            return TERMIO_ERR_UNINITIALIZED; \
        pre_set_code \
        instance->dest = (src); \
        return TERMIO_ERR_OK; \
    }

#define TERMIO__GETTER_IMPL(dest, src) \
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
    TERMIO__SETTER_IMPL(config, config, *config, {})

termio_error_t termio_get_config(
        termio_config_t *config)
    TERMIO__GETTER_IMPL(config, config)

termio_error_t termio_set_render_mode(
        const termio_render_mode_t render_mode)
    TERMIO__SETTER_IMPL(render_mode >= 0 && 
            render_mode < TERMIO_RENDER_MODE_COUNT, 
            config.render_mode, render_mode, {
        termio_error_t err = termio__renderer_set_mode(render_mode);
        if(err != TERMIO_ERR_OK)
            return err;
        instance->config.pixel_width = 2;
    })
