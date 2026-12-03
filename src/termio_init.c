#include <termio/termio_init.h>

#include <errno.h>
#include <stdbool.h>
#include <string.h>
#include <unistd.h>

#include "termio_init_priv.h"
#include "termio_event_priv.h"
#include "termio_renderer_priv.h"

static termio__instance_t termio__instance = {0};
static bool termio__initialized = false;

static termio_error_t termio__write(const char *sequence)
{
    size_t length = strlen(sequence);
    size_t offset = 0;
    ssize_t written = 0;

    while(offset < length)
    {
        written = write(STDERR_FILENO, sequence + offset, length - offset);
        if(written < 0 && errno == EINTR)
            continue;

        if(written <= 0)
        {
            if(offset)
            {
                do
                {
                    written = write(STDERR_FILENO, "\x18", 1);
                }
                while(written < 0 && errno == EINTR);
            }

            return TERMIO_ERR_TERMINAL;
        }

        offset += (size_t)written;
    }

    return TERMIO_ERR_OK;
}

/* ========================================================================= */
/* MARK: Signal management                                                   */
/* ========================================================================= */

static bool termio__install_signals(termio__instance_t *instance)
{
    struct sigaction action = {0};

    action.sa_handler = termio__quit_handle;
    if(sigemptyset(&action.sa_mask) != 0)
        return false;

    if(sigaction(SIGINT, &action, &instance->old_sigint) != 0)
        return false;
    instance->sigint_installed = true;

    if(sigaction(SIGQUIT, &action, &instance->old_sigquit) != 0)
        return false;
    instance->sigquit_installed = true;

    if(sigaction(SIGTERM, &action, &instance->old_sigterm) != 0)
        return false;
    instance->sigterm_installed = true;

    action.sa_handler = termio__resize_handle;
    if(sigaction(SIGWINCH, &action, &instance->old_sigwinch) != 0)
        return false;
    instance->sigwinch_installed = true;

    return true;
}

static void termio__restore_signals(termio__instance_t *instance)
{
    if(instance->sigwinch_installed)
    {
        sigaction(SIGWINCH, &instance->old_sigwinch, NULL);
        instance->sigwinch_installed = false;
    }

    if(instance->sigterm_installed)
    {
        sigaction(SIGTERM, &instance->old_sigterm, NULL);
        instance->sigterm_installed = false;
    }

    if(instance->sigquit_installed)
    {
        sigaction(SIGQUIT, &instance->old_sigquit, NULL);
        instance->sigquit_installed = false;
    }

    if(instance->sigint_installed)
    {
        sigaction(SIGINT, &instance->old_sigint, NULL);
        instance->sigint_installed = false;
    }
}

/* ========================================================================= */
/* MARK: Terminal mode management                                            */
/* ========================================================================= */

static termio_error_t termio__enable_raw_mode(termio__instance_t *instance)
{
    struct termios raw = {0};

    if(!isatty(STDIN_FILENO))
        return TERMIO_ERR_NO_TTY;

    if(tcgetattr(STDIN_FILENO, &instance->old_termios) != 0)
        return TERMIO_ERR_TERMINAL;

    raw = instance->old_termios;
    raw.c_lflag &= (tcflag_t)~(ICANON | ECHO);
    raw.c_iflag &= (tcflag_t)~(IXON | ICRNL);
    raw.c_cc[VMIN] = 0;
    raw.c_cc[VTIME] = 0;

    if(tcsetattr(STDIN_FILENO, TCSANOW, &raw) != 0)
        return TERMIO_ERR_TERMINAL;

    instance->raw_mode = true;
    return TERMIO_ERR_OK;
}

static void termio__disable_raw_mode(termio__instance_t *instance)
{
    if(!instance->raw_mode)
        return;

    tcsetattr(STDIN_FILENO, TCSANOW, &instance->old_termios);
    instance->raw_mode = false;
}

termio_error_t termio__set_keyboard_mode(
        termio__instance_t *instance,
        termio_keyboard_mode_t mode)
{
    termio_error_t err = TERMIO_ERR_OK;

    if(!instance ||
       (mode != TERMIO_KEYBOARD_MODE_LEGACY &&
        mode != TERMIO_KEYBOARD_MODE_KITTY))
        return TERMIO_ERR_PARAM;

    if(mode == TERMIO_KEYBOARD_MODE_KITTY && !instance->keyboard_mode_pushed)
    {
        err = termio__write("\x1b[>1u" /* push keyboard mode */);
        if(err != TERMIO_ERR_OK)
            return err;

        instance->keyboard_mode_pushed = true;
    }
    else if(mode == TERMIO_KEYBOARD_MODE_LEGACY &&
            instance->keyboard_mode_pushed)
    {
        err = termio__write("\x1b[<u" /* pop keyboard mode */);
        if(err != TERMIO_ERR_OK)
            return err;

        instance->keyboard_mode_pushed = false;
    }

    instance->config.keyboard_mode = mode;
    return TERMIO_ERR_OK;
}

static void termio__sync_mouse_config(termio__instance_t *instance)
{
    instance->config.mouse_enabled =
            instance->any_mouse_event && instance->mouse_sgr;
}

