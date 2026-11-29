#include "font.h"

#include <stdint.h>
#include <stddef.h>
#include <fatmap/fatmap.h>

#include "font_data.h"

void font_render_text(
        fm2d_ctx *ctx,
        const float x,
        const float y,
        const char *text)
{
    const unsigned char *ch = NULL;
    const uint8_t *glyph = NULL;
    float cursor_x = x;
    float cursor_y = y;
    uint32_t row = 0;
    uint32_t col = 0;

    if(!ctx || !text || !*text)
        return;

    fm2d_begin_path(ctx);
    for(ch = (const unsigned char *)text; *ch; ch++)
    {
        if(*ch == '\n')
        {
            cursor_x = x;
            cursor_y += FONT_HEIGHT;
            continue;
        }

        if(*ch == '\r')
            continue;

        glyph = font[*ch];
        for(row = 0; row < FONT_HEIGHT; row++)
        {
            for(col = 0; col < FONT_WIDTH; col++)
            {
                if(glyph[row] & (1U << col))
                {
                    fm2d_rect(ctx,
                            cursor_x + (float)col,
                            cursor_y + (float)row,
                            1.0f,
                            1.0f);
                }
            }
        }

        cursor_x += FONT_WIDTH;
    }

    fm2d_fill(ctx, FM_FILL_NONZERO);
}