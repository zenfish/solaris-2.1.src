/*	@(#)stubs.c 5.29 89/12/18 SMI	*/

/*
 * Stubs for routines that can't be configured
 * out with binary-only distribution.
 */
#include <sys/errno.h>
#include <sys/types.h>

rem_date() {}

#if NSDES == 0 && defined(BUILD_STATIC)
cbc_crypt() {}
ecb_crypt() {}
#endif NSDES == 0

#ifdef BUILD_STATIC
_db_install() {}
_db_poll() {}
_db_scan_pkt() {}
stubs_base() {}
stubs_end() {}
#endif BUILD_STATIC
