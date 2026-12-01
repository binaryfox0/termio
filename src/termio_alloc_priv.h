#ifndef TERMIO_ALLOC_PRIV_H
#define TERMIO_ALLOC_PRIV_H

#include <stddef.h>

void *termio__malloc(
        const size_t size);

void *termio__calloc(
        const size_t nmemb, 
        const size_t size);

void *termio__realloc(
        void *ptr,
        const size_t size);

void termio__free(
        void *ptr);

#endif /* TERMIO_ALLOC_PRIV_H */