termio_error_t termio__set_mouse_enabled(
        termio__instance_t *instance,
        bool enabled)
{
    termio_error_t err = TERMIO_ERR_OK;
    bool enabled_mouse_event = false;

    if(!instance)
        return TERMIO_ERR_PARAM;

    if(enabled)
    {
        if(!instance->any_mouse_event)
        {
            /* Keep touch taps active and enable any-event motion reporting. */
            err = termio__write("\x1b[?1002;1003h");
            if(err != TERMIO_ERR_OK)
                goto done;

            instance->any_mouse_event = true;
            enabled_mouse_event = true;
        }

        if(!instance->mouse_sgr)
        {
            /* Enable SGR mouse mode. */
            err = termio__write("\x1b[?1006h");
            if(err != TERMIO_ERR_OK)
            {
                if(enabled_mouse_event &&
                   termio__write("\x1b[?1002;1003l") == TERMIO_ERR_OK)
                    instance->any_mouse_event = false;

                goto done;
            }

            instance->mouse_sgr = true;
        }
    }
    else
    {
        if(instance->any_mouse_event)
        {
            /* Disable button-event and any-event mouse reporting. */
            err = termio__write("\x1b[?1002;1003l");
            if(err != TERMIO_ERR_OK)
                goto done;

            instance->any_mouse_event = false;
        }

        if(instance->mouse_sgr)
        {
            /* Disable SGR mouse mode. */
            err = termio__write("\x1b[?1006l");
            if(err != TERMIO_ERR_OK)
                goto done;

            instance->mouse_sgr = false;
        }
    }

done:
    termio__sync_mouse_config(instance);
    return err;
}

/* ========================================================================= */
/* MARK: Cleanup                                                             */
/* ========================================================================= */

static void termio__cleanup(termio__instance_t *instance)
{
    if(instance->any_mouse_event)
    {
        /* Disable button-event and any-event mouse reporting. */
        termio__write("\x1b[?1002;1003l");
        instance->any_mouse_event = false;
    }

    if(instance->mouse_sgr)
    {
        /* Disable SGR mouse mode. */
        termio__write("\x1b[?1006l");
        instance->mouse_sgr = false;
    }

    if(instance->keyboard_mode_pushed)
    {
        /* Pop keyboard mode. */
        termio__write("\x1b[<u");
        instance->keyboard_mode_pushed = false;
    }

    if(instance->cursor_hidden)
    {
        /* Reset style and show cursor. */
        termio__write("\x1b[0m");
        termio__write("\x1b[?25h");
        instance->cursor_hidden = false;
    }

    if(instance->alternate_screen)
    {
        /* Disable alternate screen buffer (cursor save/restore). */
        termio__write("\x1b[?1049l");
        instance->alternate_screen = false;
    }

    termio__disable_raw_mode(instance);
    termio__restore_signals(instance);
    termio__event_cleanup(instance);
}

/* ========================================================================= */
/* MARK: Initialization                                                      */
/* ========================================================================= */

termio_error_t termio_init(const termio_config_t *config)
{
    termio_error_t err = TERMIO_ERR_OK;
    termio_config_t initial_config = {0};

    if(termio__initialized)
        return TERMIO_ERR_OK;

    if(config)
        initial_config = *config;
    else
    {
        err = termio_config_init(&initial_config);
        if(err != TERMIO_ERR_OK)
            return err;
    }

    if(!termio__config_valid(&initial_config))
        return TERMIO_ERR_PARAM;

    memset(&termio__instance, 0, sizeof(termio__instance));
    termio__instance.config = initial_config;
    termio__event_cleanup(&termio__instance);

    if(!termio__install_signals(&termio__instance))
    {
        err = TERMIO_ERR_SIGNAL;
        goto fail;
    }

    err = termio__enable_raw_mode(&termio__instance);
    if(err != TERMIO_ERR_OK)
        goto fail;

    /* Enable alternate screen buffer (cursor save/restore). */
    err = termio__write("\x1b[?1049h");
    if(err != TERMIO_ERR_OK)
        goto fail;
    termio__instance.alternate_screen = true;

    /* Disable show cursor. */
    err = termio__write("\x1b[?25l");
    if(err != TERMIO_ERR_OK)
        goto fail;
    termio__instance.cursor_hidden = true;

    err = termio__set_keyboard_mode(
            &termio__instance, initial_config.keyboard_mode);
    if(err != TERMIO_ERR_OK)
        goto fail;

    err = termio__set_mouse_enabled(
            &termio__instance, initial_config.mouse_enabled);
    if(err != TERMIO_ERR_OK)
        goto fail;

    err = termio__renderer_set_mode_instance(
            &termio__instance, initial_config.render_mode);
    if(err != TERMIO_ERR_OK)
        goto fail;

    termio__initialized = true;
    return TERMIO_ERR_OK;

fail:
    termio__cleanup(&termio__instance);
    memset(&termio__instance, 0, sizeof(termio__instance));
    return err;
}

void termio_quit(void)
{
    if(!termio__initialized)
        return;

    termio__cleanup(&termio__instance);
    memset(&termio__instance, 0, sizeof(termio__instance));
    termio__initialized = false;
}

termio__instance_t *termio__get_instance(void)
{
    return termio__initialized ? &termio__instance : NULL;
}