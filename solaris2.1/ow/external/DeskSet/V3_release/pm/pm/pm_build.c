#ident "@(#)pm_build.c	1.2 18 Jun 1991 SMI"

#ifdef __STDC__
static char PM_build_time[] = __TIME__;
static char PM_build_date[] = __DATE__;
#else
static char PM_build_time[] = "unknown";
static char PM_build_date[] = "unknown";
#endif

#include "pm_messages.h"

char *
buildString()
{
    static char s[512];

    sprintf(s, UIGET("[built %s at %s]"), PM_build_date, PM_build_time);

    return s;
}
