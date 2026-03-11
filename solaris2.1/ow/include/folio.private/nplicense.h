#ifndef lint
#define lint
static char sccsid [] = "@(#)nplicense.h 1.1 91/05/23 Sun Microsystems, Inc.";
#endif

#ifndef SLS_DEFINED

#define	SLS_PASSWORD_OK		 			0
#define SLS_CAN_NOT_OPEN_PASSWORD_FILE	-1
#define	SLS_PASSWORD_CORRUPTED			-2
#define SLS_PASSWORD_NOT_FOUND			-3
#define SLS_PASSWORD_EXPIRED			-4
#define SLS_VERSION_NOT_SUPPORTED		-5

#define	KEY_FORMAT						"%s"

extern int sls_errno;

#define SLS_DEFINED
#endif
