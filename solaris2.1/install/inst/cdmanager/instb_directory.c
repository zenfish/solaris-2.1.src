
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
#include <dirent.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <errno.h>
#include <stdio.h>
#include "instb_defs.h"
#include "instb_types.h"
#include "instb_category.h"
#include "instb_app.h"
#include "instb_errs.h"
#include "instb_extern.h"
#include "instb_strings.h"
#include "instb_info_file.h"
/*
 * set_cad()
 *
 * Sets the value of the new CAD, and causes all of the underlying structures
 * to be changed
 * 
 * Set the value of Cad to newcad (input parameter).
 * 
 * 0. Add the category "all" to the array of categories as entry 0.
 * this entry should not be part of the sorted list of used categories
 *
 * 1. For each directory under Cad, check whether it is an
 * application directory by calling check_app().
 *
 * 2. If the directory is an application, then call add_app(dirname) to add
 * the application to the list of applications
 * 
 * 3. Set the current category index Curcat to display "all"
 *
 * 4. Calls add_cat_list to add all of the categories to the scrolling
 * list of categories
 *
 * 5. Call disp_cat to display the applications in the current category
 * 6. Sets value of instb_base_objects.curdrctry_msg = newcad, thus displaying
 * the new Cad on the screen.
 *
 * Input parameters:
 *	newcad: pointer to new Cad name
 */


