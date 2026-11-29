#ifndef TERMIO_INIT_PRIV_H
#define TERMIO_INIT_PRIV_H

#include <stdbool.h>
#include <signal.h>
#include <termios.h>

#include <termio/termio_config.h>
#include <termio/termio_init.h>

typedef struct termio__instance
{
    termio_config_t config;
    struct sigaction old_sigint;
    struct sigaction old_sigterm;
    struct sigaction old_sigwinch;
    struct termios old_termios;
    bool sigint_installed;
    bool sigterm_installed;
    bool sigwinch_installed;
    bool raw_mode;
    bool alternate_screen;
    bool cursor_hidden;
    bool keyboard_mode_pushed;
    bool mouse_button_event;
    bool mouse_sgr;
} termio__instance_t;

termio__instance_t *termio__get_instance(void);
bool termio__config_valid(const termio_config_t *config);
termio_error_t termio__set_keyboard_mode(
        termio__instance_t *instance,
        termio_keyboard_mode_t mode);
termio_error_t termio__set_mouse_enabled(
        termio__instance_t *instance,
        bool enabled);

#endif /* TERMIO_INIT_PRIV_H */
