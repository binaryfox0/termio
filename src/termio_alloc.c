#include "termio_alloc_priv.h"

#include <stdlib.h>
#include <string.h>

void *termio__malloc(
        const size_t size)
{
    return malloc(size);
}

void *termio__calloc(
        const size_t nmemb, 
        const size_t size)
{
    size_t realsize = 0;
    void *ptr = NULL;

    realsize = nmemb * size;
    if(realsize == 0)
        return NULL;

    ptr = malloc(realsize);
    if(!ptr)
        return NULL;

    memset(ptr, 0, realsize);
    return ptr;
}

void *termio__realloc(
        void *ptr,
        const size_t size)
{
    if(size == 0)
        return NULL;
    return realloc(ptr, size);
}

void termio__free(
        void *ptr)
{
    free(ptr);
}
