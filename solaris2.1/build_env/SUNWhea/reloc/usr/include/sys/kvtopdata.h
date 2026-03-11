/*
 * Copyright (c) 1991, by Sun Microsystems, Inc.
 */

#ifndef _SYS_KVTOPDATA_H
#define	_SYS_KVTOPDATA_H

#pragma ident	"@(#)kvtopdata.h	1.3	92/07/14 SMI"

/*
 * crash dump, libkvm support
 *
 * The kernel is not guaranteed to be loaded at a particular fixed
 * physical address.  To support virtual to physical address
 * translations a table of the relevant kernel mappings is built
 * by the routine setup_kvpm.  This table can be read from /dev/mem by
 * getting its physical address from the msgbuf header which is
 * guaranteed to be at a fixed physical address.  Although the
 * the kernel is not loaded at a fixed address, most of its
 * segments get allocated in chunks of contiguous physical memory.  The
 * ones that aren't are dynamic and have their own data structures,
 * - usually ptes - to describe the mapping.  These extra data structures
 * are in the kernel's data segment which is covered by one of the
 * ranges covered in the map below.
 *
 * NKVTOPENTS is five because at worst we need one for every kernel
 * segment (elf segment) that is interesting:  text, data, bss, valloc.
 */

#ifdef __cplusplus
extern "C" {
#endif

#define	NKVTOPENTS 5

struct kvtopent {
	u_int	kvpm_vaddr;		/* kernel virtual address */
	u_int	kvpm_pfnum;		/* base physical page # */
	u_int	kvpm_len;		/* length in contiguous pages */
};

struct kvtopdata {
	int		pagesize;
	struct kvtopent	kvtopmap[NKVTOPENTS];
};

#ifdef __cplusplus
}
#endif

#endif /* _SYS_KVTOPDATA_H */
