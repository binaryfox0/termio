#ifndef TERMIO_TERMINAL_PRIV_H
#define TERMIO_TERMINAL_PRIV_H

#include <stdint.h>
#include <termio/termio_error.h>

termio_error_t termio__terminal_to_logical_pixel(
        uint32_t x,
        uint32_t y,
        uint32_t *out_x,
        uint32_t *out_y);

#endif /* TERMIO_TERMINAL_PRIV_H */