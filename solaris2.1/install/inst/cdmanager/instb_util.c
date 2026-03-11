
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

#include <sys/types.h>
#include <sys/dirent.h>
#include <stdio.h>
#include <sys/stat.h>
#include <fcntl.h>
#include "instb_types.h"
#include "instb_defs.h"
#include "instb_app.h"
#include "instb_category.h"
#include "instb_extern.h"
#include "instb_info_file.h"
#include "instb_errs.h"
#include "instb_strings.h"

extern FILE *Outfile;

usage()
{
	fprintf(stderr, "\n%s\n", MSG1);
}

/* Dump data on each category */
dump_cat_list()
{
#ifdef DEBUG
	int i;

	for (i = 0; i < Malloccats; i++) {
		fprintf(Outfile, "Cats Index = %d\n", i);
		fprintf(Outfile, "Category %s\n", Cats[i].name);
		fprintf(Outfile, "Previous: %d\n", Cats[i].prev);
		fprintf(Outfile, "Next: %d\n", Cats[i].next);
		fprintf(Outfile, "first app = %d\n\n", Cats[i].app);
	}
#endif DEBUG
}

/* Dump data on each application */
dump_app_list()
{
#ifdef DEBUG
	extern FILE *fp;
	int i, j;
    for(j = 0; j < Mallocapps; j++) {
	fprintf(Outfile, "Apps Index = %d\n", j);
	fprintf(Outfile, "Directory %s\n", Apps[j].dirname);
	fprintf(Outfile, "Name %s\n", Apps[j].name);
	
	fprintf(Outfile, "Category     Previous     Next\n");
	for (i = 0; i < MAX_CATS_PERAPPL; i++) {
	
		fprintf(Outfile, "%5d         %5d        %5d\n\n",
Apps[j].catlist[i].cat_index, Apps[j].catlist[i].prev, Apps[j].catlist[i].next);
	}
    }
#endif DEBUG
}
/* Dump data on single app */
dump_app_ent(index)
APP_INDEX	index;
{
#ifdef DEBUG
	extern FILE *fp;
	int i;
	fprintf(Outfile, "Apps Index = %d\n", index);
	fprintf(Outfile, "\nDirectory %s\n", Apps[index].dirname);
	fprintf(Outfile, "Name %s\n", Apps[index].name);
	
	fprintf(Outfile, "Category     Previous     Next\n");
	for (i = 0; i < MAX_CATS_PERAPPL; i++) {
	
		fprintf(Outfile, "%5d         %5d        %5d\n",
Apps[index].catlist[i].cat_index, Apps[index].catlist[i].prev, Apps[index].catlist[i].next);
	}
	fprintf(Outfile, "Next used(free) = %d\n", Apps[index].uselist);
	fprintf(Outfile, "Icon file %s\n\n", Apps[index].icon);
#endif DEBUG
}

/*
 * Check if file should be executable by user running program
 */
check_exec(filepath)
char *filepath;
{
        struct stat buf;
	short who;

        if (stat(filepath, &buf) != 0) {
                return(INSTB_NOTOK);
        }
	if (buf.st_uid == Uid)
		who = S_IXUSR;
	else if (buf.st_gid == Gid)
		who = S_IXGRP;
	else
		who = S_IXOTH;

	if (Uid == 0) /* Superuser */
		who = S_IXUSR | S_IXGRP | S_IXOTH;
	
        if (!INSTB_S_ISREG(buf.st_mode) || ((buf.st_mode & who) == 0) )
                return(INSTB_NOTOK);
	else
		return(INSTB_OK);
}
/*
 * Check if file should be readable by user running program
 */
check_read(filepath)
char *filepath;
{
        struct stat buf;
	short who;

        if (stat(filepath, &buf) != 0) {
                return(INSTB_NOTOK);
        }
	if (Uid == 0) /* Superuser */
		return(INSTB_OK);

	if (buf.st_uid == Uid)
		who = S_IRUSR;
	else if (buf.st_gid == Gid)
		who = S_IRGRP;
	else
		who = S_IROTH;

	
        if (!INSTB_S_ISREG(buf.st_mode) || ((buf.st_mode & who) == 0) )
                return(INSTB_NOTOK);
	else
		return(INSTB_OK);
}
