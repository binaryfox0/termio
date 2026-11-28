#ifndef TERMIO_INIT_PRIV_H
#define TERMIO_INIT_PRIV_H

#include "termio_event_priv.h"

typedef struct
{
    int dummy;
} termio__instance_t;

termio__instance_t *termio__get_instance(void);

#endif /* TERMIO_INIT_PRIV_H */