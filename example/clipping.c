#include <termio/termio.h>

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

static void set_pixel(
        uint8_t *frame,
        const uint32_t width,
        const uint32_t x,
        const uint32_t y,
        const uint8_t r,
        const uint8_t g,
        const uint8_t b)
{
    uint8_t *pixel = frame + ((size_t)y * width + x) * 4;

    pixel[0] = b;
    pixel[1] = g;
    pixel[2] = r;
    pixel[3] = 255;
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
            uint8_t r = 24;
            uint8_t g = 24;
            uint8_t b = 24;

            /* Alternating grid blocks. */
            if(((x / 8) + (y / 8)) & 1U)
            {
                r = 48;
                g = 48;
                b = 48;
            }

            /* Colored borders. */
            if(y < 3)
            {
                r = 255;
                g = 32;
                b = 32;
            }
            else if(y >= height - 3)
            {
                r = 32;
                g = 255;
                b = 32;
            }
            else if(x < 3)
            {
                r = 32;
                g = 96;
                b = 255;
            }
            else if(x >= width - 3)
            {
                r = 255;
                g = 220;
                b = 32;
            }

            /* Distinct corner markers. */
            if(x < 8 && y < 8)
            {
                r = 255; g = 255; b = 255;
            }
            else if(x >= width - 8 && y < 8)
            {
                r = 255; g = 0; b = 255;
            }
            else if(x < 8 && y >= height - 8)
            {
                r = 0; g = 255; b = 255;
            }
            else if(x >= width - 8 && y >= height - 8)
            {
                r = 255; g = 128; b = 0;
            }

            /* Center cross. */
            if(x == width / 2 || y == height / 2)
            {
                r = 255;
                g = 255;
                b = 255;
            }

            /* Fine grid for off-by-one testing. */
            if((x % 16U == 0U || y % 16U == 0U) &&
               x >= 8 && y >= 8 && x + 8 < width && y + 8 < height)
            {
                r = 255;
                g = 255;
                b = 255;
            }

            set_pixel(frame, width, x, y, r, g, b);
        }
    }
}

int main(void)
{
    termio_error_t err = TERMIO_ERR_OK;
    termio_config_t config = {0};
    termio_renderer_t *renderer = NULL;
    termio_event_t event = {0};
    uint32_t width = 0;
    uint32_t height = 0;
    uint8_t *frame = NULL;
    int32_t x = 0;
    int32_t y = 0;
    bool running = true;
    bool initialized = false;
    int result = 1;

    err = termio_config_init(&config);
    if(err != TERMIO_ERR_OK)
        goto cleanup;

    config.render_mode = TERMIO_RENDER_MODE_NORMAL;
    config.pixel_width = 2;
    config.pixel_height = 1;
    config.mouse_enabled = false;

    err = termio_init(&config);
    if(err != TERMIO_ERR_OK)
        goto cleanup;
    initialized = true;

    err = termio_get_fit_size(&width, &height);
    if(err != TERMIO_ERR_OK || width < 16 || height < 16)
        goto cleanup;

    frame = calloc((size_t)width * height, 4);
    if(!frame)
        goto cleanup;

    make_test_texture(frame, width, height);

    err = termio_renderer_create(
            &renderer,
            frame,
            width,
            height,
            (size_t)width * 4,
            TERMIO_PIXEL_FORMAT_BGRA32);
    if(err != TERMIO_ERR_OK)
        goto cleanup;

    fputs("\x1b[2J\x1b[H\x1b]0;clipping | WASD move | ESC quit\x07", stderr);

    err = termio_renderer_render(renderer);
    if(err != TERMIO_ERR_OK)
        goto cleanup;

    result = 0;

    while(running)
    {
        err = termio_event_poll(&event);
        if(err != TERMIO_ERR_OK)
            continue;

        if(event.type == TERMIO_EVENT_QUIT)
            break;

        if(event.type == TERMIO_EVENT_RESIZE)
        {
            err = termio_renderer_set_position(renderer, x, y);
            if(err != TERMIO_ERR_OK)
                goto cleanup;

            err = termio_renderer_render(renderer);
            if(err != TERMIO_ERR_OK)
                goto cleanup;

            continue;
        }

        if(event.type != TERMIO_EVENT_KEY)
            continue;

        switch(event.key.key)
        {
            case TERMIO_KEY_W: y--; break;
            case TERMIO_KEY_A: x--; break;
            case TERMIO_KEY_S: y++; break;
            case TERMIO_KEY_D: x++; break;
            case TERMIO_KEY_ESCAPE:
                running = false;
                break;
            default:
                break;
        }

        if(!running)
            break;

        err = termio_renderer_set_position(renderer, x, y);
        if(err != TERMIO_ERR_OK)
            goto cleanup;

        fprintf(stderr,
                "\x1b]0;clipping | WASD move | ESC quit | pos=(%d,%d)\x07",
                x, y);

        err = termio_renderer_render(renderer);
        if(err != TERMIO_ERR_OK)
            goto cleanup;
    }

cleanup:
    termio_renderer_destroy(&renderer);
    free(frame);

    if(initialized)
        termio_quit();

    fputs("\x1b[0m\x1b]0;\x1b[?25h\n", stderr);
    return result;
}
