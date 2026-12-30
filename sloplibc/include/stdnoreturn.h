#ifndef SLOP_STDNORETURN_H
#define SLOP_STDNORETURN_H

/* C17 7.23. The other headers write the attribute as __noreturn__, so that this macro
 * does not change them. */
#define noreturn _Noreturn

#endif
