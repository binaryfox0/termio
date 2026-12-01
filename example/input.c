
#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdarg.h>
#include <time.h>
#include <errno.h>

#include <unistd.h>
#include <sys/ioctl.h>

#include <termio/termio.h>

#define INPUT_LAB_LOG_COUNT 12
#define INPUT_LAB_LOG_SIZE  112
#define INPUT_LAB_FRAME_NS  16000000L

typedef struct input_lab
{
    char last_key[24];
    char key_modifiers[32];
    char last_button[24];
    char button_action[16];
    char mouse_modifiers[32];

    float mouse_x;
    float mouse_y;

    bool mouse_buttons[TERMIO_MOUSE_BUTTON_COUNT];

    uint64_t key_events;
    uint64_t mouse_motion_events;
    uint64_t mouse_button_events;

    char log[INPUT_LAB_LOG_COUNT][INPUT_LAB_LOG_SIZE];
    size_t log_next;
    size_t log_count;

    struct timespec start_time;
} input_lab_t;

static void input_lab_append(
        char *out,
        size_t size,
        const char *value)
{
    size_t length = strlen(out);

    if(length < size)
        snprintf(out + length, size - length,
                "%s%s", length ? "+" : "", value);
}

static void input_lab_format_modifiers(
        char *out,
        size_t size,
        termio_mod_t modifiers)
{
    out[0] = '\0';

    if(modifiers & TERMIO_MOD_SHIFT)
        input_lab_append(out, size, "SHIFT");

    if(modifiers & TERMIO_MOD_CTRL)
        input_lab_append(out, size, "CTRL");

    if(modifiers & TERMIO_MOD_ALT)
        input_lab_append(out, size, "ALT");

    if(modifiers & TERMIO_MOD_SUPER)
        input_lab_append(out, size, "SUPER");

    if(!out[0])
        snprintf(out, size, "NONE");
}

static void input_lab_format_key(
        char *out,
        size_t size,
        termio_key_t key)
{
    if(key >= TERMIO_KEY_SPACE && key <= TERMIO_KEY_GRAVE_ACCENT)
    {
        if(key == TERMIO_KEY_SPACE)
            snprintf(out, size, "SPACE");
        else
            snprintf(out, size, "%c", (int)key);

        return;
    }

    switch(key)
    {
        case TERMIO_KEY_ESCAPE:     snprintf(out, size, "ESC"); break;
        case TERMIO_KEY_ENTER:      snprintf(out, size, "ENTER"); break;
        case TERMIO_KEY_TAB:        snprintf(out, size, "TAB"); break;
        case TERMIO_KEY_BACKSPACE:  snprintf(out, size, "BACKSPACE"); break;
        case TERMIO_KEY_INSERT:     snprintf(out, size, "INSERT"); break;
        case TERMIO_KEY_DELETE:     snprintf(out, size, "DELETE"); break;
        case TERMIO_KEY_RIGHT:      snprintf(out, size, "RIGHT"); break;
        case TERMIO_KEY_LEFT:       snprintf(out, size, "LEFT"); break;
        case TERMIO_KEY_DOWN:       snprintf(out, size, "DOWN"); break;
        case TERMIO_KEY_UP:         snprintf(out, size, "UP"); break;
        case TERMIO_KEY_PAGE_UP:    snprintf(out, size, "PAGE_UP"); break;
        case TERMIO_KEY_PAGE_DOWN:  snprintf(out, size, "PAGE_DOWN"); break;
        case TERMIO_KEY_HOME:       snprintf(out, size, "HOME"); break;
        case TERMIO_KEY_END:        snprintf(out, size, "END"); break;
        case TERMIO_KEY_F1:         snprintf(out, size, "F1"); break;
        case TERMIO_KEY_F2:         snprintf(out, size, "F2"); break;
        case TERMIO_KEY_F3:         snprintf(out, size, "F3"); break;
        case TERMIO_KEY_F4:         snprintf(out, size, "F4"); break;
        case TERMIO_KEY_F5:         snprintf(out, size, "F5"); break;
        case TERMIO_KEY_F6:         snprintf(out, size, "F6"); break;
        case TERMIO_KEY_F7:         snprintf(out, size, "F7"); break;
        case TERMIO_KEY_F8:         snprintf(out, size, "F8"); break;
        case TERMIO_KEY_F9:         snprintf(out, size, "F9"); break;
        case TERMIO_KEY_F10:        snprintf(out, size, "F10"); break;
        case TERMIO_KEY_F11:        snprintf(out, size, "F11"); break;
        case TERMIO_KEY_F12:        snprintf(out, size, "F12"); break;
        default:                    snprintf(out, size, "UNKNOWN"); break;
    }
}

