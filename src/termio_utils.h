#ifndef TERMIO_UTILS_H
#define TERMIO_UTILS_H

#define TERMIO__ENUM_IN_RANGE(name, value) \
    ((value) >= 0 && (value) < TERMIO_##name##_COUNT)

#define TERMIO__MIN(a, b) ((a) < (b) ? (a) : (b))
#define TERMIO__MAX(a, b) ((a) > (b) ? (a) : (b))

#endif /* TERMIO_UTILS_H */
