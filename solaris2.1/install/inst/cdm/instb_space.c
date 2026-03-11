
/*      Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved.
        Sun considers its source code as an unpublished, proprietary
        trade secret, and it is available only under strict license
        provisions.  This copyright notice is placed here only to protect
        Sun in the event the source is deemed a published work.  Dissassembly,
        decompilation, or other means of reducing the object code to human
        readable form is prohibited by the license agreement under which
        this code is provided to the user or company in possession of this
        copy.

        RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the 
        Government is subject to restrictions as set forth in subparagraph 
        (c)(1)(ii) of the Rights in Technical Data and Computer Software 
        clause at DFARS 52.227-7013 and in similar clauses in the FAR and 
        NASA FAR Supplement.
 */

/*
 * space.c
 *
 * Definition of Global Variables
 * 
 */
#include <sys/types.h>
#include "instb_types.h"
#include "instb_defs.h"
#include <stdio.h>
#include "instb_app.h"
#include "instb_category.h"

/* Version number for tool */
char	*Instb_version = INSTB_VERSION;

/* Pointer to malloced array of categories */

CATEGORY_INFO	*Cats;

/* Head of Category free list */
CAT_INDEX		Catfree;

/* Head of Category used list */
CAT_INDEX 		Catused;

/* Number of allocated category entries */
CAT_INDEX		Malloccats;

/* Index of Current Category */
CAT_INDEX		Curcat;

/* Index of category selected from list */
CAT_INDEX		Catselected;



/* Pointer to malloced array of applications */
APP_INFO	*Apps;


/* Number of allocated application entries */
APP_INDEX		Mallocapps;

/* Head of Application free list */
APP_INDEX		Appfree;

/* Head of Application used list */
APP_INDEX 		Appused;

/* Current Application */
CURAPP		Curapp;
CURAPP		*Curapp_ptr;

/* old current application */
APP_INDEX	Oldcurapp;


/* Path of the current application directory */
char		Cad[MAXPATHLEN + 1];
char		Prevcads[NUMDIR][MAXPATHLEN + 1];
char 		Printdir[MAXPATHLEN + 1];


/* Version of InstallTool */
char		Instbversion[MAXCHAR];


DISP_ARRAY	*Disp_array;
APP_INDEX	Endrow;
APP_INDEX	Endcolumn;
APP_INDEX	Maxcolumn = MAXNUMCOLUMN - 1;
APP_INDEX	Maxrow = MAXNUMROW - 1;

#ifdef DEBUG
/* Output file for debugging */
FILE		*Outfile;
#endif DEBUG

/* Indicates that initialization has been completed */
char Init_done;

/* Startup directory for tool */
char Startdir[MAXPATHLEN + 1];

/* Pointer to name of Openwindows env variable */
char *Openwinhome;

/* Pointer to name of Installtool env variable */
char *Installtooldir;

uid_t	Uid;
gid_t	Gid;

/* Row and Column Screen Space allocated for each application */
int	Row_incr;
int	Column_incr;

int	Use_toc;
FILE 	*Gfptr;

/* Indicates that an installation is going on */
int	Inst_pid;
