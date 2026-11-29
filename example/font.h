#ifndef FONT_H
#define FONT_H

#define FONT_WIDTH  4
#define FONT_HEIGHT 6

typedef struct fm2d_ctx fm2d_ctx;

void font_render_text(
        fm2d_ctx *ctx,
        const float x,
        const float y,
        const char *text);

#endif /* FONT_H */
