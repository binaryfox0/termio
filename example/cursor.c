
#include <termio/termio.h>

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

#include "common.h"

#define CURSOR_WIDTH  7
#define CURSOR_HEIGHT 10

#define CURSOR_BLACK 0
#define CURSOR_GRAY  128
#define CURSOR_WHITE 255

typedef struct cursor_state
{
    uint32_t x;
    uint32_t y;
    uint32_t drawn_x;
    uint32_t drawn_y;
    uint8_t background[CURSOR_WIDTH * CURSOR_HEIGHT];
} cursor_state_t;

static const char cursor_shape[CURSOR_HEIGHT][CURSOR_WIDTH + 1] = {
    "BBG....",
    "BWBG...",
    "BWWBG..",
    "BWWWBG.",
    "BWWWWBG",
    "BWWWWGB",
    "BWWWBBB",
    "BGBWWBG",
    "BBBGWB.",
    "..GBBG."
};

static uint8_t cursor_get_color(const char pixel)
{
    switch(pixel)
    {
        case 'B': return CURSOR_BLACK;
        case 'G': return CURSOR_GRAY;
        case 'W': return CURSOR_WHITE;
        default:  return 0;
    }
}

static void make_test_texture(
        uint8_t *frame,
        const uint32_t width,
        const uint32_t height)
{
    uint32_t x = 0;
    uint32_t y = 0;

    for(y = 0; y < height; y++)
    {
        for(x = 0; x < width; x++)
        {
            uint8_t value = 24;

            if(((x / 8) + (y / 8)) & 1U)
                value = 48;

            if(y < 3)
                value = 192;
            else if(height - y <= 3)
                value = 160;
            else if(x < 3)
                value = 128;
            else if(width - x <= 3)
                value = 176;

            if(x < 8 && y < 8)
                value = 220;
            else if(width - x <= 8 && y < 8)
                value = 208;
            else if(x < 8 && height - y <= 8)
                value = 200;
            else if(width - x <= 8 && height - y <= 8)
                value = 184;

            if(x == width / 2 || y == height / 2)
                value = 224;

            if((x % 16U == 0U || y % 16U == 0U) &&
                    x >= 8 && y >= 8 &&
                    width - x > 8 && height - y > 8)
                value = 200;

            frame[(size_t)y * width + x] = value;
        }
    }
}

static void cursor_restore(
        uint8_t *frame,
        const uint32_t width,
        const uint32_t height,
        const uint32_t cursor_x,
        const uint32_t cursor_y,
        const uint8_t *background)
{
    uint32_t x = 0;
    uint32_t y = 0;

    for(y = 0; y < CURSOR_HEIGHT; y++)
    {
        if(cursor_y >= height || y >= height - cursor_y)
            continue;

        for(x = 0; x < CURSOR_WIDTH; x++)
        {
            if(cursor_shape[y][x] == '.' ||
                    cursor_x >= width || x >= width - cursor_x)
                continue;

            frame[(size_t)(cursor_y + y) * width + cursor_x + x] =
                background[(size_t)y * CURSOR_WIDTH + x];
        }
    }
}

static void cursor_draw(
        uint8_t *frame,
        const uint32_t width,
        const uint32_t height,
        const uint32_t cursor_x,
        const uint32_t cursor_y,
        uint8_t *background)
{
    uint32_t x = 0;
    uint32_t y = 0;
    size_t index = 0;
    size_t background_index = 0;

    for(y = 0; y < CURSOR_HEIGHT; y++)
    {
        if(cursor_y >= height || y >= height - cursor_y)
            continue;

        for(x = 0; x < CURSOR_WIDTH; x++)
        {
            char pixel = cursor_shape[y][x];

            if(pixel == '.' || cursor_x >= width ||
                    x >= width - cursor_x)
                continue;

            index = (size_t)(cursor_y + y) * width + cursor_x + x;
            background_index = (size_t)y * CURSOR_WIDTH + x;

            background[background_index] = frame[index];
            frame[index] = cursor_get_color(pixel);
        }
    }
}

static void cursor_update_frame(
        uint8_t *frame,
        const uint32_t width,
        const uint32_t height,
        cursor_state_t *cursor)
{
    if(cursor->x == cursor->drawn_x &&
            cursor->y == cursor->drawn_y)
        return;

    cursor_restore(
            frame, width, height,
            cursor->drawn_x, cursor->drawn_y,
            cursor->background);

    cursor_draw(
            frame, width, height,
            cursor->x, cursor->y,
            cursor->background);

    cursor->drawn_x = cursor->x;
    cursor->drawn_y = cursor->y;
}

static bool cursor_move(
        cursor_state_t *cursor,
        const uint32_t width,
        const uint32_t height,
        const int32_t dx,
        const int32_t dy)
{
    uint32_t next_x = cursor->x;
    uint32_t next_y = cursor->y;

    if(dx < 0 && next_x > 0)
        next_x--;
    else if(dx > 0 && next_x < width - 1)
        next_x++;

    if(dy < 0 && next_y > 0)
        next_y--;
    else if(dy > 0 && next_y < height - 1)
        next_y++;

    if(next_x == cursor->x && next_y == cursor->y)
        return false;

    cursor->x = next_x;
    cursor->y = next_y;
    return true;
}

