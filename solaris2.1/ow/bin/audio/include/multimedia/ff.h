/*
 *	@(#)ff.h 1.1 90/01/15 SMI
 *
 * Contains the definitions for libff.
 */
#ifndef _ff_h_
#define _ff_h_

#include <sys/types.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <fax_defs.h>

/*
 * File flags for creating fax file.
 */
#define FAX_FLAGS	S_IFMT | S_IFREG | S_IREAD | S_IWRITE | \
	S_IRGRP | S_IWGRP

/*
 * Fax file descriptor.
 */
typedef struct _ff_desc_ {
	FILE				*fax_fd;
	struct faxhdr_t		fax_header;
} FF_DESC;

/*
 * Define the libff functions aand their return values.
 */
FF_DESC 			*ff_create();
FF_DESC				*ff_open();
struct faxhdr_t		*ff_faxhdr_alloc();
struct pagehdr_t	*ff_pghdr_alloc();
int 				ff_pghdr_write();
struct pagehdr_t	*ff_pghdr_read();
char				*ff_read();
int					ff_pages();
void				ff_close();

/*
 * Define Library error flags
 */
#define		FF_WRITE_ERR			-1
#define		FF_WRITE_PAGEHDR_ERR	-2
#define		FF_NO_ERROR				0

#endif	/* _ff_h_ */
