#pragma ident	"@(#)rpc_dtablesize.c	1.6	92/07/20 SMI" 

/*
 * Cache the result of getdtablesize(), so we don't have to do an
 * expensive system call every time.
 */
_rpc_dtablesize()
{
	static int size;

	if (size == 0) {
		size = getdtablesize();
	}
	return (size);
}
