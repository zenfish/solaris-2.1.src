#pragma ident	"@(#)chown.c	1.4	92/07/20 SMI" 

#include <sys/syscall.h>

chown(s, u, g)
    char           *s;
{
    return _syscall(SYS_chown, s, u, g);
}
