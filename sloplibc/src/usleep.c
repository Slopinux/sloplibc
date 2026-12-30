/* usleep: older than nanosleep, but still common. */

#include <stddef.h>
#include <time.h>
#include <unistd.h>

int usleep(useconds_t microseconds)
{
    struct timespec time = {microseconds / 1000000, (long)(microseconds % 1000000) * 1000};

    return nanosleep(&time, NULL);
}