static const char *input_lab_button_name(termio_mouse_button_t button)
{
    switch(button)
    {
        case TERMIO_MOUSE_BUTTON_NONE:   return "NONE";
        case TERMIO_MOUSE_BUTTON_LEFT:   return "LEFT";
        case TERMIO_MOUSE_BUTTON_MIDDLE: return "MIDDLE";
        case TERMIO_MOUSE_BUTTON_RIGHT:  return "RIGHT";
        default:                         return "UNKNOWN";
    }
}

static void input_lab_format_buttons(
        char *out,
        size_t size,
        const bool *buttons)
{
    uint32_t button = 0;

    out[0] = '\0';

        for(button = TERMIO_MOUSE_BUTTON_LEFT;
            button < TERMIO_MOUSE_BUTTON_COUNT;
            button++)
    {
        if(buttons[button])
            input_lab_append(
                    out, size,
                    input_lab_button_name((termio_mouse_button_t)button));
    }

    if(!out[0])
        snprintf(out, size, "NONE");
}

static void input_lab_log(
        input_lab_t *lab,
        const char *format,
        ...)
{
    char message[INPUT_LAB_LOG_SIZE] = {0};
    struct timespec now = {0};
    va_list args;
    double elapsed = 0.0;

    va_start(args, format);
    vsnprintf(message, sizeof(message), format, args);
    va_end(args);

    clock_gettime(CLOCK_MONOTONIC, &now);

    elapsed = (double)(now.tv_sec - lab->start_time.tv_sec) +
        (double)(now.tv_nsec - lab->start_time.tv_nsec) * 1e-9;

    snprintf(
            lab->log[lab->log_next],
            sizeof(lab->log[0]),
            "[%7.2f] %s",
            elapsed,
            message);

    lab->log_next = (lab->log_next + 1) % INPUT_LAB_LOG_COUNT;

    if(lab->log_count < INPUT_LAB_LOG_COUNT)
        lab->log_count++;
}

static void input_lab_get_size(uint32_t *out_width, uint32_t *out_height)
{
    struct winsize size = {0};

    *out_width = 80;
    *out_height = 24;

    if(ioctl(STDOUT_FILENO, TIOCGWINSZ, &size) == 0 &&
       size.ws_col && size.ws_row)
    {
        *out_width = size.ws_col;
        *out_height = size.ws_row;
    }
}

static void input_lab_write(
        uint32_t row,
        uint32_t column,
        uint32_t max_width,
        uint32_t terminal_height,
        const char *text)
{
    size_t length = 0;

    if(!max_width || !column || row > terminal_height)
        return;

    length = strlen(text);
    if(length > max_width)
        length = max_width;

    printf("\x1b[%u;%uH", row, column);
    fwrite(text, 1, length, stdout);
}

