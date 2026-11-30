#ifndef TERMIO_TERMINAL_H
#define TERMIO_TERMINAL_H

#include <stdint.h>
#include <termio/termio_error.h>

termio_error_t termio_get_terminal_size(
        uint32_t *out_width,
        uint32_t *out_height);

termio_error_t termio_get_fit_size(
        uint32_t *out_width,
        uint32_t *out_height);

void termio_clear_terminal(void);

#endif /* TERMIO_TERMINAL_H */
