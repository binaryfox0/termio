#include <termio/termio_config.h>

#include "termio_init_priv.h"
#include "termio_renderer_priv.h"

static bool termio__render_mode_valid(termio_render_mode_t mode)
{
    switch(mode)
    {
        case TERMIO_RENDER_MODE_COMPACT:
        case TERMIO_RENDER_MODE_NORMAL:
            return true;
        default:
            return false;
    }
}

static bool termio__keyboard_mode_valid(termio_keyboard_mode_t mode)
{
    switch(mode)
    {
        case TERMIO_KEYBOARD_MODE_LEGACY:
        case TERMIO_KEYBOARD_MODE_KITTY:
            return true;
        default:
            return false;
    }
}

bool termio__config_valid(
        const termio_config_t *config)
{
    return config &&
            termio__render_mode_valid(config->render_mode) &&
            termio__keyboard_mode_valid(config->keyboard_mode) &&
            config->pixel_width > 0 && config->pixel_height > 0;
}

termio_error_t termio_config_init(
        termio_config_t *out_config)
{
    if(!out_config)
        return TERMIO_ERR_PARAM;

    *out_config = (termio_config_t)
    {
        .render_mode = TERMIO_RENDER_MODE_COMPACT,
        .keyboard_mode = TERMIO_KEYBOARD_MODE_LEGACY,
        .pixel_width = 1,
        .pixel_height = 1,
        .mouse_enabled = false
    };

    return TERMIO_ERR_OK;
}

termio_error_t termio_set_config(
        const termio_config_t *config)
{
    termio__instance_t *instance = termio__get_instance();
    termio_config_t old_config = {0};
    termio_error_t err = TERMIO_ERR_OK;

    if(!config || !termio__config_valid(config))
        return TERMIO_ERR_PARAM;
    if(!instance)
        return TERMIO_ERR_UNINITIALIZED;

    old_config = instance->config;

    err = termio__set_keyboard_mode(instance, config->keyboard_mode);
    if(err != TERMIO_ERR_OK)
        return err;

    err = termio__set_mouse_enabled(instance, config->mouse_enabled);
    if(err != TERMIO_ERR_OK)
    {
        termio__set_keyboard_mode(instance, old_config.keyboard_mode);
        return err;
    }

    err = termio__renderer_set_mode(config->render_mode);
    if(err != TERMIO_ERR_OK)
    {
        termio__set_mouse_enabled(instance, old_config.mouse_enabled);
        termio__set_keyboard_mode(instance, old_config.keyboard_mode);
        return err;
    }

    instance->config.render_mode = config->render_mode;
    instance->config.pixel_width = config->pixel_width;
    instance->config.pixel_height = config->pixel_height;
    return TERMIO_ERR_OK;
}

termio_error_t termio_get_config(
        termio_config_t *config)
{
    termio__instance_t *instance = termio__get_instance();

    if(!config)
        return TERMIO_ERR_PARAM;
    if(!instance)
        return TERMIO_ERR_UNINITIALIZED;

    *config = instance->config;
    return TERMIO_ERR_OK;
}

termio_error_t termio_set_render_mode(
        const termio_render_mode_t render_mode)
{
    termio__instance_t *instance = termio__get_instance();
    termio_error_t err = TERMIO_ERR_OK;

    if(!termio__render_mode_valid(render_mode))
        return TERMIO_ERR_PARAM;
    if(!instance)
        return TERMIO_ERR_UNINITIALIZED;

    err = termio__renderer_set_mode(render_mode);
    if(err == TERMIO_ERR_OK)
        instance->config.render_mode = render_mode;

    return err;
}

termio_error_t termio_get_render_mode(
        termio_render_mode_t *out_render_mode)
{
    termio__instance_t *instance = termio__get_instance();

    if(!out_render_mode)
        return TERMIO_ERR_PARAM;
    if(!instance)
        return TERMIO_ERR_UNINITIALIZED;

    *out_render_mode = instance->config.render_mode;
    return TERMIO_ERR_OK;
}

termio_error_t termio_set_pixel_size(
        const uint32_t width,
        const uint32_t height)
{
    termio__instance_t *instance = termio__get_instance();

    if(!width || !height)
        return TERMIO_ERR_PARAM;
    if(!instance)
        return TERMIO_ERR_UNINITIALIZED;

    instance->config.pixel_width = width;
    instance->config.pixel_height = height;
    return TERMIO_ERR_OK;
}

termio_error_t termio_get_pixel_size(
        uint32_t *out_width,
        uint32_t *out_height)
{
    termio__instance_t *instance = termio__get_instance();

    if(!out_width || !out_height)
        return TERMIO_ERR_PARAM;
    if(!instance)
        return TERMIO_ERR_UNINITIALIZED;

    *out_width = instance->config.pixel_width;
    *out_height = instance->config.pixel_height;
    return TERMIO_ERR_OK;
}

termio_error_t termio_set_keyboard_mode(
        const termio_keyboard_mode_t keyboard_mode)
{
    termio__instance_t *instance = termio__get_instance();

    if(!termio__keyboard_mode_valid(keyboard_mode))
        return TERMIO_ERR_PARAM;
    if(!instance)
        return TERMIO_ERR_UNINITIALIZED;

    return termio__set_keyboard_mode(instance, keyboard_mode);
}

termio_error_t termio_get_keyboard_mode(
        termio_keyboard_mode_t *out_keyboard_mode)
{
    termio__instance_t *instance = termio__get_instance();

    if(!out_keyboard_mode)
        return TERMIO_ERR_PARAM;
    if(!instance)
        return TERMIO_ERR_UNINITIALIZED;

    *out_keyboard_mode = instance->config.keyboard_mode;
    return TERMIO_ERR_OK;
}

termio_error_t termio_set_mouse_enabled(
        const bool enabled)
{
    termio__instance_t *instance = termio__get_instance();

    if(!instance)
        return TERMIO_ERR_UNINITIALIZED;

    return termio__set_mouse_enabled(instance, enabled);
}

termio_error_t termio_get_mouse_enabled(
        bool *out_enabled)
{
    termio__instance_t *instance = termio__get_instance();

    if(!out_enabled)
        return TERMIO_ERR_PARAM;
    if(!instance)
        return TERMIO_ERR_UNINITIALIZED;

    *out_enabled = instance->config.mouse_enabled;
    return TERMIO_ERR_OK;
}
