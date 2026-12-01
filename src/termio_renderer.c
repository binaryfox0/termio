#include <termio/termio_renderer.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#include <termio/termio_terminal.h>
#include "termio_texture.h"
#include "termio_alloc_priv.h"
#include "termio_renderer_priv.h"
#include "termio_utils.h"
#include "termio_init_priv.h"

typedef struct termio_renderer
{
    termio__texture_t *current_frame;
    termio__texture_t *last_frame;

    int32_t x;
    int32_t y;

    /* Source rectangle in the framebuffer */
    uint32_t clip_x;
    uint32_t clip_y;
    uint32_t clip_w;
    uint32_t clip_h;

    /* Destination position on the terminal */
    uint32_t render_x;
    uint32_t render_y;

    /* force re-render entire framebuffer */
    bool last_frame_valid;
} termio_renderer_t;

static termio_error_t termio__clip_framebuffer(
        termio_renderer_t *renderer,
        const int32_t x,
        const int32_t y)
{
    termio_error_t err = TERMIO_ERR_OK;
    uint32_t max_width = 0;
    uint32_t max_height = 0;

    int64_t left = 0;
    int64_t top = 0;
    int64_t right = 0;
    int64_t bottom = 0;

    int64_t clip_left = 0;
    int64_t clip_top = 0;
    int64_t clip_right = 0;
    int64_t clip_bottom = 0;

    if(!renderer || !renderer->current_frame)
        return TERMIO_ERR_PARAM;

    err = termio_get_fit_size(&max_width, &max_height);
    if(err != TERMIO_ERR_OK)
        return err;

    /* Framebuffer bounding box in terminal coordinates */
    left = x;
    top = y;
    right = left + renderer->current_frame->width;
    bottom = top + renderer->current_frame->height;

    /* Intersection with terminal boundaries */
    clip_left = TERMIO__MAX(left, 0);
    clip_top = TERMIO__MAX(top, 0);
    clip_right = TERMIO__MIN(right, (int64_t)max_width);
    clip_bottom = TERMIO__MIN(bottom, (int64_t)max_height);

    /* No visible intersection */
    if(clip_right <= clip_left || clip_bottom <= clip_top)
    {
        renderer->clip_x = 0;
        renderer->clip_y = 0;
        renderer->clip_w = 0;
        renderer->clip_h = 0;

        renderer->render_x = 0;
        renderer->render_y = 0;

        return TERMIO_ERR_OK;
    }

    /* Source rectangle in framebuffer coordinates */
    renderer->clip_x = (uint32_t)(clip_left - left);
    renderer->clip_y = (uint32_t)(clip_top - top);
    renderer->clip_w = (uint32_t)(clip_right - clip_left);
    renderer->clip_h = (uint32_t)(clip_bottom - clip_top);

    /* Destination position on terminal */
    renderer->render_x = (uint32_t)clip_left;
    renderer->render_y = (uint32_t)clip_top;

    return TERMIO_ERR_OK;
}


termio_error_t termio_renderer_create(
        termio_renderer_t **out_renderer,
        const void *data,
        const uint32_t width,
        const uint32_t height,
        const size_t bytes_per_row,
        const termio_pixel_format_t pixel_format)
{
    termio_error_t ret = TERMIO_ERR_OK;
    termio_renderer_t *renderer = NULL;
    if(!out_renderer || !data || width == 0 || height == 0 ||
            !TERMIO__ENUM_IN_RANGE(PIXEL_FORMAT, pixel_format))
        return TERMIO_ERR_PARAM;

    renderer = termio__calloc(1, sizeof(*renderer));
    if(!renderer)
        return TERMIO_ERR_NO_MEM;

    ret = termio__texture_create_view(
            &renderer->current_frame,
            data,
            width, height, 
            bytes_per_row,
            pixel_format);
    if(ret != TERMIO_ERR_OK)
        goto fail;
    
    ret = termio__texture_create(
            &renderer->last_frame,
            width, height, 
            pixel_format);
    if(ret != TERMIO_ERR_OK)
        goto fail;

    ret = termio__clip_framebuffer(renderer, 0, 0);
    if(ret != TERMIO_ERR_OK)
        goto fail;

    *out_renderer = renderer;
    return TERMIO_ERR_OK;

fail:
    termio_renderer_destroy(&renderer);
    return ret;
}

