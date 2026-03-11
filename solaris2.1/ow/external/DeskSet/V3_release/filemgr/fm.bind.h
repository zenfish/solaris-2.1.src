/*
 *  @(#)fm.bind.h	4.1 8/13/91
 *
 *  Copyright (c) 1987-1990 Sun Microsystems, Inc.
 *  All Rights Reserved.
 *
 *  Sun considers its source code as an unpublished, proprietary
 *  trade secret, and it is available only under strict license
 *  provisions.  This copyright notice is placed here only to protect
 *  Sun in the event the source is deemed a published work.  Dissassembly,
 *  decompilation, or other means of reducing the object code to human
 *  readable form is prohibited by the license agreement under which
 *  this code is provided to the user or company in possession of this
 *  copy.
 *
 *  RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the
 *  Government is subject to restrictions as set forth in subparagraph
 *  (c)(1)(ii) of the Rights in Technical Data and Computer Software
 *  clause at DFARS 52.227-7013 and in similar clauses in the FAR and
 *  NASA FAR Supplement.
 */ 

#define	NTYPES	4		/* Number of operand types */

#define	LONG	0
#define	STR	1
#define	ABYTE	2
#define	SHORT	3

#define	NOPS	5		/* Number of operators */

#define	EQ	0
#define	GT	1
#define	LT	2
#define	STRC	3		/* ...string compare */
#define	ANY	4
#define	SUB	64		/* ...or'ed in */

#define MAXBIND                 128


typedef struct
{
	long off;                       /* Byte offset into file */
	char type;                      /* String, byte, short, int... */
	long mask;                      /* If non-zero, mask value */
	char opcode;                    /* Test magic value */
	union {
		long    num;            /* if a numeric type */
		char    *str;           /* if a string type */
	} value;
	char *str;                      /* Magic number description */
}
FM_MAGIC;

typedef struct
{
	char *buf;                      /* Malloced buffer */
	char *pattern;                  /* Filename regular expression */
	FM_MAGIC *magic;                /* Or magic number description */
	char *application;              /* Object's action */
	char *iconfile;                 /* Icon filename */
	Server_image icon;                  /* Icon */
	char *print_method;		/* Print method */
	char *rgb;			/* RGB value */
	u_char color;                   /* Icon foreground color */
	u_char image;			/* View contents? */
	char *doc_id;
	char *filter;
}
FM_BIND;