set_cad(newcad, dirp)
char 	*newcad;
DIR	*dirp;
{
	extern FILE *fopen();
	extern struct dirent *readdir();
	struct dirent	*dptr;
	struct stat buf;
	struct stat *bptr;
	char infopath[MAXPATHLEN + 1];
	char dirname[MAXPATHLEN];
	int len;


#ifdef DEBUG
	fprintf(Outfile, "Entered set_cad. New cad is %s\n", newcad);
#endif DEBUG

	/* Set the new Cad */
	strcpy(Cad, newcad);
	

	/* Add the category "all" */
	add_cat(INSTB_ALL);


	bptr = &buf;
#ifdef TESTIT2
	strcpy(infopath, "/home/dobbs/jdk/octopus/nextcdmanager/_infotoc");
#else
	strcpy(infopath, Cad);
	strcat(infopath, INSTB_SLASH_STRING);
	strcat(infopath, INSTB_INFO_TOC);
#endif TESTIT2
	Use_toc = 0;
	if(Forcenotoc == 0) {
		if(stat(infopath, bptr) == 0) {

			if(INSTB_S_ISREG(bptr->st_mode)) {
				/* does the info file exist */
				if((Gfptr = fopen(infopath, "r")) != NULL) {
#ifdef DEBUG
					fprintf (Outfile, "Using Toc\n");
#endif DEBUG
					Use_toc = 1;
					while ((parse_dir_line(dirname))
					    == INSTB_OK)
						add_app(dirname);
					fclose(Gfptr);
				}
			}
		}
	}

	/* search through the directory entries for applications */
	if (Use_toc == 0) {
#ifdef DEBUG
		fprintf (Outfile, "Not Using Toc\n");
#endif DEBUG
#ifdef SVR4
		while ( (int)(dptr = readdir(dirp)) > 0) {
#else
		while ((dptr = readdir(dirp)) > 0) {
#endif
			/* get rid of "." and ".." */
			if ((strcmp(dptr->d_name, DOT) == 0) ||
		    	(strcmp(dptr->d_name, DOTDOT) == 0))
				continue;
	
			/* check if directory entry is an application */
			if(check_app(dptr->d_name) == INSTB_NOTANAPP)
				continue;
	
		if (Init_done == 0) {
			fprintf(stdout, "%s", INSTB_INIT_STRING);
		}
			/* Add the application */
			if (add_app(dptr->d_name) != INSTB_OK) {
				break;
			}
		}
		if (dptr != 0) {
#ifdef DEBUG
			perror("set_cad: getdents");
#endif DEBUG
			display_error(INSTB_INTERNAL_ERROR);
			exit(1);
		}
	}

	/* Want to first display the category "all" */
	Curcat = find_cat(INSTB_ALL);
	if(Curcat < 0) {
		/*
		 * If we can't find "all", we have an error in our list -
		 * We should try to rebuild it
		 * for now, simply dump error and category list to an error log
		 * then exit
		 */
#ifdef DEBUG
		fprintf(Outfile, "Set_cad can't find category all\n");
#endif DEBUG
		display_error(INSTB_INTERNAL_ERROR);
		dump_cat_list();
		exit(-1);
	}

	add_cat_list();
	disp_cat();
	/*
	 * Now display the Cad message
	 */
	disp_cadmsg();
	return(INSTB_OK);

}

/*
 * clear_cad()
 *
 * Called to eliminate the tracking of the current Cad
 *
 * 1. Calls clear_curapp() to clear the entry for the Current application
 * Curapp.
 *
 * 2. Calls clearall_apps to put the applications on the free list
 *
 * 3. Calls undisp_cat to clear the display of the current category
 *
 * 4. Calls clear_cat_list to remove all categories from the
 *    scrolling list of categories
 * 5. Calls clearall_cats to put the categories on the free list 
 */
clear_cad()
{
#ifdef DEBUG
	fprintf(Outfile, "Entered clear_cad\n");
#endif DEBUG
	undisp_cat();

	clearall_apps();

	clear_cat_list();

	clearall_cats();
#ifdef DEBUG
	fprintf(Outfile, "Exited clear_cad\n");
	dump_cat_list();
	dump_app_list();
#endif DEBUG
	/* Null out the Cad */
	strcpy(Cad, "");


}

/*
 * change_cad()
 *
 * Used to change to a new Current Application Directory (Cad).
 *
 * Takes as input the name of a new directory.
 * 1. Checks if this new directory actually exists. If it does not
 * exist, then the Cad is not changed and it returns.
 *
 * 2. If the new directory does exist, calls clear_cad() to clear away the
 * old category information
 *
 * 3. Call set_cad(newdir) to display information for the new Cad.
 *
 * Input parameters:
 *	newdir: pointer to proposed new Cad name
 */
change_cad(nc)
char	*nc;
{

	extern DIR	*opendir();
	extern struct dirent *readdir();
	struct dirent	*dptr;
	struct stat	buf;
	struct stat	*bufptr;
	DIR		*dirp;
	int 		rc;
	char		oldcad[MAXPATHLEN];
	char		newcad[MAXPATHLEN];
	char		newwd[MAXPATHLEN];
	static 		int level = 0;

/*
 * Handle receipt of relative path
 * Assume relative path if first character is not a slash
 * If a relative path is received, then we want to make 
 * this path relative to the Current Cad
 */

#ifdef DEBUG
	fprintf(Outfile, "Entered change_cad, path = %s\n", nc);
#endif
	/* Nothing to change? */
	if (strlen(nc) == 0)
		return(INSTB_OK);
	if (Init_done != 0) {
		if (nc[0] != INSTB_SLASH_CHAR) {
			strcpy(newcad, Cad);
			strcat(newcad, INSTB_SLASH_STRING);
			strcat(newcad, nc);
		}
		else {
			strcpy(newcad, nc);
		}
	}

	else {
		strcpy(newcad, nc);
	}

#ifdef DEBUG
	fprintf(Outfile, "New directory = %s\n", newcad);
#endif

	if ((rc = stat(newcad, &buf)) != 0) {
		switch(errno) {

			case ENOTDIR:
			case ENOENT:
			case ENAMETOOLONG:
			case EACCES:
#ifdef DEBUG
	fprintf(Outfile, "Error on stat is %d\n", errno);
#endif DEBUG
				display_error(INSTB_INVALID_DIR);
				return(INSTB_NOTOK);
			default:
#ifdef DEBUG
				perror("change_cad: Error when attempting to access new directory");
				display_error(INSTB_ACCESS_DIR);
#endif DEBUG
				return(INSTB_NOTOK);
		}
	}

	/* Is it a directory */
	if (!INSTB_S_ISDIR(buf.st_mode)) {
#ifdef DEBUG
		fprintf(Outfile, "%s Not a directory\n", newcad);
#endif DEBUG
		display_error(INSTB_INVALID_DIR);
		return(INSTB_OK);
	}
	/* Get file pointer  for newcad */
	if((dirp = opendir(newcad)) == 0) {
		/*
		 * Can't open this directory. May want to do
		 * different things based on errno. Add later
		 */
#ifdef DEBUG
		fprintf(Outfile, "Cannot open directory %s. Error %d\n",
		    newcad, errno);
#endif DEBUG
		display_error(INSTB_ACCESS_DIR);
		return (INSTB_NOTDIR);

	}

	if(chdir(newcad) < 0) {
#ifdef DEBUG
		fprintf(Outfile, "Cannot change to directory %s. Error %d\n",
		    newcad, errno);
#endif DEBUG
		display_error(INSTB_ACCESS_DIR);
		closedir(dirp);
		return(INSTB_NOTOK);
	}
	/* We have a directory */
#ifdef SVR4
	if(getcwd(newwd, MAXPATHLEN) == NULL) {
#else
	if(getwd(newwd) == 0) {
#endif
#ifdef DEBUG
		fprintf(Outfile, "instb_init: cannot get working directory for newcad %s. Error = %d\n", newcad, errno);
#endif DEBUG
		display_error(INSTB_ACCESS_DIR);
		exit(1);
	}

	/* Are we actually changing to a new directory */
	if (strcmp(Cad, newwd) == 0) {
		closedir(dirp);
		return(INSTB_OK);
	}

	strcpy(oldcad, Cad);
	/* Do we have an existing Cad */
	if (strlen(Cad) != 0 ) {
		clear_cad();
	}

	if((rc = set_cad(newwd, dirp)) != INSTB_OK) {

	/*
	 * Print out error message concerning attempt to
	 * switch to new directory
	 */
#ifdef DEBUG
		fprintf(Outfile, "Cannot switch to new directory %s\n", newcad);
#endif DEBUG
		display_error(INSTB_CHANGE_DIR);
		if (level == 1) {
			/* Only want to switch back once */
			exit(1);
		}
		else
			level++;
			
		if (change_cad(oldcad) != INSTB_OK) {
#ifdef DEBUG
			fprintf(Outfile, "Could not reset back to old directory. Exiting\n");
#endif DEBUG
			exit(1);
		}
	}

	level = 0;
	closedir(dirp);
	if ((strcmp(oldcad, &(Prevcads[REALREALOLDCAD][0])) != 0) &&
	    (strcmp(oldcad, &(Prevcads[REALOLDCAD][0])) != 0) &&
	    (strcmp(oldcad, &(Prevcads[OLDCAD][0])) != 0)) {
		strcpy(&(Prevcads[REALREALOLDCAD][0]),
		    &(Prevcads[REALOLDCAD][0]));
		strcpy(&(Prevcads[REALOLDCAD][0]), &(Prevcads[OLDCAD][0]));
		strcpy(&(Prevcads[OLDCAD][0]), oldcad);
	}
	return(INSTB_OK);

}
