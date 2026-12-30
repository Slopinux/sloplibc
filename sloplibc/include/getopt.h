#ifndef SLOP_GETOPT_H
#define SLOP_GETOPT_H

/*
 * Options on the command line: getopt of POSIX (also in unistd.h) and the usual getopt_long,
 * getopt(3). getopt stops at the first operand. getopt_long moves operands behind the options,
 * unless options begins with '+' or POSIXLY_CORRECT is set; with '-' it returns an operand
 * as option 1. "x:" wants an argument, "x::" takes one only in the same word. An error gives
 * '?' and a message; opterr = 0 or a ':' at the start of options stops the message, and with
 * the ':' a missing argument gives ':'. Set optind to 1 for another argv. getopt_long_only
 * does not exist.
 */
extern char *optarg;
extern int optind, opterr, optopt;

#define no_argument       0
#define required_argument 1
#define optional_argument 2

struct option {
    const char *name; /* NULL in the last one */
    int has_arg;
    int *flag;        /* if not NULL, *flag = val and the result is 0 */
    int val;
};

int getopt(int argc, char *const argv[], const char *options);
int getopt_long(int argc, char *const argv[], const char *options, const struct option *longs,
                int *index);

#endif