termio_error_t termio_renderer_set_position(
        termio_renderer_t *renderer,
        const int32_t x,
        const int32_t y)
{
    termio_error_t err = TERMIO_ERR_OK;
    if(!renderer)
        return TERMIO_ERR_PARAM;

    err = termio__clip_framebuffer(renderer, x, y);
    if(err != TERMIO_ERR_OK)
        return err;

    renderer->x = x;
    renderer->y = x;
    renderer->last_frame_valid = false;
    return TERMIO_ERR_OK;
}

termio_error_t termio_renderer_get_position(
        termio_renderer_t *renderer,
        int32_t *out_x,
        int32_t *out_y)
{
    if(!renderer || (!out_x && !out_y))
        return TERMIO_ERR_PARAM;

    if(out_x)
        *out_x = renderer->x;
    if(out_y)
        *out_y = renderer->y;
    return TERMIO_ERR_OK;
}
/* ========================================================================= */
/* MARK: Renderer helpers                                                    */
/* ========================================================================= */

#define TERMIO__RENDERER_BEGIN(renderer, instance, data, stride, last_data, last_stride) \
    do { \
        if(!(renderer) || !(instance) || !(renderer)->current_frame || \
           !(renderer)->last_frame) \
            return TERMIO_ERR_PARAM; \
        \
        (data) = (renderer)->current_frame->data; \
        (stride) = (renderer)->current_frame->stride; \
        (last_data) = (renderer)->last_frame->data; \
        (last_stride) = (renderer)->last_frame->stride; \
        \
        if((renderer)->current_frame->pixel_format != TERMIO_PIXEL_FORMAT_BGRA32) \
            return TERMIO_ERR_UNHANDLED; \
        if(!(data) || !(last_data) || \
           !(instance)->config.pixel_width || !(instance)->config.pixel_height) \
            return TERMIO_ERR_PARAM; \
        if(!(renderer)->clip_w || !(renderer)->clip_h) \
            return TERMIO_ERR_OK; \
    } while(0)

#define TERMIO__RENDERER_DIRTY(renderer, pixel, last_pixel) \
    (!(renderer)->last_frame_valid || memcmp((pixel), (last_pixel), 3) != 0)

#define TERMIO__RENDERER_END(renderer) \
    do { \
        fputs("\x1b[0m", stderr); \
        (renderer)->last_frame_valid = true; \
        return TERMIO_ERR_OK; \
    } while(0)

/* ========================================================================= */
/* MARK: Compact renderer                                                    */
/* ========================================================================= */

