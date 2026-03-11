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
#include <sys/stat.h>
#include <sys/dirent.h>
#include <stdio.h>
#include <fcntl.h>
#include "instb_types.h"
#include "instb_defs.h"
#include "instb_app.h"
#include "instb_category.h"
#include "instb_extern.h"
#include "instb_info_file.h"
#include "instb_errs.h"
#include "instb_strings.h"


/*
 * add_app
 *
 * Adds an application to the existing set of applications within the
 * current application directory
 *
 * 1. Allocates an entry in the application array Appls - alloc_app_ent()
 *
 * 2. Sets value of dirname in application array entry
 *
 * 3. Adds application to the correct category lists - parse_cat_line()
 *
 * 
 * Input parameters:
 * 	dirname - directory name corresponding to application
 *************************************************************************
 * One decision made here is not to save all of the application information
 * from the info file at this point. Instead, the remaining application
 * information is read in for the current application only, at the time
 * the current application is selected.
 * This is done as a space saver - the additional space needed to store
 * paths to executables and installation scripts is required only 
 * only for the current application.
 * The tradeoff is time. This will require the current application information
 * to be read in and its menu created each time an application is selected.
 * In many cases, the info file for the application should be cached, so
 * it will not be necessary to go to the CD-ROM.
 *
 * If this turns out to be too slow, then we'll bite the bullet on space
 * and read all of the information in for the application at the time
 * the application is added to the list.
 * The code as it is currently being written is more complex, and changing it
 * to work the other way should not be difficult.
 */
add_app(dirname)
char	*dirname;
{
	extern APP_INDEX alloc_app_ent();
	extern void	 add_app_to_cat();
	APP_INDEX	index;
	CAT_INDEX	cindex;
	APP_INDEX	app;

	if ((index = alloc_app_ent()) == INSTB_NOTOK) {
		display_error(INSTB_NOAPPSPACE);
		return(INSTB_NOTOK);
	}

	strcpy(Apps[index].dirname, dirname);


	/*
	 * Add to the used list
	 */
	app = Appused;
	Appused = index;
	Apps[index].uselist = app;

	/* Now parse the info file */
	parse_cat_line(index);

	/*
	 * Add application to category list  "all"
	 * Need to do this AFTER parse_cat_line because parse_cat_line
	 * determines the application name, which we need for
	 * sorting purposes in add_app_to_cat
	 */
	if((cindex = find_cat(INSTB_ALL)) == INSTB_NOTOK) {
#ifdef DEBUG
		fprintf(Outfile, "Cannot find category all\n");
#endif DEBUG
		display_error(INSTB_INTERNAL_ERROR);
		dump_cat_list();
		exit(1);
	}
	add_app_to_cat(index, cindex);

	return(INSTB_OK);
}

/*
 * alloc_app_ent
 * Allocates an entry from the application structure list
 * 
 * If there is no free entry, attempts to increase the size of the
 * application array, then allocate a free entry.
 *
 * Increasing the size of the application array involves
 * 1. Reallocating the category array with a new size
 * estimate (Mallocappl + MAXAPPL) if Appls is non-NULL.
 * If Apps is NULL, then do an initial allocation.
 *
 * 2. Placing new entries on the free list pointed to by Appfree
 *
 *
 * Returns
 * Index to entry allocated.
 * If size of array cannot be increased, returns INSTB_NOTOK
 */
APP_INDEX
alloc_app_ent()
{
	APP_INDEX	aindex;
	APP_INFO	*aptr;
	int		num_alloc;
	int		i;

	if(Appfree == INSTB_NOTINUSE) {
		
		/*
		 * Allocate new application array entries
		 */
		num_alloc = Mallocapps + APP_INCR;
		if (Mallocapps == 0) {
			if((aptr = (APP_INFO *)malloc(num_alloc *
			    (sizeof(APP_INFO)))) == NULL) {
				return(INSTB_NOTOK);
			}
		}
		else {
			if((aptr = (APP_INFO *)realloc(Apps, num_alloc *
			    (sizeof(APP_INFO)))) == NULL) {
				return(INSTB_NOTOK);
			}
		}
		Apps = aptr;
		/*
		 * Initialize application free list
		 */
		for (aindex = Mallocapps; aindex < num_alloc; aindex++) {
			Apps[aindex].uselist = aindex + 1;
		}
		/* First free application is first new entry allocated */
		Appfree = Mallocapps;
		/* Add APP_INCR to total count of categories */
		Mallocapps = num_alloc;
		Apps[Mallocapps - 1].uselist = INSTB_NOTINUSE;
	}

	/*
	 * At this point, we have at least one entry on the free list
	 */
	aindex =  Appfree;
	Appfree = Apps[Appfree].uselist;

	/* Initialize the allocated entry */
	for(i = 0; i < MAX_CATS_PERAPPL; i++) {
		Apps[aindex].catlist[i].cat_index = INSTB_NOTINUSE;
		Apps[aindex].catlist[i].next = INSTB_NOTINUSE;
		Apps[aindex].catlist[i].prev = INSTB_NOTINUSE;
		Apps[aindex].dirname[0] = NULL;
		Apps[aindex].name[0] = NULL;
	}
	Apps[aindex].icon[0] = NULL;
#ifdef XVIEW
	Apps[aindex].simage = NULL;
#endif XVIEW

	return(aindex);
	
}

