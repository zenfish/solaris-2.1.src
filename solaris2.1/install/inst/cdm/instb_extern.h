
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
 * instb_extern.h
 *
 * List of externals that don't pertain to xview
 */
 
#include <stdio.h>

extern char *Instb_version;
extern FILE *Outfile;
extern CATEGORY_INFO		*Cats;
extern CAT_INDEX		Catfree;
extern CAT_INDEX 		Catused;
extern CAT_INDEX		Malloccats;
extern CAT_INDEX		Curcat;
extern CAT_INDEX		Catselected;

extern APP_INFO			*Apps;
extern APP_INDEX		Oldcurapp;
extern APP_INDEX		Mallocapps;
extern APP_INDEX		Appfree;
extern APP_INDEX 		Appused;
extern CURAPP			Curapp;
extern CURAPP			*Curapp_ptr;


extern char		Cad[];
extern char		Prevcads[][MAXPATHLEN + 1];

extern char		Instbversion[];

extern APP_INDEX	Endrow;
extern APP_INDEX	Endcolumn;
extern APP_INDEX	Maxcolumn;
extern APP_INDEX	Maxrow;

extern	char 		Init_done;


extern DISP_ARRAY	*Disp_array;
extern char		Startdir[];
extern char 		Printdir[];

extern char		*Openwinhome;
extern char		*Installtooldir;
extern uid_t		Uid;
extern gid_t 		Gid;

extern int		Row_incr;
extern int		Column_incr;

extern int		Use_toc;
extern FILE		*Gfptr;

extern int		Inst_pid;

extern int		Forcenotoc;
