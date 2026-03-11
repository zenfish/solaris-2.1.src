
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
#include "instb_defs.h"
#include "instb_types.h"
#include "instb_app.h"
#include "instb_category.h"
#include "instb_extern.h"
#include "instb_errs.h"
#include "cli_strings.h"

/*
 * add_cat
 *
 *
 * Searches for category.
 * if category exists, returns index.
 * If category does not exist, 
 * Calls alloc_cat_ent() to allocate
 * and initialize a category entry.
 * Then adds the category
 * to the linked list of categories using add_cat_list.
 * Categories are placed in sorted order in list.
 *
 * Returns index number of category in list
 */
add_cat(category)
char 		*category;
{
	extern CAT_INDEX	alloc_cat_ent();
	CAT_INDEX index;
	CAT_INDEX nextcat;
	CAT_INDEX tmpnext;
	int rc;
	char addafter;


	if(Catused == INSTB_NOTINUSE) {
		/*
		 * Category does not exist. Allocate a category, and
		 * add it to this spot in the list
		 */
		if((index = alloc_cat_ent(category)) == INSTB_NOTOK) {
		/*
		 * Error recovery code - can't add any more categories.
		 */
			display_error(INSTB_NOCATSPACE);
			return(INSTB_NOTOK);
		}
		strcpy(Cats[index].name, category);
		Catused = index;
		Cats[index].prev = INSTB_NOTINUSE;
		Cats[index].next = INSTB_NOTINUSE;
		return(index);
	}
	else {
		nextcat = Catused;
		/*
		 * Find correct spot for category in sorted list
		 */
		addafter = 0;
		while((rc = strcoll(category, Cats[nextcat].name)) > 0) {
			tmpnext = Cats[nextcat].next;
			/*
			 * Are we at the end of the list
			 */
			if(tmpnext == INSTB_NOTINUSE) {
				addafter = 1;
				break;
			}
			nextcat = tmpnext;
		}
		if(rc == 0) {
			/* Found the same category again */
			return(nextcat);
		}
		/*
		 * Category does not exist. Allocate a category, and
		 * add it to this spot in the list
		 */
		if((index = alloc_cat_ent(category)) == INSTB_NOTOK) {
		/*
		 * Error recovery code - can't add any more categories.
		 */
			display_error(INSTB_NOCATSPACE);
			return(INSTB_NOTOK);
		}
		strcpy(Cats[index].name, category);
		/*
		 * Add before the nextcat?
		 */
		if(addafter == 0) {
			if (Cats[nextcat].prev != INSTB_NOTINUSE) {
				Cats[Cats[nextcat].prev].next = index;
			}
			else {
				Catused = index;
			}
			Cats[index].prev = Cats[nextcat].prev;
			Cats[nextcat].prev = index;
			Cats[index].next = nextcat;
		}
		else {
			if (Cats[nextcat].next != INSTB_NOTINUSE) {
				Cats[Cats[nextcat].next].prev = index;
			}
			Cats[index].next = Cats[nextcat].next;
			Cats[index].prev = nextcat;
			Cats[nextcat].next = index;
		}
		return(index);
	}
}

/*
 * alloc_cat_ent()
 * Allocates and initializes an entry from the category structure list
 * 
 * If there is no free entry, attempts to increase the size of the
 * category array, then allocate a free entry.
 *
 * Increasing the size of the category array involves
 * 1. Reallocating the category array with a new size
 * estimate (Malloccats + CAT_INCR) if Cats is non-NULL.
 * If Cats is NULL, then do the initial allocation.
 * 2. Placing new entries on the free list pointed to by Catfree
 *
 * To Initialize Cat entry:
 *	numapps = 0;
 *	maxlen = 0;
 *	app = INSTB_NOTINUSE;
 * Returns index to that entry.
 * If size of array cannot be increased, returns INSTB_NOTOK
 */
 
