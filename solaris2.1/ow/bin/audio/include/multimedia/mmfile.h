/* @(#)mmfile.h 1.7 89/07/25 Copyright 1988 Sun Microsystems	 */

#ifndef _nmw_mmfile_h
#define _nmw_mmfile_h

#include <sys/param.h>

#ifdef OSK
typedef long MM_FILE;
#else
typedef struct {int dummy;} MM_FILE;
#endif

/* An off_t meaning "indeterminate" - used for pipes when asking about
 * their length.
 */
#define MM_INDETER	((off_t)-1)

/* Define 'whence' arguments for pseudo-seeks */
#define _MM_LOC		0x100
#define MM_LOC_SET	(_MM_LOC | L_SET)
#define MM_LOC_INCR	(_MM_LOC | L_INCR)
#define MM_LOC_XTND	(_MM_LOC | L_XTND)


/* Flags for mm_create and mm_fdcreate.
 *	MM_CLOBBER - remove an existing file if it isn't referenced.
 */
#define MM_CLOBBER	(02)

/* Flags for mm_autoclose
 *	MM_AUTOCLOSE_NOW - perform an autoclose now in addition to setting
 *			the default behavior for the future.
 *	MM_AUTOREMOVE_NONE - don't remove any files, just close them.
 *	MM_AUTOREMOVE_NEWLY_CREATED - remove created files that don't have
 *			data, properties, or subtype/subheader info.
 *	MM_AUTOREMOVE_EMPTY - remove created files that don't have data
 *			(if a data file) or references (if a ref file)
 *	MM_AUTOREMOVE_NODATA - remove created files that have properties,
 *			but no data or references.
 *	MM_AUTOREMOVE_ALL - remove all created files.
 */
#define MM_AUTOCLOSE_NOW		(01)
#define MM_AUTOREMOVE_NONE		(02)
#define MM_AUTOREMOVE_NEWLY_CREATED	(04)
#define MM_AUTOREMOVE_EMPTY		(010)
#define MM_AUTOREMOVE_NODATA		(020)
#define MM_AUTOREMOVE_ALL		(040)

/* The magic for MM files are the characters 'M', 'M', 'F', '\0',
 * or in string notation "MMF"
 */
#define MM_MAGIC	("MMF")
#endif /* ! _nmw_mmfile_h */
