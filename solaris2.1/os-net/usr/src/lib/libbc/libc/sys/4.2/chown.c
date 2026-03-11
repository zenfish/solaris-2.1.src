#pragma ident	"@(#)chown.c	1.3	92/07/20 SMI" 

# include "chkpath.h"

chown(s, u, g)
    char           *s;
{
    CHKNULL(s);
    return _syscall(SYS_chown, s, u, g);
}