/*
 * add_app_to_cat
 *
 * Takes as input an index of an application entry in array Apps
 * and an index of a category in array Cats.
 * Adds the application to the linked list of applications associated with
 * the category.
 * The list should be kept in sorted order based on the application name
 *
 * Input parameters:
 *	aindex - index of application in array Appl
 *	cindex - index of category in array Cats
 */
void
add_app_to_cat(aindex, cindex)
APP_INDEX	aindex;
CAT_INDEX	cindex;
{
	CAT_INDEX	i;
	CAT_INDEX	listent;
	APP_INDEX	next, tmp_index;
	char		addafter;
	short		len;
	int 		rc;

	/* Get free entry in catlist array for application */
	for (i = 0; i < MAX_CATS_PERAPPL; i++) {
		if (Apps[aindex].catlist[i].cat_index
		    == INSTB_NOTINUSE) {
			break;
		}
	}
	if (i == MAX_CATS_PERAPPL) {
	/*
	 * if we get to the end of the category list, then this application
	 * has too many categories associated with it
	 */
		display_error(INSTB_APP_IN_CATS);
#ifdef DEBUG
		fprintf(Outfile, "Can't add category %d\n to application %d\n",
		    cindex, aindex);
#endif DEBUG
		return;
	}

	/* Is this the first entry in the category list */
	if (Cats[cindex].app == INSTB_NOTINUSE) {
		Cats[cindex].app = aindex;
		Apps[aindex].catlist[i].next = INSTB_NOTINUSE;
		Apps[aindex].catlist[i].prev = INSTB_NOTINUSE;
		Apps[aindex].catlist[i].cat_index = cindex;
		len = strlen(Apps[aindex].name);
		if (len > Cats[cindex].maxlen)
			Cats[cindex].maxlen = len;
		Cats[cindex].numapps++;
		return;
	}

	/* search through the sorted category list for the right spot */
	next = Cats[cindex].app;
	addafter = 0;
	while((rc = strcmp(Apps[aindex].name, Apps[next].name)) > 0 ) {
		if((tmp_index = find_next_app_in_cat(next, cindex))
		    == INSTB_NOTINUSE) {
			addafter = 1;
			break;
		}
		next = tmp_index;
	}
	if(rc == 0) { /* Application has been added to category before */
		return;
	}
	Apps[aindex].catlist[i].cat_index = cindex;
	listent = find_cat_in_app(next, cindex);
	if(addafter == 0) {

		Apps[aindex].catlist[i].prev =
		    Apps[next].catlist[listent].prev;
		Apps[next].catlist[listent].prev = aindex;
		Apps[aindex].catlist[i].next = next;
		if (Apps[aindex].catlist[i].prev != INSTB_NOTINUSE) {
			listent = find_cat_in_app(Apps[aindex].catlist[i].prev,
			    cindex);
		    Apps[Apps[aindex].catlist[i].prev].catlist[listent].next
			    = aindex;
		}
		else {
			Cats[cindex].app = aindex;
		}
	}
	else {
		Apps[aindex].catlist[i].next =
		    Apps[next].catlist[listent].next;
		Apps[aindex].catlist[i].prev = next;
		Apps[next].catlist[listent].next = aindex;
		if (Apps[aindex].catlist[i].next != INSTB_NOTINUSE) {
			listent = find_cat_in_app(Apps[aindex].catlist[i].next,
			    cindex);
		Apps[Apps[aindex].catlist[i].next].catlist[listent].prev
			    = aindex;
		}
	}

	/* Now change the globals for the category */

	len = strlen(Apps[aindex].name);
	if (len > Cats[cindex].maxlen)
		Cats[cindex].maxlen = len;
	Cats[cindex].numapps++;
	return;
	
}
/*
 * init_app_array
 * Don't actually allocate and initialize the application array here.
 * Instead, initialize the list pointers
 *
 * Appfree = INSTB_NOTINUSE
 * Appused = INSTB_NOTINUSE
 * Apps =    NULL
 * Curapp.index = INSTB_NOTINUSE;
 * Mallocapps = 0;
 *
 * When an attempt is made to add the first application, alloc_app_ent will
 * allocate the necessary memory
 */

