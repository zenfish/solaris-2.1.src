/* @(#)mmprogs.h 2.18 89/08/23 Copyright 1988 Sun Microsystems		 */

#ifndef _nmw_mmprogs_h
#define _nmw_mmprogs_h

#include "c_varieties.h"

#include <rpc/rpc.h>

/*
 * External definitions of some of the MM procedures.
 *
 * This file contains external definitions for those MM procedures
 * that do not require a special MM header file to either define or use
 * (such as the property routines).  External definitions for procedures that
 * require special structures for either definition or use are kept in the
 * appropriate header files.
 */
EXTERN_FUNCTION ( int 	mm_close,		(MM_FILE *));
EXTERN_FUNCTION ( int 	mm_create,		(char *, int, int, MM_FILE **));
EXTERN_FUNCTION ( int 	mm_file_datasize,	(MM_FILE *, off_t *));
EXTERN_FUNCTION ( int	mm_file_refcount,	(MM_FILE *, int *, int *));
EXTERN_FUNCTION ( int 	mm_fdcreate,		(int, char *, int, int,
							MM_FILE **));
EXTERN_FUNCTION ( int 	mm_fdopen,		(int, char *, int, MM_FILE **));
EXTERN_FUNCTION ( char 	*mm_file_name,		(MM_FILE *));
EXTERN_FUNCTION ( char 	*mm_file_relative,	(MM_FILE *, char *, char *));
EXTERN_FUNCTION ( char 	*mm_file_version,	(MM_FILE *, char *));
EXTERN_FUNCTION ( int 	mm_get_filetype,	(MM_FILE *fp, Mm_filetype *type));
EXTERN_FUNCTION ( off_t mm_lseek,		(MM_FILE *, off_t, int));
EXTERN_FUNCTION ( int 	mm_open,		(char *, int, MM_FILE **));
EXTERN_FUNCTION ( int	mm_ref_open,		(MM_FILE *, Mm_property *, int,
							MM_FILE **));
EXTERN_FUNCTION ( int 	mm_maxmap,		(int, int, int));
EXTERN_FUNCTION ( char 	*mm_name_expand,	(char *, char *));
EXTERN_FUNCTION ( char 	*mm_name_relative,	(char *, char *, char *));
EXTERN_FUNCTION ( int 	mm_read,		(MM_FILE *, char *, int));
EXTERN_FUNCTION ( int 	mm_set_filetype,	(MM_FILE *, Mm_filetype));
EXTERN_FUNCTION ( int	mm_get_filesubhdr,	(MM_FILE *, char *, int));
EXTERN_FUNCTION ( int	mm_set_filesubhdr,	(MM_FILE *, char *, int));
EXTERN_FUNCTION ( int	mm_get_filesubhdrlen,	(MM_FILE *, int *));
EXTERN_FUNCTION ( char 	*mm_version,		(_VOID_));
EXTERN_FUNCTION ( int 	mm_write,		(MM_FILE *, char *, int));
EXTERN_FUNCTION ( void 	mm_autoclose,		(int));
EXTERN_FUNCTION ( int	mm_unlink,		(char *));
EXTERN_FUNCTION ( int	mm_xdrit,		(char *, char *, unsigned int,
							enum xdr_op, xdrproc_t));
EXTERN_FUNCTION ( int	mm_dup,			(MM_FILE *, MM_FILE **));
EXTERN_FUNCTION ( int	mm_ismmfile,		(char *));

#endif /* ! _nmw_mmprogs_h */
