#ifndef lint
#define lint
static char sccsid [] = "@(#)font_prot.h 1.2 92/05/29 Sun Microsystems, Inc.";
#endif
/*
 * @(#) font_prot.h 4.1 92/05/07
 *
 */
/*
 *   -----------------------------------------------------------------
 *          Copyright (C) 1986,1991  Sun Microsystems, Inc
 *                      All rights reserved.
 *            Notice of copyright on this source code
 *            product does not indicate publication.
 *
 *                    RESTRICTED RIGHTS LEGEND:
 *   Use, duplication, or disclosure by the Government is subject
 *   to restrictions as set forth in subparagraph (c)(1)(ii) of
 *   the Rights in Technical Data and Computer Software clause at
 *   DFARS 52.227-7013 and in similar clauses in the FAR and NASA
 *   FAR Supplement.
 *   -----------------------------------------------------------------
 */

/*
 * font_prot.h  --  Data structures for font protection scheme for NeWSPrint
 *
 */

#define MAX_SDS				1024
#define MAX_FONTS			1024
#define MAX_PRINTERS			20
#define NUM_DIGITS_IN_MAX_PRINTERS	2

#define LIC_OFF			'0'
#define PRINTER_LIC_ON	'1'
#define SCREEN_LIC_ON	'2'
#define PATH_PROT_ON	'4'
#define XP_LIC_ON	'8'
#define LIC_DIR			"/var/spool"

#define ROOTUID			0
#define DAEMONUID		1

/* Return values */
#define SORRY	 -1
#define NOERROR	  0
#define SUCCEEDED 1
#define AT_EOF	  1
#define NO_MEM	  2


static char fontlicenses[] = "fontlicenses";
static char printer_valid[] = "printer_validation";
static char whitespace[] = " \t\n";
static char eol[] = "\n";

typedef unsigned	char STR, *PSTR, **PPSTR;

typedef struct
	{
	PSTR	font_name;
	int	no_of_licenses;
	} font_licenses;

typedef struct
	{
	PSTR	spool_dir;
	PSTR	spool_tag;
	} spool_rec;

typedef struct
	{
	int		no_of_sds;
	spool_rec	spool_info[MAX_PRINTERS];
	} sd_struct;

typedef struct
	{
	PSTR	font_name;
	PSTR	spool_tag[MAX_PRINTERS];
	} font_struct;

#define geterror(a)		errors[(a)]
#define getfl_error(b)		fl_errors[(b)]
#define getfl_instr(c)		fl_instruct[(c)]

#define USAGE_MESSAGE		0
#define CANT_OPEN_FILE		1
#define NO_MATCH		2
#define PV_PROB			3

/* Error messages for fl.c */
#define USAGE                   0
#define BE_ROOT                 1
#define PW_TOO_LONG             2
#define PW_TOO_SHORT            3
#define CANT_WRITE_TO_FILE      4
#define ROOT_OWNERSHIP          5
#define CHECK_PERMISSIONS       6
#define LOCAL_MOUNT_1           7
#define LOCAL_MOUNT_2           8
#define LOCAL_MOUNT_3           9
#define NO_FONTNAMES            10
#define WRITE_ERROR             11
#define BAD_INSTALL_DIR         12
 
/* User Instructions for fl.c */
#define ENTER_PW                0
#define PW_LIMIT                1


extern char	*errors[], *fl_errors[], *fl_instruct[];
extern int	fl_setpos(), fl_read();
extern PSTR	build_filename();
extern long	fl_geteof();
extern PSTR	spacepast();
extern char	*sls_get_host_id(); 