init_app_array()
{
	Appfree = INSTB_NOTINUSE;
	Appused = INSTB_NOTINUSE;
	Apps = NULL;
	Curapp.index = INSTB_NOTINUSE;
	Mallocapps = 0;
}

/*
 * clearall_apps
 *
 * Puts all of the used entries pointed to by Appused on the free list
 * Could call clear_app() for each entry, but this would take too much time
 * Instead, just clear them all out in one routine.
 * 
 * 1. Search to the end of the Appused list
 * Destroy all server images and set simage = NULL;
 * 2. Attach the front of the Appfree list to the back of the Appused list
 * 3. Set Appfree = Appused;
 * 4. Set Appused = INSTB_NOTINUSE
 */
clearall_apps()
{
	APP_INDEX	index, lastindex;

	/*
	 * If the used list is empty, then simply return
	 */
	if(Appused == INSTB_NOTINUSE) {
		return(INSTB_OK);
	}
	index = Appused;

	while(index != INSTB_NOTINUSE) {
		/* destroy server images */
		destroy_app_svr_image(index);
		lastindex = index;
		index = Apps[index].uselist;
	}
	Apps[lastindex].uselist = Appfree;
	Appfree = Appused;
	Appused = INSTB_NOTINUSE;

}

/*
 * clear_app
 */
/*
 * Only needed when application deletion is allowed
 * 1. Remove individual application from all category and used lists.
 *
 * 2. Fix forward and backward pointers for entries in category and used lists.
 *
 * 3. Clear all category pointers for this entry to INSTB_NOTINUSE
 *
 * 4. Place it on free list.
 *
 */
clear_app(index)
APP_INDEX	index;
{
}

/*
 * check_app()
 *
 * Given a directory entry under the Cad, checks if this directory
 * corresponds to an application.
 * In order for this directory to correspond to an application,
 * it must contain a file named INSTB_INFO_FILE at the top level.
 *
 * Input parameters:
 *	dirname: Directory entry name under Cad
 *
 * Returns:
 *	INSTB_OK	if the directory entry corresponds to an application
 *	INSTB_NOTANAPP	if the directory entry
 *			does not correspond to an application
 */
check_app(dirname)
char *dirname;
{
	struct stat buf;
	struct stat *bptr;
	char infopath[MAXPATHLEN + 1];

	bptr = &buf;
	if(stat(dirname, bptr) != 0) {
		return(INSTB_NOTANAPP);
	}

	/* Is dirname a directory */
	if(INSTB_S_ISDIR(bptr->st_mode)) {
		strcpy(infopath, dirname);
		strcat(infopath, INSTB_SLASH_STRING);
		strcat(infopath, INSTB_INFO_FILE);

		/* does the info file exist */
		if(check_read(infopath) == INSTB_OK)
			return(INSTB_OK);

	}
	return(INSTB_NOTANAPP);
		
}

/* 
 * clear_curapp
 *
 * This routine clears the Curapp structure.
 *
 * 1. index is set to INSTB_NOTINUSE
 * 2. select is set to INSTB_NOTINUSE
 * 3. All character arrays are NULL terminated in character position 0.
 */
clear_curapp()
{
	char	i;
	char	need_to_clean;
	short	row;
	short	col;
	char need_to_clear;

	if (Curapp.index != INSTB_NOTINUSE)  {
		row = Curapp.row;
		col = Curapp.col;
		need_to_clear = 1;
	}
	else
		need_to_clear = 0;
	Oldcurapp = Curapp.index;
	Curapp.index = INSTB_NOTINUSE;
	Curapp.select = INSTB_NOTINUSE;
	Curapp.arch = 0;
	Curapp.osrequired[0] = NULL;
	Curapp.version[0] = NULL;
	Curapp.company[0] = NULL;
	Curapp.row = INSTB_NOTINUSE;
	Curapp.col = INSTB_NOTINUSE;
	

	for(i = 0; i < NUMRUN; i++) {
		Curapp.runlist[i].name[0] = NULL;
		Curapp.runlist[i].menuname[0] = NULL;
		Curapp.runlist[i].rollingdemo = INSTB_AD;
	}
	for(i = 0; i < NUMINSTALL; i++) {
		Curapp.instlist[i].name[0] = NULL;
		Curapp.instlist[i].menuname[0] = NULL;
	}
	for(i = 0; i < NUMTEXT; i++) {
		Curapp.textlist[i].name[0] = NULL;
		Curapp.textlist[i].menuname[0] = NULL;
		Curapp.textlist[i].type =  INSTB_AT;
	}
	if (need_to_clear == 1) {
		set_curapp_items(INSTB_NOTINUSE, row, col);
	}
	Oldcurapp = INSTB_NOTINUSE;
	
}
/*
 * set_curapp
 *
 * Sets the Curapp structure to the application whose index is specified
 * on input.
 *
 * 1. Check if Curapp.index = aindex.
 *	-If yes, then
 * 	set Curapp.select = INSTB_INUSE
 * 2, call set_curapp_items to turn on the display of the current application
 *
 * Otherwise
 * 1. Call clear_curapp to clear out the old curapp values
 * 2. Set Curapp.index = aindex (input parameter)
 *    set Curapp.select = INSTB_INUSE
 *
 *
 * 3. Calls parse_info_curapp to get information about application
 * from its +info file
 *
 * 4. call set_curapp_items to turn on the display of the current application
 *
 * Input Parameters:
 *	aindex:	Application index
 */