static termio_error_t termio__renderer_render_compact(
        termio_renderer_t *renderer,
        termio__instance_t *instance)
{
    const uint8_t *data = NULL;
    uint8_t *last_data = NULL;
    size_t stride = 0;
    size_t last_stride = 0;

    uint64_t first_half_y = 0;
    uint64_t render_end_half_y = 0;
    uint64_t first_cell_y = 0;
    uint64_t last_cell_y = 0;

    uint32_t pixel_width = 0;
    uint32_t pixel_height = 0;
    uint32_t source_x = 0;
    uint32_t source_top_y = 0;
    uint32_t source_bottom_y = 0;

    const uint8_t *top = NULL;
    const uint8_t *bottom = NULL;
    const uint8_t *foreground = NULL;
    uint8_t *last_top = NULL;
    uint8_t *last_bottom = NULL;

    uint8_t current_fg[3] = {0};
    uint8_t current_bg[3] = {0};
    bool fg_valid = false;
    bool bg_valid = false;
    bool bg_default = false;

    TERMIO__RENDERER_BEGIN(
            renderer, instance, data, stride, last_data, last_stride);

    pixel_width = instance->config.pixel_width;
    pixel_height = instance->config.pixel_height;

    /* Calculate the destination range in half-block rows. */
    first_half_y = (uint64_t)renderer->render_y * pixel_height;
    render_end_half_y =
            ((uint64_t)renderer->render_y + renderer->clip_h) * pixel_height;

    first_cell_y = first_half_y / 2;
    last_cell_y = (render_end_half_y - 1) / 2;

    /* Render each terminal cell row. */
    for(uint64_t cell_y = first_cell_y; cell_y <= last_cell_y; cell_y++)
    {
        uint64_t logical_top_y = cell_y * 2;
        uint64_t logical_bottom_y = logical_top_y + 1;
        uint64_t terminal_y = cell_y + 1;

        bool top_valid = logical_top_y >= first_half_y &&
                         logical_top_y < render_end_half_y;
        bool bottom_valid = logical_bottom_y >= first_half_y &&
                            logical_bottom_y < render_end_half_y;
        bool dirty_run = false;

        if(top_valid)
        {
            source_top_y = renderer->clip_y +
                    (uint32_t)((logical_top_y - first_half_y) / pixel_height);
        }

        if(bottom_valid)
        {
            source_bottom_y = renderer->clip_y +
                    (uint32_t)((logical_bottom_y - first_half_y) / pixel_height);
        }

        /* Render each terminal column. */
        for(uint32_t x = 0; x < renderer->clip_w; x++)
        {
            uint64_t terminal_x =
                    ((uint64_t)renderer->render_x + x) * pixel_width + 1;

            bool top_dirty = false;
            bool bottom_dirty = false;
            bool dirty = false;
            const char *glyph = NULL;

            source_x = renderer->clip_x + x;
            top = NULL;
            bottom = NULL;
            last_top = NULL;
            last_bottom = NULL;

            if(top_valid)
            {
                top = data + source_top_y * stride + source_x * 4;
                last_top = last_data +
                        source_top_y * last_stride + source_x * 4;
                top_dirty = TERMIO__RENDERER_DIRTY(
                        renderer, top, last_top);
            }

            if(bottom_valid)
            {
                bottom = data + source_bottom_y * stride + source_x * 4;
                last_bottom = last_data +
                        source_bottom_y * last_stride + source_x * 4;
                bottom_dirty = TERMIO__RENDERER_DIRTY(
                        renderer, bottom, last_bottom);
            }

            dirty = top_dirty || bottom_dirty;

            if(!dirty)
            {
                dirty_run = false;
                continue;
            }

            if(!dirty_run)
            {
                fprintf(stderr, "\x1b[%llu;%lluH",
                        (unsigned long long)terminal_y,
                        (unsigned long long)terminal_x);
                dirty_run = true;
            }

            if(top_valid)
            {
                foreground = top;
                glyph = "\u2580";
            }
            else
            {
                foreground = bottom;
                glyph = "\u2584";
            }

            if(!fg_valid || memcmp(current_fg, foreground, 3) != 0)
            {
                fprintf(stderr, "\x1b[38;2;%u;%u;%um",
                        (unsigned int)foreground[2],
                        (unsigned int)foreground[1],
                        (unsigned int)foreground[0]);
                memcpy(current_fg, foreground, 3);
                fg_valid = true;
            }

            if(top_valid && bottom_valid)
            {
                if(!bg_valid || bg_default ||
                   memcmp(current_bg, bottom, 3) != 0)
                {
                    fprintf(stderr, "\x1b[48;2;%u;%u;%um",
                            (unsigned int)bottom[2],
                            (unsigned int)bottom[1],
                            (unsigned int)bottom[0]);
                    memcpy(current_bg, bottom, 3);
                    bg_valid = true;
                    bg_default = false;
                }
            }
            else
            {
                if(!bg_default)
                    fputs("\x1b[49m", stderr);

                bg_valid = false;
                bg_default = true;
            }

            for(uint32_t i = 0; i < pixel_width; i++)
                fputs(glyph, stderr);

            /* Cache pixels after their final half-block occurrence. */
            if(top_dirty &&
               (logical_top_y - first_half_y + 1) % pixel_height == 0)
                memcpy(last_top, top, 4);

            if(bottom_dirty &&
               (logical_bottom_y - first_half_y + 1) % pixel_height == 0)
                memcpy(last_bottom, bottom, 4);
        }
    }

    TERMIO__RENDERER_END(renderer);
}

/* ========================================================================= */
/* MARK: Normal renderer                                                     */
/* ========================================================================= */

