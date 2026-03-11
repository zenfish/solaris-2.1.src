#ident	"@(#)libdevfs.h	1.3	92/07/21 SMI"
/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

extern void devfs_find(const char *devtype,
		       void (*found)(const char *devfsname,
				     const char *foundtype));

extern boolean_t devfs_iscbdriver(const dev_info_t *);