set_curapp(aindex, row, col)
APP_INDEX	aindex;
short		row;
short		col;
{
	char i;


	if (check_display(row, col) == INSTB_NOTINUSE) {
#ifdef DEBUG
		fprintf(Outfile, "Specified current applcation is incorrect: aindex = %d, row = %d, col = %d\n", aindex , row, col);
#endif DEBUG
		display_error(INSTB_INTERNAL_ERROR);
		return;
	}
	if(aindex == Curapp.index) {
		Curapp.select = INSTB_INUSE;
	}
	else {
		/* Eliminate old fields from info file */
		clear_curapp();
		Curapp.select = INSTB_INUSE;
		Curapp.index = aindex;
		Curapp.curtext = INSTB_NOTINUSE;
		parse_info_curapp(&Curapp);
		Curapp.row = row;
		Curapp.col = col;
	}
	set_curapp_items(INSTB_INUSE, Curapp.row, Curapp.col);
}
/*
 * unset_curapp
 *
 * 
 * Turns off the selection of the current application Curapp
 * 
 *
 * 2. Set Curapp.select = INSTB_NOTINUSE
 *
 * 3. Call set_curapp_items to gray out the menus of the current application
 *    and change its color
 */
unset_curapp()
{
	if (Curapp.select == INSTB_INUSE) {
		Oldcurapp = Curapp.index;
		Curapp.select = INSTB_NOTINUSE;
		/* make properties selection unselectable */
		set_curapp_items(INSTB_NOTINUSE, Curapp.row, Curapp.col);
		Oldcurapp = INSTB_NOTINUSE;
	}
}
/*
 * find_next_app_in_cat()
 *
 * Searches through the catlist associated with the specified
 * application, until it finds the specified category.
 * Returns the "next" value of this catlist entry.
 * If it happens to be the last application in the list, the return
 * will be INSTB_NOTINUSE (-1)
 */
find_next_app_in_cat(aindex, cindex)
APP_INDEX	aindex;
CAT_INDEX	cindex;
{

	CAT_INDEX	i;

	for(i = 0; i < MAX_CATS_PERAPPL; i++) {
		if(Apps[aindex].catlist[i].cat_index == cindex) {
			return(Apps[aindex].catlist[i].next);
		}
	}

	/*
	 * If we get this far, then this application is not associated with the
	 * specified category. This is an error.
	 * Best way to handle it is to log it  and recalculate all of the
	 * current directory information.
	 */
#ifdef DEBUG
	fprintf(Outfile, "find_next_app_in_cat: Bad application entry - aindex= %d\n", aindex);
#endif DEBUG
	display_error(INSTB_INTERNAL_ERROR);
	dump_app_ent(aindex);
	exit(1);
}
/*
 * find_cat_in_app()
 *
 * Searches through the catlist associated with the current
 * application, until it finds the specified category.
 * Returns the index of this catlist entry.
 */
find_cat_in_app(aindex, cindex)
APP_INDEX	aindex;
CAT_INDEX	cindex;
{

	CAT_INDEX	i;

	for(i = 0; i < MAX_CATS_PERAPPL; i++) {
		if(Apps[aindex].catlist[i].cat_index == cindex) {
			return(i);
		}
	}

	/*
	 * If we get this far, then this application is not associated with the
	 * specified category. This is an error.
	 * Best way to handle it is to log it  and recalculate all of the
	 * current directory information.
	 */
#ifdef DEBUG
	fprintf(Outfile, "find_cat_in_app: Bad application entry - aindex= %d\n", aindex);
#endif DEBUG
	display_error(INSTB_INTERNAL_ERROR);
	dump_app_ent(aindex);
	exit(1);
}
init_curapp()
{
	Curapp.index = INSTB_NOTINUSE;
	Curapp.select = INSTB_NOTINUSE;
	Curapp.arch = 0;
	Curapp.osrequired[0] = NULL;
	Curapp.version[0] = NULL;
	Curapp.company[0] = NULL;
	Curapp.row = INSTB_NOTINUSE;
	Curapp.col = INSTB_NOTINUSE;
	Oldcurapp = INSTB_NOTINUSE;
}