static termio_error_t termio__renderer_render_normal(
        termio_renderer_t *renderer,
        termio__instance_t *instance)
{
    const uint8_t *data = NULL;
    uint8_t *last_data = NULL;
    size_t stride = 0;
    size_t last_stride = 0;

    uint32_t pixel_width = 0;
    uint32_t pixel_height = 0;

    uint8_t current_bg[3] = {0};
    bool bg_valid = false;

    TERMIO__RENDERER_BEGIN(
            renderer, instance, data, stride, last_data, last_stride);

    pixel_width = instance->config.pixel_width;
    pixel_height = instance->config.pixel_height;

    /* Render each logical row. */
    for(uint32_t y = 0; y < renderer->clip_h; y++)
    {
        uint32_t source_y = renderer->clip_y + y;
        uint64_t terminal_y =
                ((uint64_t)renderer->render_y + y) * pixel_height + 1;

        for(uint32_t py = 0; py < pixel_height; py++)
        {
            bool dirty_run = false;

            /* Render each logical column. */
            for(uint32_t x = 0; x < renderer->clip_w; x++)
            {
                uint32_t source_x = renderer->clip_x + x;
                uint64_t terminal_x =
                        ((uint64_t)renderer->render_x + x) * pixel_width + 1;

                const uint8_t *pixel =
                        data + source_y * stride + source_x * 4;
                uint8_t *last_pixel =
                        last_data + source_y * last_stride + source_x * 4;

                if(!TERMIO__RENDERER_DIRTY(renderer, pixel, last_pixel))
                {
                    dirty_run = false;
                    continue;
                }

                if(!dirty_run)
                {
                    fprintf(stderr, "\x1b[%llu;%lluH",
                            (unsigned long long)terminal_y + py,
                            (unsigned long long)terminal_x);
                    dirty_run = true;
                }

                if(!bg_valid || memcmp(current_bg, pixel, 3) != 0)
                {
                    fprintf(stderr, "\x1b[48;2;%u;%u;%um",
                            (unsigned int)pixel[2],
                            (unsigned int)pixel[1],
                            (unsigned int)pixel[0]);
                    memcpy(current_bg, pixel, 3);
                    bg_valid = true;
                }

                for(uint32_t px = 0; px < pixel_width; px++)
                    fputc(' ', stderr);

                /* Cache after the final physical row. */
                if(py == pixel_height - 1)
                    memcpy(last_pixel, pixel, 4);
            }
        }
    }

    TERMIO__RENDERER_END(renderer);
}

/* ========================================================================= */
/* MARK: ASCII renderer                                                      */
/* ========================================================================= */

static termio_error_t termio__renderer_render_ascii(
        termio_renderer_t *renderer,
        termio__instance_t *instance)
{
    static const char ramp[] = " .:-=+*#%@";

    const uint8_t *data = NULL;
    uint8_t *last_data = NULL;
    size_t stride = 0;
    size_t last_stride = 0;

    uint32_t pixel_width = 0;
    uint32_t pixel_height = 0;

    uint8_t current_fg[3] = {0};
    bool fg_valid = false;

    TERMIO__RENDERER_BEGIN(
            renderer, instance, data, stride, last_data, last_stride);

    pixel_width = instance->config.pixel_width;
    pixel_height = instance->config.pixel_height;

    /* Render each logical row. */
    for(uint32_t y = 0; y < renderer->clip_h; y++)
    {
        uint32_t source_y = renderer->clip_y + y;
        uint64_t terminal_y =
                ((uint64_t)renderer->render_y + y) * pixel_height + 1;

        for(uint32_t py = 0; py < pixel_height; py++)
        {
            bool dirty_run = false;

            /* Render each logical column. */
            for(uint32_t x = 0; x < renderer->clip_w; x++)
            {
                uint32_t source_x = renderer->clip_x + x;
                uint64_t terminal_x =
                        ((uint64_t)renderer->render_x + x) * pixel_width + 1;

                const uint8_t *pixel =
                        data + source_y * stride + source_x * 4;
                uint8_t *last_pixel =
                        last_data + source_y * last_stride + source_x * 4;

                uint32_t red = pixel[2];
                uint32_t green = pixel[1];
                uint32_t blue = pixel[0];
                uint32_t luminance = 0;
                size_t glyph_idx = 0;

                if(!TERMIO__RENDERER_DIRTY(renderer, pixel, last_pixel))
                {
                    dirty_run = false;
                    continue;
                }

                if(!dirty_run)
                {
                    fprintf(stderr, "\x1b[%llu;%lluH",
                            (unsigned long long)terminal_y + py,
                            (unsigned long long)terminal_x);
                    dirty_run = true;
                }

                /* Calculate BT.709 luminance using shifts and additions. */
                luminance = (
                        (red << 8) - (red << 5) - (red << 2) - (red << 1) +
                        (green << 9) + (green << 8) - (green << 5) -
                        (green << 2) +
                        (blue << 6) + (blue << 3) + (blue << 1)) >> 10;

                glyph_idx = (size_t)luminance * (sizeof(ramp) - 2) / 255;

                /* Update foreground color. */
                if(!fg_valid || memcmp(current_fg, pixel, 3) != 0)
                {
                    fprintf(stderr, "\x1b[38;2;%u;%u;%um",
                            (unsigned int)red,
                            (unsigned int)green,
                            (unsigned int)blue);
                    memcpy(current_fg, pixel, 3);
                    fg_valid = true;
                }

                for(uint32_t px = 0; px < pixel_width; px++)
                    fputc(ramp[glyph_idx], stderr);

                /* Cache after the final physical row. */
                if(py == pixel_height - 1)
                    memcpy(last_pixel, pixel, 4);
            }
        }
    }

    TERMIO__RENDERER_END(renderer);
}

