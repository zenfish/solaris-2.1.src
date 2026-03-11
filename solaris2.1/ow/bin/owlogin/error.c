#ident "@(#)error.c	1.2 91/02/23 OWLOGIN SMI"


#include	"misc.h"
#include	<syslog.h>



/*VARARGS1*/
void
LogInfo(fmt, arg1, arg2, arg3, arg4, arg5, arg6)
    char *fmt;
    caddr_t arg1, arg2, arg3, arg4, arg5, arg6;
{
    syslog(LOG_INFO, fmt, arg1, arg2, arg3, arg4, arg5, arg6);
    return;
}

/*VARARGS1*/
void
LogCrit(fmt, arg1, arg2, arg3, arg4, arg5, arg6) 
    char *fmt;
    caddr_t arg1, arg2, arg3, arg4, arg5, arg6;
{
    syslog(LOG_CRIT, fmt, arg1, arg2, arg3, arg4, arg5, arg6);
    return;
}

/*VARARGS1*/
void
LogWarning(fmt, arg1, arg2, arg3, arg4, arg5, arg6) 
    char *fmt;
    caddr_t arg1, arg2, arg3, arg4, arg5, arg6;
{
    syslog(LOG_WARNING, fmt, arg1, arg2, arg3, arg4, arg5, arg6);
    return;
}

/*VARARGS1*/
void
LogNotice(fmt, arg1, arg2, arg3, arg4, arg5, arg6) 
    char *fmt;
    caddr_t arg1, arg2, arg3, arg4, arg5, arg6;
{
    syslog(LOG_NOTICE, fmt, arg1, arg2, arg3, arg4, arg5, arg6);
    return;
}

void
FatalError(msg)
    char *msg;
{
    syslog(LOG_CRIT, msg);
    exit(-1);
}

void
InitLogging()
{
    openlog(APPLICATION_NAME,
	LOG_PID | LOG_CONS | LOG_NOWAIT | LOG_NDELAY,
	LOG_AUTH);
    return;
}
