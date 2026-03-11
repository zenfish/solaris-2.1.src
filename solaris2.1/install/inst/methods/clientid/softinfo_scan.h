/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ident	 "@(#)softinfo_scan.h 1.4 91/06/19 SMI"

#ifndef		_softinfo_scan_h
#define		_softinfo_scan_h

/*
 * Function prototypes for softinfo_scan.c
 */
extern int	process_path(char *, char *, char *, char *, int);

extern long	process_root_size(char *, char *, char *);
/*
 * Codes returned by process_root_size. 2 error conditions: architecture
 * does not match, and line is garbage
 */
#define		SINFO_NO_MATCH	-1
#define		SINFO_BAD_SPEC	-2

extern char	*softinfo_match(char *, char *, char *, int);

extern char	*get_inst_arch(char *);

extern char	*get_imp_arch(char *);

#endif		/* ! _softinfo_scan_h */