CAT_INDEX
alloc_cat_ent()
{
	CAT_INDEX	cindex;
	CATEGORY_INFO	*catptr;
	int		num_alloc;

	if(Catfree == INSTB_NOTINUSE) {
		
		/*
		 * Allocate new category array entries
		 */
		num_alloc = Malloccats + CAT_INCR;
		if (Malloccats == 0) {
			if((catptr = (CATEGORY_INFO *)malloc(num_alloc *
			    (sizeof(CATEGORY_INFO)))) == NULL) {
#ifdef DEBUG
				fprintf(Outfile, "Could not allocate %d items for category array\n", num_alloc);
#endif DEBUG
				display_error(INSTB_NOCATSPACE);
				return(INSTB_NOTOK);
			}
		}
		else {
			if((catptr = (CATEGORY_INFO *)realloc(Cats, num_alloc *
			    (sizeof(CATEGORY_INFO)))) == NULL) {
#ifdef DEBUG
				fprintf(Outfile, "Could not allocate %d items for category array\n", num_alloc);
#endif DEBUG
				display_error(INSTB_NOCATSPACE);
				return(INSTB_NOTOK);
			}
		}
		Cats = catptr;
		/*
		 * Initialize category free list
		 */
		for (cindex = Malloccats; cindex < num_alloc; cindex++) {
			Cats[cindex].next = cindex + 1;
		}
		/* First free category is first new entry allocated */
		Catfree = Malloccats;
		/* Add CAT_INCR to total count of categories */
		Malloccats = num_alloc;
		Cats[Malloccats - 1].next = INSTB_NOTINUSE;
	}

	/*
	 * At this point, we have at least one entry on the free list
	 */
	cindex =  Catfree;
	Catfree = Cats[Catfree].next;

	/* Initialize the allocated entry */
	Cats[cindex].numapps = 0;
	Cats[cindex].maxlen = 0;
	Cats[cindex].app = INSTB_NOTINUSE;
	Cats[cindex].next = INSTB_NOTINUSE;
	Cats[cindex].prev = INSTB_NOTINUSE;

	return(cindex);
}

/*
 * find_cat
 *
 * Takes as input a category name.
 * searches through linearly through the linked list of categories
 * for a match.
 * Returns the index of the matching category entry.
 * If no match is found, returns INSTB_NOTINUSE
 */
find_cat(category)
char 	*category;
{
	CAT_INDEX index;
	CAT_INDEX nextcat;
	int rc;
	char addafter;


	nextcat = Catused;
	/*
	 * Find category in sorted list
	 */
	while(nextcat != INSTB_NOTINUSE) {
		if ((rc = strcoll(category, Cats[nextcat].name)) == 0) {
			/*
			 * Found category
			 */
			return(nextcat);
		}
		if (rc > 0) {
			/* Not past sorted entry point for category */
			nextcat = Cats[nextcat].next;
		}
		else
			break;
	}
	return(INSTB_NOTINUSE);
}

/*
 * init_cat_array
 * Don't actually allocate and initialize the category array here.
 * Instead, initialize the list pointers
 *
 * Catfree = INSTB_NOTINUSE
 * Catused = INSTB_NOTINUSE
 * Cats  =    NULL
 * Curcat = INSTB_NOTINUSE;
 * Malloccats = 0;
 *
 * When an attempt is made to add the first category, alloc_cat_ent will
 * allocate the necessary memory
 */

init_cat_array()
{
	Catfree = INSTB_NOTINUSE;
	Catused = INSTB_NOTINUSE;
	Cats = NULL;
	Curcat = INSTB_NOTINUSE;
	Malloccats = 0;
}


/*
 * clearall_cats
 *
 * Puts all of the used entries pointed to by Catused on the free list
 * 
 * 1. Search to the end of the Catfree list
 * 2. Attach the front of the Catused list to the back of the Catfree list
 * 4. Set Catused = INSTB_NOTINUSE
 */ 
clearall_cats()
{
	CAT_INDEX	index, lastindex;

#ifdef DEBUG
	fprintf(Outfile, "Entering clearall_cats\n");
#endif DEBUG

/*
 * If the used list is empty, then simply return
 */
	if (Catused == INSTB_NOTINUSE)
		return;

	index = Catused;


	while(index != INSTB_NOTINUSE) {
		lastindex = index;
		index = Cats[index].next;
	}
	Cats[lastindex].next = Catfree;
	Catfree = Catused;
	Catused = INSTB_NOTINUSE;

	
}

/*
 * change_cat
 *
 * Change the Curcat
 *
 * 1. undisp_cat()
 *
 * 2. Curcat = newcat
 *
 * 3, disp_cat()
 *
 * Input parameters:
 *	newcat - index of the category to change to
 */
change_cat(newcat)
CAT_INDEX	newcat;
{
	if (newcat < 0 || newcat > Malloccats)  {
#ifdef DEBUG
		fprintf(Outfile, "Category %d is out of range. No change\n", newcat);
		display_error(INSTB_INTERNAL_ERROR);
#endif DEBUG
		return;
	}
	undisp_cat();
	Curcat = newcat;
	disp_cat();
}
