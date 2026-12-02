
#include <termio/termio.h>

#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>

#include "common.h"

#define CURSOR_WIDTH  7
#define CURSOR_HEIGHT 10

#define CURSOR_BLACK 0
#define CURSOR_GRAY  128
#define CURSOR_WHITE 255

static const char cursor_shape[CURSOR_HEIGHT][CURSOR_WIDTH + 1] = {
    "BBG....",
    "BWBG...",
    "BWWBG..",
    "BWWWBG.",
    "BWWWWBG",
    "BWWWW.B",
    "BWWWBBB",
    "B.BWWBG",
    "BBB.WB.",
    "..GBBG."
};

static uint8_t cursor__get_color(const char pixel)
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

            /* Borders. */
            if(y < 3)
                value = 192;
            else if(height - y <= 3)
                value = 160;
            else if(x < 3)
                value = 128;
            else if(width - x <= 3)
                value = 176;

            /* Corner markers. */
            if(x < 8 && y < 8)
                value = 220;
            else if(width - x <= 8 && y < 8)
                value = 208;
            else if(x < 8 && height - y <= 8)
                value = 200;
            else if(width - x <= 8 && height - y <= 8)
                value = 184;

            /* Center cross. */
            if(x == width / 2 || y == height / 2)
                value = 224;

            /* Fine grid. */
            if((x % 16U == 0U || y % 16U == 0U) &&
                    x >= 8 && y >= 8 &&
                    width - x > 8 && height - y > 8)
                value = 200;

            frame[(size_t)y * width + x] = value;
        }
    }
}

static void cursor__restore(
        uint8_t *frame,
        const uint32_t width,
        const uint32_t height,
        const uint32_t cursor_x,
        const uint32_t cursor_y,
        const uint8_t *background)
{
    size_t index = 0;
    uint32_t x = 0;
    uint32_t y = 0;

    for(y = 0; y < CURSOR_HEIGHT; y++)
    {
        if(cursor_y >= height || y >= height - cursor_y)
            continue;

        for(x = 0; x < CURSOR_WIDTH; x++)
        {
            if(cursor_shape[y][x] == '.')
                continue;

            if(cursor_x >= width || x >= width - cursor_x)
                continue;

            index = (size_t)(cursor_y + y) * width + cursor_x + x;
            frame[index] = background[(size_t)y * CURSOR_WIDTH + x];
        }
    }
}

static void cursor__draw(
        uint8_t *frame,
        const uint32_t width,
        const uint32_t height,
        const uint32_t cursor_x,
        const uint32_t cursor_y,
        uint8_t *background)
{
    char pixel = '\0';
    uint8_t *pixel_ptr = NULL;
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
            pixel = cursor_shape[y][x];

            if(pixel == '.')
                continue;

            if(cursor_x >= width || x >= width - cursor_x)
                continue;

            index = (size_t)(cursor_y + y) * width + cursor_x + x;
            background_index = (size_t)y * CURSOR_WIDTH + x;

            pixel_ptr = &frame[index];

            /* Preserve the original framebuffer pixel. */
            background[background_index] = *pixel_ptr;

            /* Draw the cursor. */
            *pixel_ptr = cursor__get_color(pixel);
        }
    }
}

static void cursor__move(
        uint8_t *frame,
        const uint32_t width,
        const uint32_t height,
        uint32_t *cursor_x,
        uint32_t *cursor_y,
        uint8_t *background,
        const int32_t dx,
        const int32_t dy)
{
    uint32_t next_x = *cursor_x;
    uint32_t next_y = *cursor_y;

    if(dx < 0 && next_x > 0)
        next_x--;
    else if(dx > 0 && next_x < width - 1)
        next_x++;

    if(dy < 0 && next_y > 0)
        next_y--;
    else if(dy > 0 && next_y < height - 1)
        next_y++;

    if(next_x == *cursor_x && next_y == *cursor_y)
        return;

    /* Restore the previous cursor. */
    cursor__restore(
            frame, width, height,
            *cursor_x, *cursor_y,
            background);

    *cursor_x = next_x;
    *cursor_y = next_y;

    /* Draw at the new position. */
    cursor__draw(
            frame, width, height,
            *cursor_x, *cursor_y,
            background);
}

int main(int argc, char **argv)
{
    common_args_t args = {0};
    termio_error_t err = TERMIO_ERR_OK;
    termio_renderer_t *renderer = NULL;
    termio_event_t event = {0};

    uint32_t width = 0;
    uint32_t height = 0;

    uint32_t cursor_x = 0;
    uint32_t cursor_y = 0;

    size_t frame_size = 0;

    uint8_t *frame = NULL;
    uint8_t cursor_background[CURSOR_WIDTH * CURSOR_HEIGHT] = {0};

    bool running = true;
    int result = 1;

    if(!common_args_parse(argc, argv, NULL, 0, &args))
        return 1;

    err = termio_init(NULL);
    if(err != TERMIO_ERR_OK)
        goto cleanup;

    common_args_pre_apply(&args);

    err = termio_get_fit_size(&width, &height);
    if(err != TERMIO_ERR_OK || !width || !height)
        goto cleanup;

    if((size_t)width > SIZE_MAX / height)
        goto cleanup;

    frame_size = (size_t)width * height;
    frame = calloc(frame_size, sizeof(*frame));
    if(!frame)
        goto cleanup;

    make_test_texture(frame, width, height);

    /* Initialize cursor at the center. */
    cursor_x = width / 2;
    cursor_y = height / 2;

    cursor__draw(
            frame, width, height,
            cursor_x, cursor_y,
            cursor_background);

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

                    if(dx || dy)
                    {
                        cursor__move(
                                frame,
                                width,
                                height,
                                &cursor_x,
                                &cursor_y,
                                cursor_background,
                                dx,
                                dy);
                    }
                    break;
                }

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