static void cursor_set_position(
        cursor_state_t *cursor,
        const uint32_t width,
        const uint32_t height,
        const float x,
        const float y)
{
    if(!(x > 0.0f))
        cursor->x = 0;
    else if(x >= (float)width)
        cursor->x = width - 1;
    else
        cursor->x = (uint32_t)x;

    if(!(y > 0.0f))
        cursor->y = 0;
    else if(y >= (float)height)
        cursor->y = height - 1;
    else
        cursor->y = (uint32_t)y;
}

static termio_error_t cursor_push_motion(
        const cursor_state_t *cursor,
        const termio_mod_t modifiers)
{
    termio_event_t event = {0};

    event.type = TERMIO_EVENT_MOUSE_MOTION;
    event.motion.x = (float)cursor->x;
    event.motion.y = (float)cursor->y;
    event.motion.button = TERMIO_MOUSE_BUTTON_NONE;
    event.motion.modifiers = modifiers;

    return termio_push_event(&event);
}

int main(int argc, char **argv)
{
    common_args_t args = {0};
    termio_error_t err = TERMIO_ERR_OK;
    termio_renderer_t *renderer = NULL;
    termio_event_t event = {0};
    cursor_state_t cursor = {0};

    uint32_t width = 0;
    uint32_t height = 0;
    size_t frame_size = 0;

    uint8_t *frame = NULL;

    bool running = true;
    int result = 1;

    if(!common_args_parse(argc, argv, NULL, 0, &args))
        return 1;

    err = termio_init(NULL);
    if(err != TERMIO_ERR_OK)
        goto cleanup;

    
    common_args_pre_apply(&args);

    termio_set_mouse_enabled(true);
    err = termio_get_fit_size(&width, &height);
    if(err != TERMIO_ERR_OK || !width || !height)
        goto cleanup;

    if((size_t)width > SIZE_MAX / height)
        goto cleanup;

    frame_size = (size_t)width * height;
    frame = malloc(frame_size);
    if(!frame)
        goto cleanup;

    make_test_texture(frame, width, height);

    cursor.x = width / 2;
    cursor.y = height / 2;
    cursor.drawn_x = cursor.x;
    cursor.drawn_y = cursor.y;

    cursor_draw(
            frame, width, height,
            cursor.x, cursor.y,
            cursor.background);

    err = termio_renderer_create(
            &renderer,
            frame,
            width,
            height,
            width,
            TERMIO_PIXEL_FORMAT_GRAY8);
    if(err != TERMIO_ERR_OK)
        goto cleanup;

    common_args_post_apply(&args, renderer);

    result = 0;

    while(running)
    {
        while(termio_event_poll(&event) == TERMIO_ERR_OK)
        {
            switch(event.type)
            {
                case TERMIO_EVENT_QUIT:
                    running = false;
                    break;

                case TERMIO_EVENT_KEY:
                {
                    int32_t dx = 0;
                    int32_t dy = 0;

                    switch(event.key.key)
                    {
                        case TERMIO_KEY_UP:
                        case TERMIO_KEY_W:
                            dy = -1;
                            break;

                        case TERMIO_KEY_LEFT:
                        case TERMIO_KEY_A:
                            dx = -1;
                            break;

                        case TERMIO_KEY_DOWN:
                        case TERMIO_KEY_S:
                            dy = 1;
                            break;

                        case TERMIO_KEY_RIGHT:
                        case TERMIO_KEY_D:
                            dx = 1;
                            break;

                        case TERMIO_KEY_ESCAPE:
                            running = false;
                            break;

                        default:
                            break;
                    }

                    if((dx || dy) && cursor_move(
                            &cursor, width, height, dx, dy))
                    {
                        err = cursor_push_motion(
                                &cursor, event.key.modifiers);
                        if(err != TERMIO_ERR_OK)
                            goto cleanup;
                    }
                    break;
                }

                case TERMIO_EVENT_MOUSE_MOTION:
                    cursor_set_position(
                            &cursor, width, height,
                            event.motion.x, event.motion.y);
                    cursor_update_frame(
                            frame, width, height, &cursor);
                    break;

                case TERMIO_EVENT_MOUSE_BUTTON:
                    cursor_set_position(
                            &cursor, width, height,
                            event.button.x, event.button.y);
                    cursor_update_frame(
                            frame, width, height, &cursor);
                    break;

                case TERMIO_EVENT_RESIZE:
                    termio_clear_terminal();

                    err = termio_renderer_invalidate(renderer);
                    if(err != TERMIO_ERR_OK)
                        goto cleanup;
                    break;

                default:
                    break;
            }
        }

        err = termio_renderer_render(renderer);
        if(err != TERMIO_ERR_OK)
            goto cleanup;
    }

cleanup:
    termio_renderer_destroy(&renderer);
    free(frame);
    termio_quit();

    return result;
}
