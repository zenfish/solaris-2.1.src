/*      @(#)rel_cc.h 1.2 91/03/06 SMI      */

#ifndef lint

#include "rel_date.h"

#define str(s) #s
#define xstr(s) str(s)
#define VERSION(release) xstr(release  DATE_STRING)

static  char rel_version[] = VERSION(@(#)RELEASE SC2.0alpha Sun C 2.0);
#endif

