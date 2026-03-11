#ident	"@(#)getent.h	1.2	92/07/14 SMI"

#define TRUE 1
#define FALSE 0

#define EXC_SUCCESS 0
#define EXC_SYNTAX 1
#define EXC_NAME_NOT_FOUND 2

extern int dogetpw(const char **);
extern int dogetgr(const char **);
