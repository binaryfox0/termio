#ifndef TERMIO_INIT_PRIV_H
#define TERMIO_INIT_PRIV_H

#include <termio/termio_config.h>
#include <termio/termio_init.h>

typedef struct
{
    termio_init_flag_t flags;
    termio_config_t config;
} termio__instance_t;

termio__instance_t *termio__get_instance(void);

#endif /* TERMIO_INIT_PRIV_H */
