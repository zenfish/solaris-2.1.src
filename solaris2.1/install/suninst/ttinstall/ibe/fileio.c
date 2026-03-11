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

#ident  "$SunId:"

#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/param.h>
#include <locale.h>
#include "functions.h"

FILE * softfile;
FILE	*status_file;

int 
opensoft(Product * prod)
{
	char entry[MAXPATHLEN];

	sprintf(entry, "%s/var/sadm/softinfo", get_inst_bdir());

	/* check for existence of /var/sadm/softinfo directory */
	if(!(access(entry, X_OK)) == EXIT_SUCCESS) {
		if(!(create_dir(entry)) == EXIT_SUCCESS) {
#ifdef DEBUG
			write_status(
			gettext("Error creating softinfo directory"), NULL);
#endif
			return(ERROR);
		}
	} 

	sprintf(entry, "%s/var/sadm/softinfo/%s_%s", get_inst_bdir(), 
						prod->name, prod->version);
	if((softfile = fopen(entry, "a")) == NULL) {
#ifdef DEBUG
		write_status(gettext("Open failed on %s"), entry);
#endif
		softfile = (FILE *)NULL;
		return(ERROR);
	}

	sprintf(entry, "OS=%s\n", prod->name);
	fprintf(softfile, entry);
	sprintf(entry, "VERSION=%s\n", prod->version);
	fprintf(softfile, entry);

	return(NOERR);
}


void
closesoft()
{
	fclose(softfile);
}



void
write_copyright(Product * cur_prod)
{

	char	copyright[MAXPATHLEN+5];
	int c;
	FILE *fp;
	char buf[BUFSIZ + 1];

	/* clears the screen before printing copyright */
	system("clear");

	/* Print copyright for product to stdout and status file */
	sprintf(copyright, "%s/%s/install/copyright", cur_prod->pkgdir, 
					cur_prod->pkgs->info->pkg_dir);
	if((fp = fopen(copyright, "r")) == NULL) {
		write_status(gettext("Could not display copyright"), 
							(char *)NULL);
	} else {
		while (fgets(buf, BUFSIZ, fp)) {
			fputs(buf, stdout);
			fputs(buf, status_file);
		}
	}

}


short
open_status_file(char * file_name, FILE *restart_fp)
{
        if ((status_file=fopen(file_name,"a"))==(FILE *)NULL) {
                status_file = stderr;
		return(ERROR);
        }
        /* We want our writes to be O_SYNC */
        setbuf(status_file,(char *)NULL);

	/* setup for restart */
	fprintf(restart_fp, "rm %s\n",file_name);
	fflush(restart_fp);

	return(NOERR);
}

void
close_status_file()
{
	fclose(status_file);
	status_file = stderr;
}


/*
 * write status message to local status file
 */
void
write_status(char * s1, char * s2)
{
        char status_line[MAXPATHLEN];
 
        if (!s2) 
        	sprintf(status_line, s1);
        else
        	sprintf(status_line, s1, s2);

	if(status_file != stderr) 
        	fprintf(status_file, "%s\n", status_line);
	printf("%s\n", status_line);

}


int
write_release(Product * prod)
{
	FILE * fp;
	char entry[MAXPATHLEN];

        /* check for existence of /var/sadm/softinfo directory */
        sprintf(entry, "%s/var/sadm/softinfo", get_inst_bdir());
        if(!(access(entry, X_OK)) == EXIT_SUCCESS) {
                if(!(create_dir(entry)) == EXIT_SUCCESS) {
                        return(ERROR);
                }
        }

        sprintf(entry, "%s/var/sadm/softinfo/INST_RELEASE", get_inst_bdir());
	if((fp = fopen(entry, "w")) == NULL)
		return(ERROR);
	
	sprintf(entry, "OS=%s\n", prod->name);
        fprintf(fp, entry);
	sprintf(entry, "VERSION=%s\n", prod->version);
        fprintf(fp, entry);

	fclose(fp);
	return(NOERR);
}


/*
 * Get/set name of current admin file.  This
 * is used during pkgadd/pkgrm.  Set if argument
 * is non-null, get if null.  Returns name of
 * current filename.
 */
char *
admin_file(char *filename)
{
	static char adminfile[MAXPATHLEN+1];

	if (filename != (char *)NULL)
		strcpy((char *)adminfile, filename);
	if (adminfile[0] == '\0')
		return ((char *)NULL);
	return ((char *)adminfile);
}


/*
 * Store admin file data in specified or current
 * admin file.  2nd argument controls whether file
 * to be written is configuration or admin file.
 */
int
admin_write(char *filename, Admin_file * admin)
{
	FILE	*fp;
	static char tmpname[] = "/tmp/pkgXXXXXX";

	if (filename == (char *)NULL) {
		(void) mktemp(tmpname);
		if (tmpname[0] == '\0')
			return (ERROR);
		filename = tmpname;
	}

	fp = fopen(filename, "w");
	if (fp == (FILE *)0)
		return (ERROR);

	fprintf(fp, "mail=%s\n", admin->mail);
	fprintf(fp, "instance=%s\n", admin->instance);
	fprintf(fp, "partial=%s\n", admin->partial);
	fprintf(fp, "runlevel=%s\n", admin->runlevel);
	fprintf(fp, "idepend=%s\n", admin->idepend);
	fprintf(fp, "rdepend=%s\n", admin->rdepend);
	fprintf(fp, "space=%s\n", admin->space);
	fprintf(fp, "setuid=%s\n", admin->setuid);
	fprintf(fp, "conflict=%s\n", admin->conflict);
	fprintf(fp, "action=%s\n", admin->action);
	fprintf(fp, "basedir=%s\n", admin->basedir);
	
	(void) fclose(fp);
	/* set pointer to adminfile for future use */
	if(admin_file(filename) == NULL) 
		return(ERROR);
	return (NOERR);
}

