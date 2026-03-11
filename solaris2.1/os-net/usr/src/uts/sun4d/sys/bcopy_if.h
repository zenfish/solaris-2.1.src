/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _SYS_BCOPY_IF_H
#define	_SYS_BCOPY_IF_H

#ident	"@(#)bcopy_if.h	1.4	92/09/03 SMI"

#ifdef	__cplusplus
extern "C" {
#endif

/*
 * Type declaration for dynamically loaded hardware bcopy support.
 * This interface is for private, internal use by the kernel only.
 *
 * The bcopy module initialization is required to check that its
 * supported version matches the kernel predefined version *before*
 * setting 'bcopy_if' to point at the implementation object.
 */

#define	BCOPY_IF_VERSION	0x01

typedef	u_longlong_t	paddr64_t;	/* physical-address type */

typedef struct {
	u_int bc_version;
	u_int bc_blksize;

	void (*bc_pagescan)(u_int spfn);
	void (*bc_pagezero)(u_int dpfn);
	void (*bc_pagefill)(u_int dpfn, paddr64_t pattern);
	void (*bc_pagecopy)(u_int spfn, u_int dpfn);

	void (*bc_blkscan)(u_int blks, paddr64_t src);
	void (*bc_blkzero)(u_int blks, paddr64_t dest);
	void (*bc_blkfill)(u_int blks, paddr64_t dest, paddr64_t pattern);
	void (*bc_blkcopy)(u_int blks, paddr64_t src, paddr64_t dest);
} bcopy_if_t;

extern int bcopy_software_only;		/* overrides module loading */
extern char bcopy_module[32];		/* (patchable) module name */
extern u_int bcopy_version;		/* version required by kernel */
extern bcopy_if_t *bcopy_if;		/* zero implies software only */

#ifdef	__cplusplus
}
#endif
#endif	/* !_SYS_BCOPY_IF_H */
