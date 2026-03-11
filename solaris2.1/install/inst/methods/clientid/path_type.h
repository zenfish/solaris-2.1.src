/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ident	 "@(#)path_type.h 1.3 91/06/13 SMI"

#ifndef		_path_type_h
#define		_path_type_h

/*
 * Defines for file access utility routine return codes
 */

#define		PT_ERROR	(-1)
#define		PT_NOTEXIST	0
#define		PT_NOPATH	1
#define		PT_PLAIN	2
#define		PT_DIR		3
#define		PT_DEV		4
#define		PT_OTHER	5


/*
 * Function prototypes for the services contained in path_type.c
 */

int	path_type(char *);		/* Returns one of above codes */
int	path_exists(char *);		/* TRUE if argument file exists */
int	path_is_readable(char *);	/* TRUE if argument file is readable */
int	path_is_writeable(char *);	/* TRUE if argument file is writeable */
int	path_is_executable(char *);	/* TRUE if argument file can be execd */
int	path_is_directory(char *);	/* TRUE if argument is a directory */
int	path_is_plainfile(char *);	/* TRUE if argument is a plain file */
long	path_size(char *);		/* Returns size in bytes of file */
long	path_mtime(char *);		/* Returns modification time of file */
int	path_perms(char *);		/* Returns permissions value of file */

#endif		/* ! _path_type_h */