static void input_lab_render(
        const input_lab_t *lab,
        uint32_t width,
        uint32_t height,
        bool mouse_enabled)
{
    char line[128] = {0};
    char buttons[64] = {0};
    uint32_t right_column = 0;
    uint32_t left_width = 0;
    uint32_t right_width = 0;
    uint32_t log_start = 0;
    uint32_t log_rows = 0;
    uint32_t i = 0;
    size_t index = 0;
    bool wide = width >= 76;

    right_column = width / 2 + 1;
    left_width = right_column > 2 ? right_column - 2 : width;
    right_width = width >= right_column ? width - right_column + 1 : 0;

    input_lab_format_buttons(buttons, sizeof(buttons), lab->mouse_buttons);

    printf("\x1b[H\x1b[2J");

    snprintf(
            line, sizeof(line),
            "TERMIO INPUT LAB | %ux%u | MOUSE: %s",
            width, height, mouse_enabled ? "ON" : "OFF");
    input_lab_write(1, 1, width, height, line);

    if(wide)
    {
        input_lab_write(3, 1, left_width, height, "KEYBOARD");
        input_lab_write(3, right_column, right_width, height, "MOUSE");

        snprintf(line, sizeof(line), "Last key: %s", lab->last_key);
        input_lab_write(4, 1, left_width, height, line);

        snprintf(line, sizeof(line), "Position: %.1f, %.1f",
                (double)lab->mouse_x, (double)lab->mouse_y);
        input_lab_write(4, right_column, right_width, height, line);

        snprintf(line, sizeof(line), "Modifiers: %s", lab->key_modifiers);
        input_lab_write(5, 1, left_width, height, line);

        snprintf(line, sizeof(line), "Button: %s %s",
                lab->last_button, lab->button_action);
        input_lab_write(5, right_column, right_width, height, line);

        snprintf(line, sizeof(line), "Key events: %llu",
                (unsigned long long)lab->key_events);
        input_lab_write(6, 1, left_width, height, line);

        snprintf(line, sizeof(line), "Modifiers: %s", lab->mouse_modifiers);
        input_lab_write(6, right_column, right_width, height, line);

        snprintf(line, sizeof(line), "Key release: not exposed by API");
        input_lab_write(7, 1, left_width, height, line);

        snprintf(line, sizeof(line), "Buttons held: %s", buttons);
        input_lab_write(7, right_column, right_width, height, line);

        snprintf(line, sizeof(line), "Mouse motion: %llu",
                (unsigned long long)lab->mouse_motion_events);
        input_lab_write(8, right_column, right_width, height, line);

        snprintf(line, sizeof(line), "Mouse buttons: %llu",
                (unsigned long long)lab->mouse_button_events);
        input_lab_write(9, right_column, right_width, height, line);

        log_start = 11;
    }
    else
    {
        input_lab_write(3, 1, width, height, "KEYBOARD");

        snprintf(line, sizeof(line), "Last key: %s", lab->last_key);
        input_lab_write(4, 1, width, height, line);

        snprintf(line, sizeof(line), "Modifiers: %s", lab->key_modifiers);
        input_lab_write(5, 1, width, height, line);

        snprintf(line, sizeof(line), "Key events: %llu",
                (unsigned long long)lab->key_events);
        input_lab_write(6, 1, width, height, line);

        input_lab_write(8, 1, width, height, "MOUSE");

        snprintf(line, sizeof(line), "Position: %.1f, %.1f",
                (double)lab->mouse_x, (double)lab->mouse_y);
        input_lab_write(9, 1, width, height, line);

        snprintf(line, sizeof(line), "Button: %s %s",
                lab->last_button, lab->button_action);
        input_lab_write(10, 1, width, height, line);

        snprintf(line, sizeof(line), "Modifiers: %s", lab->mouse_modifiers);
        input_lab_write(11, 1, width, height, line);

        snprintf(line, sizeof(line), "Buttons held: %s", buttons);
        input_lab_write(12, 1, width, height, line);

        snprintf(line, sizeof(line), "Motion: %llu | Buttons: %llu",
                (unsigned long long)lab->mouse_motion_events,
                (unsigned long long)lab->mouse_button_events);
        input_lab_write(13, 1, width, height, line);

        log_start = 15;
    }

    input_lab_write(log_start, 1, width, height, "EVENT LOG");

    log_start++;
    log_rows = height > log_start ? height - log_start : 0;

    for(i = 0; i < log_rows && i < lab->log_count; i++)
    {
        index = (lab->log_next + INPUT_LAB_LOG_COUNT - 1 - i)
                % INPUT_LAB_LOG_COUNT;

        input_lab_write(
                log_start + i,
                1,
                width,
                height,
                lab->log[index]);
    }

    snprintf(
            line, sizeof(line),
            "Q Quit | C Clear log | M Toggle mouse tracking");

    input_lab_write(height, 1, width, height, line);

    fflush(stdout);
}

