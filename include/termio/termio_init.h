#ifndef TERMIO_INIT_H
#define TERMIO_INIT_H

#include <termio/termio_error.h>

typedef struct termio_config termio_config_t;

typedef enum termio_init_flag
{
    TERMIO_INIT_NONE = 0,
    TERMIO_INIT_MOUSE = 1 << 0
} termio_init_flag_t;

termio_error_t termio_init(
        const termio_init_flag_t flags,
        const termio_config_t *config);
void termio_quit(void);

#endif /* TERMIO_ENV_H */
