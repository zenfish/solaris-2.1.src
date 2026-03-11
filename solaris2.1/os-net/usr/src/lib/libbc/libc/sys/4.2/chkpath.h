#pragma ident	"@(#)chkpath.h	1.4	92/07/20 SMI" 

/*
 * return ENOENT if they handed us ""
 */
# include <sys/types.h>
# include <sys/syscall.h>
# include <sys/errno.h>
# define  CHKNULL(p)	if ((p) == (char*)0) { \
				errno = EFAULT; \
				return(-1); \
			} else if (*(p) == 0) { \
				extern char *dot_ptr; \
				p = dot_ptr; \
			}

extern int      syscall();
extern          errno;