/* ========================================================================= */
/* MARK: Braille renderer                                                    */
/* ========================================================================= */

static termio_error_t termio__renderer_render_braille(
        termio_renderer_t *renderer,
        termio__instance_t *instance)
{
    static const uint8_t dot_bits[4][2] = {
        { 0x01, 0x08 },
        { 0x02, 0x10 },
        { 0x04, 0x20 },
        { 0x40, 0x80 }
    };

    const uint8_t *data = NULL;
    uint8_t *last_data = NULL;
    size_t stride = 0;
    size_t last_stride = 0;

    uint32_t pixel_width = 0;
    uint32_t pixel_height = 0;

    uint64_t end_x = 0;
    uint64_t end_y = 0;
    uint64_t first_cell_x = 0;
    uint64_t first_cell_y = 0;
    uint64_t last_cell_x = 0;
    uint64_t last_cell_y = 0;

    uint8_t current_fg[3] = {0};
    bool fg_valid = false;

    TERMIO__RENDERER_BEGIN(
            renderer, instance, data, stride, last_data, last_stride);

    pixel_width = instance->config.pixel_width;
    pixel_height = instance->config.pixel_height;

    /* Calculate destination Braille cell range. */
    end_x = (uint64_t)renderer->render_x + renderer->clip_w;
    end_y = (uint64_t)renderer->render_y + renderer->clip_h;
    first_cell_x = renderer->render_x / 2;
    first_cell_y = renderer->render_y / 4;
    last_cell_x = (end_x - 1) / 2;
    last_cell_y = (end_y - 1) / 4;

    /* Render each Braille row. */
    for(uint64_t cell_y = first_cell_y; cell_y <= last_cell_y; cell_y++)
    {
        for(uint32_t py = 0; py < pixel_height; py++)
        {
            uint64_t terminal_y = cell_y * pixel_height + py + 1;
            bool dirty_run = false;

            /* Render each Braille column. */
            for(uint64_t cell_x = first_cell_x; cell_x <= last_cell_x; cell_x++)
            {
                uint32_t color_sum[3] = {0};
                uint32_t color_count = 0;
                uint8_t color[3] = {0};
                uint8_t mask = 0;
                bool dirty = false;

                /* Sample the 2x4 source pixels. */
                for(uint32_t dy = 0; dy < 4; dy++)
                {
                    uint64_t logical_y = cell_y * 4 + dy;

                    if(logical_y < renderer->render_y || logical_y >= end_y)
                        continue;

                    uint32_t source_y = renderer->clip_y +
                            (uint32_t)(logical_y - renderer->render_y);

                    for(uint32_t dx = 0; dx < 2; dx++)
                    {
                        uint64_t logical_x = cell_x * 2 + dx;

                        if(logical_x < renderer->render_x || logical_x >= end_x)
                            continue;

                        uint32_t source_x = renderer->clip_x +
                                (uint32_t)(logical_x - renderer->render_x);

                        const uint8_t *pixel =
                                data + source_y * stride + source_x * 4;
                        uint8_t *last_pixel =
                                last_data + source_y * last_stride + source_x * 4;

                        uint32_t red = pixel[2];
                        uint32_t green = pixel[1];
                        uint32_t blue = pixel[0];
                        uint32_t luminance = 0;

                        bool pixel_dirty = TERMIO__RENDERER_DIRTY(
                                renderer, pixel, last_pixel);

                        if(pixel_dirty)
                            dirty = true;

                        /* Calculate BT.709 luminance using shifts and additions. */
                        luminance = (
                                (red << 8) - (red << 5) - (red << 2) -
                                (red << 1) +
                                (green << 9) + (green << 8) -
                                (green << 5) - (green << 2) +
                                (blue << 6) + (blue << 3) + (blue << 1)) >> 10;

                        if(luminance >= 128)
                        {
                            mask |= dot_bits[dy][dx];
                            color_sum[0] += red;
                            color_sum[1] += green;
                            color_sum[2] += blue;
                            color_count++;
                        }

                        /* Cache changed pixels after the final physical row. */
                        if(pixel_dirty && py == pixel_height - 1)
                            memcpy(last_pixel, pixel, 4);
                    }
                }

                if(!dirty)
                {
                    dirty_run = false;
                    continue;
                }

                if(!dirty_run)
                {
                    fprintf(stderr, "\x1b[%llu;%lluH",
                            (unsigned long long)terminal_y,
                            (unsigned long long)(cell_x * pixel_width + 1));
                    dirty_run = true;
                }

                /* Update foreground color using active dots. */
                if(color_count)
                {
                    color[0] = (uint8_t)(color_sum[0] / color_count);
                    color[1] = (uint8_t)(color_sum[1] / color_count);
                    color[2] = (uint8_t)(color_sum[2] / color_count);

                    if(!fg_valid || memcmp(current_fg, color, 3) != 0)
                    {
                        fprintf(stderr, "\x1b[38;2;%u;%u;%um",
                                (unsigned int)color[0],
                                (unsigned int)color[1],
                                (unsigned int)color[2]);
                        memcpy(current_fg, color, 3);
                        fg_valid = true;
                    }
                }

                /* Encode U+2800 plus the Braille dot mask. */
                for(uint32_t px = 0; px < pixel_width; px++)
                {
                    fputc(0xE2, stderr);
                    fputc(0xA0 + (mask >> 6), stderr);
                    fputc(0x80 + (mask & 0x3F), stderr);
                }
            }
        }
    }

    TERMIO__RENDERER_END(renderer);
}

