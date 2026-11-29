#ifndef TERMIO_INIT_H
#define TERMIO_INIT_H

#include <termio/termio_config.h>

termio_error_t termio_init(
        const termio_config_t *config);
void termio_quit(void);

#endif /* TERMIO_INIT_H */
