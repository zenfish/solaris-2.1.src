/*
 *
 * tt_port.cc
 *
 * Routines for centralizing non-portable constructs.
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#include <stdio.h>
#include <sys/param.h>
#include <string.h>
#include <sys/time.h>
#if defined(SYSV)
#include <sys/resource.h>
#include <sys/utsname.h>
#include <sys/systeminfo.h>
#else
#include <osfcn.h>
#endif

#if defined(sgi)
extern "C" {extern int getdtablesize(void);}
#endif


/*
 * Get the name of the host.  On BSD-like systems, use gethostname.
 * On System V-like systems, use uname.
 *
 * Exception:  SGI is usually a System-V like system, but they
 * have gethostname as well.  It's best to use gethostname since
 * it deals better with long host names there.
 */
int
_tt_gethostname(char *name, int len)
{
#if !defined(sgi) && defined(SYSV)
	struct utsname uts_name;

	if (uname(&uts_name) >= 0) {
		strncpy(name, uts_name.nodename, len);
	} else {
		return -1;
	}
	return 0;
#else
	return gethostname(name, len);
#endif /* SYSV */
}

/*
 * Get the number of possible file descriptors.  On BSD-like systems,
 * use getdtablesize.  On System V-like systems, use getrlimit.
 * 
 * Exception:  SGI doesn't have RLIMIT_NOFILE, but does have getdtablesize.
 *
 */
int
_tt_getdtablesize(void)
{
#if !defined(sgi) && defined(SYSV)
	struct rlimit rl;
	if (getrlimit(RLIMIT_NOFILE, &rl) == 0) {
		return (int)rl.rlim_cur;
	} else {
		return 0;
	}
#else
	return getdtablesize();
#endif /* SYSV */
}


long
_tt_gethostid(void)
{
	long _hostid;
#if defined(SVR4)
	{
		char		serial_num[40];

		if (sysinfo(SI_HW_SERIAL, serial_num, 40) > 0) {
			sscanf(serial_num, "%12x", &_hostid);
		}
	}
#else
	_hostid = gethostid();
#endif /* SVR4 */
	return _hostid;
}