#undef TERMIO__RENDERER_BEGIN
#undef TERMIO__RENDERER_DIRTY
#undef TERMIO__RENDERER_END

termio_error_t termio__renderer_set_mode_instance(
        termio__instance_t *instance,
        const termio_render_mode_t render_mode)
{
    if(!instance)
        return TERMIO_ERR_PARAM;

    switch(render_mode)
    {
        case TERMIO_RENDER_MODE_COMPACT:
            instance->renderer_render_fn = termio__renderer_render_compact;
            break;

        case TERMIO_RENDER_MODE_NORMAL:
            instance->renderer_render_fn = termio__renderer_render_normal;
            break;

        case TERMIO_RENDER_MODE_ASCII:
            instance->renderer_render_fn = termio__renderer_render_ascii;
            break;

        case TERMIO_RENDER_MODE_BRAILLE:
            instance->renderer_render_fn = termio__renderer_render_braille;
            break;

        default:
            return TERMIO_ERR_UNHANDLED;
    }
    return TERMIO_ERR_OK;
}


termio_error_t termio__renderer_set_mode(
        const termio_render_mode_t render_mode)
{
    termio__instance_t *instance = termio__get_instance();
    if(!instance)
        return TERMIO_ERR_UNINITIALIZED;

    return termio__renderer_set_mode_instance(instance, render_mode);
}

termio_error_t termio_renderer_resize(
        termio_renderer_t *renderer,
        const void *data,
        const uint32_t width,
        const uint32_t height,
        const size_t bytes_per_row)
{
    termio_error_t ret = TERMIO_ERR_OK;

    if(!renderer || !data || width == 0 || height == 0)
        return TERMIO_ERR_PARAM;

    ret = termio__texture_validate_view(
            renderer->current_frame,
            data,
            width,
            height,
            bytes_per_row);
    if(ret != TERMIO_ERR_OK)
        return ret;

    ret = termio__texture_resize(renderer->last_frame, width, height);
    if(ret != TERMIO_ERR_OK)
        return ret;

    return termio__texture_set_view(
            renderer->current_frame,
            data,
            width,
            height,
            bytes_per_row);
}

termio_error_t termio_renderer_render(
        termio_renderer_t *renderer)
{
    termio__instance_t *instance = termio__get_instance();
    if(!instance)
        return TERMIO_ERR_UNINITIALIZED;
    return instance->renderer_render_fn(renderer, instance);
}

void termio_renderer_destroy(
        termio_renderer_t **renderer)
{
    if(!renderer || !*renderer)
        return;

    termio__texture_destroy(&(*renderer)->current_frame);
    termio__texture_destroy(&(*renderer)->last_frame);
    termio__free(*renderer);
    *renderer = NULL;
}
