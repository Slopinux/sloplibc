/* signal (C17 7.14.1.1) over sigaction. */

#include <signal.h>
#include <stddef.h>

void (*signal(int sig, void (*handler)(int)))(int)
{
    struct sigaction new_action = {.sa_handler = handler, .sa_flags = SA_RESTART};
    struct sigaction old_action;

    if (sigaction(sig, &new_action, &old_action) != 0)
        return SIG_ERR;
    return old_action.sa_handler;
}
