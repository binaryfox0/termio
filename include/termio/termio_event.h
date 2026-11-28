#ifndef TERMIO_EVENT_H
#define TERMIO_EVENT_H

#include <termio/termio_error.h>

typedef enum termio_key
{
    TERMIO_KEY_UNKNOWN = -1,

    /* Printable keys */
    TERMIO_KEY_SPACE = 32,
    TERMIO_KEY_APOSTROPHE = 39,
    TERMIO_KEY_COMMA = 44,
    TERMIO_KEY_MINUS = 45,
    TERMIO_KEY_PERIOD = 46,
    TERMIO_KEY_SLASH = 47,

    TERMIO_KEY_0 = 48,
    TERMIO_KEY_1 = 49,
    TERMIO_KEY_2 = 50,
    TERMIO_KEY_3 = 51,
    TERMIO_KEY_4 = 52,
    TERMIO_KEY_5 = 53,
    TERMIO_KEY_6 = 54,
    TERMIO_KEY_7 = 55,
    TERMIO_KEY_8 = 56,
    TERMIO_KEY_9 = 57,

    TERMIO_KEY_SEMICOLON = 59,
    TERMIO_KEY_EQUAL = 61,

    TERMIO_KEY_A = 65,
    TERMIO_KEY_B = 66,
    TERMIO_KEY_C = 67,
    TERMIO_KEY_D = 68,
    TERMIO_KEY_E = 69,
    TERMIO_KEY_F = 70,
    TERMIO_KEY_G = 71,
    TERMIO_KEY_H = 72,
    TERMIO_KEY_I = 73,
    TERMIO_KEY_J = 74,
    TERMIO_KEY_K = 75,
    TERMIO_KEY_L = 76,
    TERMIO_KEY_M = 77,
    TERMIO_KEY_N = 78,
    TERMIO_KEY_O = 79,
    TERMIO_KEY_P = 80,
    TERMIO_KEY_Q = 81,
    TERMIO_KEY_R = 82,
    TERMIO_KEY_S = 83,
    TERMIO_KEY_T = 84,
    TERMIO_KEY_U = 85,
    TERMIO_KEY_V = 86,
    TERMIO_KEY_W = 87,
    TERMIO_KEY_X = 88,
    TERMIO_KEY_Y = 89,
    TERMIO_KEY_Z = 90,

    TERMIO_KEY_LEFT_BRACKET = 91,
    TERMIO_KEY_BACKSLASH = 92,
    TERMIO_KEY_RIGHT_BRACKET = 93,
    TERMIO_KEY_GRAVE_ACCENT = 96,

    /* Special keys */
    TERMIO_KEY_ESCAPE,
    TERMIO_KEY_ENTER,
    TERMIO_KEY_TAB,
    TERMIO_KEY_BACKSPACE,
    TERMIO_KEY_INSERT,
    TERMIO_KEY_DELETE,
    TERMIO_KEY_RIGHT,
    TERMIO_KEY_LEFT,
    TERMIO_KEY_DOWN,
    TERMIO_KEY_UP,
    TERMIO_KEY_PAGE_UP,
    TERMIO_KEY_PAGE_DOWN,
    TERMIO_KEY_HOME,
    TERMIO_KEY_END,

    /* Function keys */
    TERMIO_KEY_F1,
    TERMIO_KEY_F2,
    TERMIO_KEY_F3,
    TERMIO_KEY_F4,
    TERMIO_KEY_F5,
    TERMIO_KEY_F6,
    TERMIO_KEY_F7,
    TERMIO_KEY_F8,
    TERMIO_KEY_F9,
    TERMIO_KEY_F10,
    TERMIO_KEY_F11,
    TERMIO_KEY_F12,

    TERMIO_KEY_COUNT
} termio_key_t;

typedef enum termio_event_type
{
    TERMIO_EVENT_NONE = 0,

    TERMIO_EVENT_KEY,
    TERMIO_EVENT_QUIT
} termio_event_type_t;

typedef struct termio_event
{
    termio_event_type_t type;
    union
    {
        struct
        {
            termio_key_t key;
        } key;
    };
} termio_event_t;

termio_error_t termio_event_poll(
        termio_event_t *out_event);

#endif /* TERMIO_EVENT_H */