static void input_lab_process_event(
        input_lab_t *lab,
        const termio_event_t *event,
        bool *running,
        bool *mouse_enabled)
{
    char modifiers[32] = {0};
    char key[24] = {0};

    switch(event->type)
    {
        case TERMIO_EVENT_QUIT:
            *running = false;
            input_lab_log(lab, "QUIT");
            break;

        case TERMIO_EVENT_KEY:
            input_lab_format_key(key, sizeof(key), event->key.key);
            input_lab_format_modifiers(
                    modifiers,
                    sizeof(modifiers),
                    event->key.modifiers);

            snprintf(lab->last_key, sizeof(lab->last_key), "%s", key);
            snprintf(lab->key_modifiers, sizeof(lab->key_modifiers), "%s",
                    modifiers);

            lab->key_events++;

            input_lab_log(lab, "KEY %-12s %s", key, modifiers);

            if(event->key.modifiers == TERMIO_MOD_NONE)
            {
                switch(event->key.key)
                {
                    case TERMIO_KEY_Q:
                        *running = false;
                        break;

                    case TERMIO_KEY_C:
                        lab->log_count = 0;
                        lab->log_next = 0;
                        input_lab_log(lab, "LOG CLEARED");
                        break;

                    case TERMIO_KEY_M:
                        if(termio_set_mouse_enabled(!*mouse_enabled) == TERMIO_ERR_OK)
                        {
                            *mouse_enabled = !*mouse_enabled;
                            input_lab_log(
                                    lab,
                                    "MOUSE TRACKING %s",
                                    *mouse_enabled ? "ON" : "OFF");
                        }
                        else
                            input_lab_log(lab, "MOUSE TRACKING CHANGE FAILED");
                        break;

                    default:
                        break;
                }
            }
            break;

        case TERMIO_EVENT_MOUSE_MOTION:
            lab->mouse_x = event->motion.x;
            lab->mouse_y = event->motion.y;
            lab->mouse_motion_events++;

            input_lab_format_modifiers(
                    lab->mouse_modifiers,
                    sizeof(lab->mouse_modifiers),
                    event->motion.modifiers);

            /* Avoid flooding the event log with motion events. */
            if(lab->mouse_motion_events % 25U == 1U)
            {
                input_lab_log(
                        lab,
                        "MOTION %.1f, %.1f %s",
                        (double)lab->mouse_x,
                        (double)lab->mouse_y,
                        lab->mouse_modifiers);
            }
            break;

        case TERMIO_EVENT_MOUSE_BUTTON:
            lab->mouse_x = event->button.x;
            lab->mouse_y = event->button.y;
            lab->mouse_button_events++;

            input_lab_format_modifiers(
                    lab->mouse_modifiers,
                    sizeof(lab->mouse_modifiers),
                    event->button.modifiers);

            snprintf(
                    lab->last_button,
                    sizeof(lab->last_button),
                    "%s",
                    input_lab_button_name(event->button.button));

            if(event->button.action == TERMIO_ACTION_PRESS)
            {
                snprintf(lab->button_action, sizeof(lab->button_action), "PRESS");

                if(event->button.button >= TERMIO_MOUSE_BUTTON_LEFT &&
                   event->button.button < TERMIO_MOUSE_BUTTON_COUNT)
                    lab->mouse_buttons[event->button.button] = true;
            }
            else
            {
                snprintf(lab->button_action, sizeof(lab->button_action), "RELEASE");

                if(event->button.button >= TERMIO_MOUSE_BUTTON_LEFT &&
                   event->button.button < TERMIO_MOUSE_BUTTON_COUNT)
                    lab->mouse_buttons[event->button.button] = false;
            }

            input_lab_log(
                    lab,
                    "MOUSE %-8s %-7s %.1f, %.1f %s",
                    lab->last_button,
                    lab->button_action,
                    (double)lab->mouse_x,
                    (double)lab->mouse_y,
                    lab->mouse_modifiers);
            break;

        default:
            break;
    }
}

int main(void)
{
    termio_error_t err = TERMIO_ERR_OK;
    termio_error_t poll_err = TERMIO_ERR_OK;
    termio_config_t config = {0};
    termio_event_t event = {0};
    input_lab_t lab = {0};
    uint32_t width = 80;
    uint32_t height = 24;
    struct timespec delay = {0, INPUT_LAB_FRAME_NS};
    bool running = true;
    bool mouse_enabled = true;
    int result = 1;

    err = termio_config_init(&config);
    if(err != TERMIO_ERR_OK)
        return 1;

    config.keyboard_mode = TERMIO_KEYBOARD_MODE_KITTY;
    config.mouse_enabled = mouse_enabled;

    err = termio_init(&config);
    if(err != TERMIO_ERR_OK)
        return 1;

    snprintf(lab.last_key, sizeof(lab.last_key), "NONE");
    snprintf(lab.key_modifiers, sizeof(lab.key_modifiers), "NONE");
    snprintf(lab.last_button, sizeof(lab.last_button), "NONE");
    snprintf(lab.button_action, sizeof(lab.button_action), "NONE");
    snprintf(lab.mouse_modifiers, sizeof(lab.mouse_modifiers), "NONE");

    clock_gettime(CLOCK_MONOTONIC, &lab.start_time);

    result = 0;

    input_lab_log(&lab, "INPUT LAB STARTED");

    while(running)
    {
        while(true)
        {
            event = (termio_event_t){0};
            poll_err = termio_event_poll(&event);

            if(poll_err != TERMIO_ERR_OK)
                break;

            input_lab_process_event(
                    &lab,
                    &event,
                    &running,
                    &mouse_enabled);

            if(!running)
                break;
        }

        if(!running)
            break;

        /* Poll terminal dimensions to handle resize. */
        input_lab_get_size(&width, &height);
        input_lab_render(&lab, width, height, mouse_enabled);

        while(nanosleep(&delay, &delay) != 0 && errno == EINTR)
        {
        }

        delay.tv_sec = 0;
        delay.tv_nsec = INPUT_LAB_FRAME_NS;
    }

    fputs("\x1b[0m", stdout);
    fflush(stdout);

    termio_quit();
    return result;
}
