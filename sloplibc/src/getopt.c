/* getopt (POSIX) and getopt_long (getopt(3)), sloplibc-007. */

#include <getopt.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

char *optarg;
int optind = 1;
int opterr = 1;
int optopt;

/* The rest of a word with several letters, such as "bc" of "-abc", and where that word is: a
 * program can set optind to 1 for another argv in the middle of a word. */
static const char *letters;
static char *const *word_argv;
static const char *word;
static int word_at;
/* Operands that lie between the word of the option and the next word after it. */
static int between;

static int complain(char *const argv[], int quiet, const char *text, const char *name, size_t n)
{
    if (opterr && !quiet)
        (void)fprintf(stderr, "%s: %s%.*s\n", argv[0] != NULL ? argv[0] : "", text, (int)n, name);
    return '?';
}

/* Moves the word at from to the index to, which is not larger. POSIX has argv const, but the array
 * is the program's and getopt_long is known to sort it. If nothing has to move, nothing is
 * written, so getopt also takes an array that is read-only. */
static void move_word(char *const argv[], int from, int to)
{
    char **words = (char **)argv;
    char *moved = words[from];

    if (from == to)
        return;
    for (; from > to; from--)
        words[from] = words[from - 1];
    words[to] = moved;
}

/* Takes the word after the option as its argument. */
static int take_argument(int argc, char *const argv[])
{
    int at = optind + 1 + between;

    if (at >= argc) {
        optind++;
        return -1;
    }
    move_word(argv, at, optind + 1);
    optarg = argv[optind + 1];
    optind += 2;
    return 0;
}

static int is_option(const char *word)
{
    return word[0] == '-' && word[1] != '\0';
}

static int long_option(int argc, char *const argv[], int quiet, const struct option *longs,
                       int *index)
{
    const char *name = argv[optind] + 2;
    size_t n = strcspn(name, "=");
    int found = -1;

    for (int i = 0; longs[i].name != NULL; i++) {
        if (strncmp(longs[i].name, name, n) != 0)
            continue;
        if (longs[i].name[n] == '\0') {
            found = i;
            break;
        }
        /* A beginning is enough if it fits only one option, or only equal ones. */
        if (found == -1)
            found = i;
        else if (found != -2 && (longs[i].has_arg != longs[found].has_arg ||
                                 longs[i].flag != longs[found].flag ||
                                 longs[i].val != longs[found].val))
            found = -2;
    }
    if (found < 0) {
        optopt = 0;
        optind++;
        return complain(argv, quiet, found == -1 ? "unknown option --" : "ambiguous option --",
                        name, n);
    }

    const struct option *option = &longs[found];
    if (name[n] == '=') {
        optind++;
        if (option->has_arg == no_argument) {
            optopt = option->val;
            return complain(argv, quiet, "option takes no argument: --", name, n);
        }
        optarg = (char *)name + n + 1;
    } else if (option->has_arg != required_argument) {
        optind++;
    } else if (take_argument(argc, argv) != 0) {
        optopt = option->val;
        (void)complain(argv, quiet, "option needs an argument: --", name, n);
        return quiet ? ':' : '?';
    }
    if (index != NULL)
        *index = found;
    if (option->flag == NULL)
        return option->val;
    *option->flag = option->val;
    return 0;
}

static int next_option(int argc, char *const argv[], const char *options,
                       const struct option *longs, int *index)
{
    int sort = longs != NULL && getenv("POSIXLY_CORRECT") == NULL;
    int as_option = 0;

    if (*options == '+' || (*options == '-' && longs != NULL)) {
        as_option = *options == '-';
        sort = 0;
        options++;
    }
    int quiet = *options == ':';

    optarg = NULL;
    if (optind <= 0) { /* start again, as with other libraries */
        optind = 1;
        letters = NULL;
    }
    if (letters != NULL && (argv != word_argv || optind != word_at || optind >= argc ||
                            argv[optind] != word))
        letters = NULL;
    if (letters == NULL) {
        between = 0;
        if (optind >= argc || argv[optind] == NULL)
            return -1;
        if (!is_option(argv[optind])) {
            if (as_option) {
                optarg = argv[optind++];
                return 1;
            }
            int at = optind;
            while (sort && at < argc && !is_option(argv[at]))
                at++;
            if (!sort || at >= argc)
                return -1;
            between = at - optind;
            move_word(argv, at, optind);
        }
        if (strcmp(argv[optind], "--") == 0) {
            optind++;
            return -1;
        }
        if (longs != NULL && argv[optind][1] == '-')
            return long_option(argc, argv, quiet, longs, index);
        word_argv = argv;
        word_at = optind;
        word = argv[optind];
        letters = word + 1;
    }

    const char *letter = letters++;
    const char *known = *letter != ':' ? strchr(options, *letter) : NULL;

    if (known == NULL || known[1] != ':') {
        if (*letters == '\0') {
            letters = NULL;
            optind++;
        }
        if (known != NULL)
            return (unsigned char)*letter;
        optopt = (unsigned char)*letter;
        return complain(argv, quiet, "unknown option -", letter, 1);
    }
    if (*letters != '\0') {
        optarg = (char *)letters;
        optind++;
    } else if (known[2] == ':') {
        optind++;
    } else if (take_argument(argc, argv) != 0) {
        letters = NULL;
        optopt = (unsigned char)*letter;
        (void)complain(argv, quiet, "option needs an argument: -", letter, 1);
        return quiet ? ':' : '?';
    }
    letters = NULL;
    return (unsigned char)*letter;
}

int getopt(int argc, char *const argv[], const char *options)
{
    return next_option(argc, argv, options, NULL, NULL);
}

int getopt_long(int argc, char *const argv[], const char *options, const struct option *longs,
                int *index)
{
    return next_option(argc, argv, options, longs, index);
}
