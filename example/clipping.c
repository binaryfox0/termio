
#include <termio/termio.h>

#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include "common.h"

static void set_pixel(
        uint8_t *frame,
        const uint32_t width,
        const uint32_t x,
        const uint32_t y,
        const uint8_t r,
        const uint8_t g,
        const uint8_t b)
{
    uint8_t *pixel = frame + ((size_t)y * width + x) * 3;

    pixel[0] = r;
    pixel[1] = g;
    pixel[2] = b;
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

            if(((x / 8) + (y / 8)) & 1U)
            {
                r = 48;
                g = 48;
                b = 48;
            }

            /* Borders. */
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

            /* Corner markers. */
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

            /* Fine grid. */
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

int main(int argc, char **argv)
{
    common_args_t args = {0};
    termio_error_t err = TERMIO_ERR_OK;
    termio_renderer_t *renderer = NULL;
    termio_event_t event = {0};
    uint32_t width = 0;
    uint32_t height = 0;
    uint8_t *frame = NULL;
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

    frame = calloc((size_t)width * height, 3);
    if(!frame)
        goto cleanup;

    make_test_texture(frame, width, height);

    err = termio_renderer_create(
            &renderer,
            frame,
            width,
            height,
            (size_t)width * 3,
            TERMIO_PIXEL_FORMAT_RGB24);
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
                    bool unhandled = false;
                    int32_t x = 0;
                    int32_t y = 0; 

                    err = termio_renderer_get_position(renderer, &x, &y);
                    if(err != TERMIO_ERR_OK)
                        goto cleanup;
                    
                    switch(event.key.key)
                    {
                        case TERMIO_KEY_UP:
                        case TERMIO_KEY_W: y--; break;
                        case TERMIO_KEY_LEFT:
                        case TERMIO_KEY_A: x--; break;
                        case TERMIO_KEY_DOWN:
                        case TERMIO_KEY_S: y++; break;
                        case TERMIO_KEY_RIGHT:
                        case TERMIO_KEY_D: x++; break;
                        case TERMIO_KEY_ESCAPE:
                            running = false;
                            break;
                        default:
                            unhandled = true;
                            break;
                    }
                    if(unhandled)
                        break;

                    termio_clear_terminal();
                    err = termio_renderer_set_position(renderer, x, y);
                    if(err != TERMIO_ERR_OK)
                        goto cleanup;
                    break;
                }

                case TERMIO_EVENT_RESIZE:
                    termio_clear_terminal();
                    termio_renderer_invalidate(renderer);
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
