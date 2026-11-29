#include <termio/termio_init.h>

#include <stdio.h>
#include <string.h>
#include <stdbool.h>

#include <signal.h>
#include <unistd.h>
#include <termios.h>

#include <termio/termio_config.h>
#include "termio_init_priv.h"
#include "termio_event_priv.h"
#include "termio_renderer_priv.h"

static termio__instance_t termio__instance = {0};
static bool termio__initialized = false;
static bool termio__raw_mode = false;
static struct sigaction termio__old_sigint = {0};
static struct sigaction termio__old_sigterm = {0};
static struct sigaction termio__old_sigwinch = {0};
static struct termios termio__old_termios = {0};

static bool termio__install_signals(void)
{
    struct sigaction action = {0};

    action.sa_handler = termio__quit_handle;
    sigemptyset(&action.sa_mask);

    if(sigaction(SIGINT, &action, &termio__old_sigint) != 0)
        return false;

    if(sigaction(SIGTERM, &action, &termio__old_sigterm) != 0)
    {
        sigaction(SIGINT, &termio__old_sigint, NULL);
        return false;
    }

    action.sa_handler = termio__resize_handle;
    if(sigaction(SIGWINCH, &action, &termio__old_sigwinch) != 0)
    {
        sigaction(SIGTERM, &termio__old_sigterm, NULL);
        sigaction(SIGINT, &termio__old_sigint, NULL);
        return false;
    }

    return true;
}

static void termio__restore_signals(void)
{
    sigaction(SIGWINCH, &termio__old_sigwinch, NULL);
    sigaction(SIGTERM, &termio__old_sigterm, NULL);
    sigaction(SIGINT, &termio__old_sigint, NULL);
}

static termio_error_t termio__enable_raw_mode(void)
{
    struct termios raw = {0};

    if(!isatty(STDIN_FILENO))
        return TERMIO_ERR_NO_TTY;

    if(tcgetattr(STDIN_FILENO, &termio__old_termios) != 0)
        return TERMIO_ERR_TERMINAL;

    raw = termio__old_termios;
    raw.c_lflag &= (tcflag_t)~(ICANON | ECHO);
    raw.c_iflag &= (tcflag_t)~(IXON | ICRNL);
    raw.c_cc[VMIN] = 0;
    raw.c_cc[VTIME] = 0;

    if(tcsetattr(STDIN_FILENO, TCSANOW, &raw) != 0)
        return TERMIO_ERR_TERMINAL;

    termio__raw_mode = true;
    return TERMIO_ERR_OK;
}

static void termio__disable_raw_mode(void)
{
    if(!termio__raw_mode)
        return;

    tcsetattr(STDIN_FILENO, TCSANOW, &termio__old_termios);
    termio__raw_mode = false;
}

termio_error_t termio_init(
        const termio_init_flag_t flags,
        const termio_config_t *config)
{
    termio_error_t ret = TERMIO_ERR_OK;

    if(termio__initialized)
        return TERMIO_ERR_OK;

    memset(&termio__instance, 0, sizeof(termio__instance));
    if(config)
        termio__instance.config = *config;
    else
        termio_config_init(&termio__instance.config);

    ret = termio__renderer_set_mode(termio__instance.config.render_mode);
    if(ret != TERMIO_ERR_OK)
        return ret;

    if(!termio__install_signals())
        return TERMIO_ERR_SIGNAL;

    ret = termio__enable_raw_mode();
    if(ret != TERMIO_ERR_OK)
    {
        termio__restore_signals();
        return ret;
    }

    fputs(
            "\x1b[?1049h" /* enable alternate screen buffer (cursor save/restore) */
            "\x1b[?25l",   /* disable show cursor 	 */
            stderr);
    if(flags & TERMIO_INIT_MOUSE != 0)
    {
        fputs(
                "\x1b[?1003h" /* enable any-event mouse reporting */
                "\x1b[?1006h", /* enable SGR mouse mode */
                stderr);
    }
    
    termio__instance.flags = flags;
    termio__initialized = true;
    return TERMIO_ERR_OK;
}

void termio_quit(void)
{
    if(!termio__initialized)
        return;

    fputs(
            "\x1b[0m"      /* reset */
            "\x1b[?25h"    /* enable show cursor */
            "\x1b[?1049l", /* disable alternate screen buffer (cursor save/restore) */
            stderr);

    if(termio__instance.flags & TERMIO_INIT_MOUSE != 0)
    {
        fputs(
                "\x1b[?1003l" /* enable any-event mouse reporting */
                "\x1b[?1006l", /* enable SGR mouse mode */
                stderr);
    }

    termio__disable_raw_mode();
    termio__restore_signals();

    termio__initialized = false;
}

termio__instance_t *termio__get_instance(void)
{
    return termio__initialized ? &termio__instance : NULL;
}