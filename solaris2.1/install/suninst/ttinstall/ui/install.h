/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ifndef lint
#ident "@(#)install.h 1.6 92/08/24"
#endif

/*
 * sizes used in various places
 */
#define 	MBYTE		1048576.0	/* 1M bytes 2^21    */
#define		KBYTE		1024.0	/* 1K bytes (2*512) */

/*
 * symbolic return values from disk functions, should be the only place used
 * (maybe hide in disk.c?)
 */
#define SUCCESS         0
#define FAILURE         1

/* TRUE and FALSE get defined so many times, */
/* let's not get in the way of other definitions. */
#if     !defined(TRUE) || ((TRUE) != 1)
#define TRUE    (1)
#endif
#if     !defined(FALSE) || ((FALSE) != 0)
#define FALSE   (0)
#endif

/*
 * symbolic return values, used in menu.c and install.c
 */
#define		EXIT			0
#define		REBOOT			1
#define		DONT_INSTALL 		0
#define		DO_INSTALL 		1
#define		DONT_CHECK_CONFIG	0
#define		CHECK_CONFIG		1

/*
 * Custom installation machine types
 * 
 * disk code uses same names...
 */
#ifndef 	STANDALONE
#define		STANDALONE	0
#endif
#ifndef		SERVER
#define 	SERVER		1
#endif
#ifndef 	DATALESS
#define 	DATALESS	2
#endif

#define PACKAGE_ROOT_DIR	"/cdrom"
#define CD_TOC_NAME		".cdtoc"

#define PACKAGE_TOC_NAME 	".packagetoc"
#define CLUSTER_TOC_NAME 	".clustertoc"
#define ORDER_FILE_NAME  	".order"

/*
 * exported functions
 */
extern char    *get_progname(void);
extern void     set_progname(char *str);
extern void     set_machinetype(int type);
extern int      do_install(int chk);
extern int      perform_install(void);
extern int      get_machinetype(void);
extern int      is_heterogeneous_server(void);
extern void     set_heterogeneous_server(void);

