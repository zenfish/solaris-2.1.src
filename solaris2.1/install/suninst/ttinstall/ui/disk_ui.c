/*
 * Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved. Sun
 * considers its source code as an unpublished, proprietary trade secret, and
 * it is available only under strict license provisions.  This copyright
 * notice is placed here only to protect Sun in the event the source is
 * deemed a published work.  Dissassembly, decompilation, or other means of
 * reducing the object code to human readable form is prohibited by the
 * license agreement under which this code is provided to the user or company
 * in possession of this copy.
 * 
 * RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the Government
 * is subject to restrictions as set forth in subparagraph (c)(1)(ii) of the
 * Rights in Technical Data and Computer Software clause at DFARS 52.227-7013
 * and in similar clauses in the FAR and NASA FAR Supplement.
 */

#ifndef lint
#ident "@(#)disk_ui.c 1.15 92/08/24"
#endif

#include <stdio.h>
#include <curses.h>
#include <string.h>
#include <libintl.h>
#include <sys/param.h>
#include "install.h"
#include "tty_ui.h"
#include "disk.h"
#include "disk_ui.h"

/*
 * exported functions:
 * 
 * do_disks() - entry point to the user interface for configuring disks.
 * get/set_disk() - exported for qinstall.c
 */

void            do_disks(void);
void            set_disk_list(struct disk *list);
struct disk    *init_disk_list(void);

/*
 * forward declarations for local functions:
 */
static int      edit_disk(Disk * disk);
static int      exit_edit(void);
static int      update_field(Field f, int fld, Disk * disk);
static int      show_disks(Disk * disks);
static void     show_disk_config_prompt(void);
static void     clear_disk_config_prompt(void);
static void     show_slices(Disk * disk);
static void     config_disk(Disk * disk);
static void     unconfig_disk(Disk * disk);
static void     set_field_values(Disk * disk);
static void     disk_menu(Disk * disks);
static void     show_disk_option_prompt(int ndisks);
static Disk    *get_disk_array(void);
static void     init_disk_array(struct disk *disk_list);
static char    *edit_partition_err_msg(int err);
static char    *set_freehog_err_msg(int err);

/*
 * local globals...
 * 
 * `allocs' is an array of possible starting allocations for the user to choose
 * from.
 * 
 * `freehogs' is an array of possible freehog slice numbers for the user to
 * choose from.
 * 
 * `disk_ids' is the list of legal disk identifiers on the menu of disks.
 * 
 */

#define	NALLOCS		4
static char    *allocs[NALLOCS] = {
    "None",			/* D_NONE */
    "Default",			/* D_DEFAULT */
    "Existing",			/* D_EXISTING */
    ""	                        /* D_SAVED */
};

#define	NHOGS		10
static char    *freehogs[NHOGS] = {
    "0",
    "1",
    "2",
    "3",
    "4",
    "5",
    "6",
    "7",
    "None",
    "-1"
};

#define	NUNITS		5
static char    *units[NUNITS] = {
    "Mbytes",
    "Kbytes",
    "Blocks",
    "Cylinders",
    "Bytes"
};

/*
 * these are the exit status possiblilities from edit_disk() and exit_edit()
 */
#define UNDO 		0
#define AGAIN 		1
#define SAVE_AND_EXIT 	2

/*
 * two different data structures for tracking the disks
 * attached to this system.
 *
 * 'disk_head' is the first element on a linked list of disks returned 
 *  from the disk library. 
 *
 * 'disk_array` is the data structure used by the disk UI code.
 *	each element of the array contains a pointer to an element
 *	on the 'disk' list and a status value for that disk.
 *	status lets us put up rudimentary status information
 *	about each disk on the disk menu.
 *
 */
  
static struct disk    *disk_head = (struct disk *) NULL;

struct disk *init_disk_list(void)
{
    if (disk_head == (struct disk *) NULL)
    {
#ifdef DISKDEBUG
	disk_head = _load_disks();
#else
	disk_head = find_disks();
#endif
	set_disk_list(disk_head);
    }
    
    return(disk_head);
}

void set_disk_list(struct disk *list)
{
    disk_head = list;
    init_disk_array(disk_head);
}

static Disk     disk_array[26];

void init_disk_array(struct disk *disk_list)
{
	static int init = FALSE;
	int ndisks;
	
	if (init == FALSE) {
	     for (ndisks = 0;
  	         disk_list && disk_name(disk_list) != (char *) NULL 
	                   && ndisks < 26;
	         disk_list = next_disk(disk_list), ndisks++)
	     {
	         disk_array[ndisks].dinfo = disk_list;
	         disk_array[ndisks].status = UNMODIFIED;
	     }
	     
	     init = TRUE;
	}
}

Disk *get_disk_array(void)
{
	return(disk_array);
}

/*
 * Acutal UI stuff follows: -------------------------------------------
 */
 
#define NO_DISKS gettext("No disks can be identified.  Local installation of software cannot proceed without at least one disk.")

void 
do_disks(void)
{
    static int      ndisks;
    struct disk    *dn;
    Disk           *disks;

    set_type(get_machinetype());

    if ((dn = init_disk_list()) == (struct disk *) NULL)
    {
        /* no disks */
        overlay_error(NO_DISKS);
    } else
    {
	disks = get_disk_array();
        (void) disk_menu(disks);
    }

}

/*
 * 
00000000001111111111222222222233333333334444444444555555555566666666667777777777
01234567890123456789012345678901234567890123456789012345678901234567890123456789
00
01          *** Disk Configuration Menu *** 
02 
03Available disks: 
04    *[a] disk1                        [n] disk9 
05     [b] disk2                        [o] disk10 
06     [c] disk2                        [p] disk10 
07     [d] disk2                        [q] disk10 
08     [e] disk2                        [r] disk10 
09     [f] disk2                        [s] disk10 
10     [g] disk2                        [t] disk10 
11     [h] disk2                        [u] disk10 
12     [i] disk2                        [v] disk10 
13     [j] disk2                        [w] disk10 
14     [k] disk2                        [x] disk10 
15     [l] disk2                        [y] disk10 
16     [m] disk2                        [z] disk10 
17 
18 
19Legend: * = configured  # = bad label 
20 
21Select an option: 
22Type [a-z] to select a disk to configure 
23  or [Return] to return to the <...> customization menu
00000000001111111111222222222233333333334444444444555555555566666666667777777777
01234567890123456789012345678901234567890123456789012345678901234567890123456789
 */

static char     disk_ids[] = "abcdefghijklmnopqrstuvwxyz";

#define ROW1	4		/* first mod in each column on this row */
#define ROWN	17		/* ROW1 + 13                            */
#define COL1	6		/* starting screen column for column 1  */
#define COL2	39		/* starting screen column for column 2  */
static int      disks_per_page = 26;	/* max number of disks per page */

#define DISK_UNCONFIG 		'~'

#define DISK_MENU_TITLE		gettext("Disk Configuration Menu")
#define AVAILABLE_DISKS		gettext("Available disks:")
#define SELECT_AN_OPTION	gettext("Select an option:")
#define RETURN_TO_CUSTOM_MENU	gettext("or  [Return] to return to the %s Customization Menu")
#define DISK_LEGEND		gettext("Legend: * = configured,  # = corrupt label")
#define SERVER_STRING		gettext("Server")
#define STANDALONE_STRING	gettext("Standalone")
#define DATALESS_STRING   	gettext("Dataless Client")
#define M_CONFIG_DISK_PROMPT    gettext("Type  [a-%c] to select a disk to configure")
#define S_CONFIG_DISK_PROMPT    gettext("Type  [a] to configure this disk")
#define M_UNCONFIG_DISK_PROMPT    gettext("  or %c[a-%c] to unconfigure a disk")
#define S_UNCONFIG_DISK_PROMPT    gettext("Type %c[a] to unconfigure this disk")

static void
show_disk_option_prompt(int ndisks)
{
    int             row = LINES - 1;
    int             machinetype = get_machinetype();

    (void) mvprintw(1, 12, "*** %s ***", DISK_MENU_TITLE);
    (void) mvprintw(3, 2, AVAILABLE_DISKS);

    (void) mvprintw(row--, 2, SELECT_AN_OPTION);
    --row;

    (void) mvprintw(row--, 4, RETURN_TO_CUSTOM_MENU,
		    (machinetype == SERVER) ? SERVER_STRING :
		    (machinetype == DATALESS) ? DATALESS_STRING :
		    STANDALONE_STRING);

    if (ndisks > 1)
    {
	(void) mvprintw(row--, 2, M_UNCONFIG_DISK_PROMPT, DISK_UNCONFIG,
			disk_ids[ndisks - 1]);
	(void) mvprintw(row--, 2, M_CONFIG_DISK_PROMPT, disk_ids[ndisks - 1]);
    } else
    {
	(void) mvprintw(row--, 2, S_UNCONFIG_DISK_PROMPT, DISK_UNCONFIG);
	(void) mvprintw(row--, 2, S_CONFIG_DISK_PROMPT);
    }
    --row;
    (void) mvprintw(row--, 2, DISK_LEGEND);

}

static int 
show_disks(Disk * disks)
{
    int             i;
    int             row;
    int             col = COL1;

    erase();
    for (row = ROW1; row <= ROWN; row++)
    {
	move(row, 0);
	clrtoeol();
    }

    /*
     * show first 26 disks that we know about in a 2x13 matrix
     */
    set_units(D_MBYTE);
    for (i = 0, row = ROW1;
	 disks[i].dinfo && i < disks_per_page;
	 i++, row++)
    {

	if (row == ROWN)
	{
	    col = COL2;
	    row = ROW1;
	}
	(void) mvprintw(row, col, "%c[%c] %s     (%4ld Mbytes)",
			(disks[i].status == CORRUPTED) ? '#' :
			(disks[i].status == MODIFIED) ? '*' : ' ',
			disk_ids[i],
			disk_name(disks[i].dinfo),
			disk_size(disks[i].dinfo));
    }
    return(i);
}
#undef ROW1
#undef ROWN

static void
disk_menu(Disk * disks)
{
    char           *cp;
    int             ch, n;
    int             ndisks;

    ndisks = show_disks(disks);
    show_disk_option_prompt(ndisks);

    for (;;)
    {
	(void) move(LINES - 1, strlen(SELECT_AN_OPTION) + 3);
	ch = Zgetch();

	if ((cp = strchr(disk_ids, (char) ch)) != 0)
	{
	    if ((n = (int) (cp - disk_ids)) >= 0 && n < ndisks)
	    {
		config_disk(&disks[n]);
		ndisks = show_disks(disks);
		show_disk_option_prompt(ndisks);
	    } else
		(void) beep();
	} else if (ch == DISK_UNCONFIG)
	{
	    ch = Zgetch();
	    if ((cp = strchr(disk_ids, (char) ch)) != 0)
	    {
		if ((n = (int) (cp - disk_ids)) >= 0 && n < ndisks)
		{
		    unconfig_disk(&disks[n]);
		    ndisks = show_disks(disks);
		    show_disk_option_prompt(ndisks);
		} else
		    (void) beep();
	    } else
	        (void) beep();
	} else if (ch == RETURN)
	    break;
	else
	    (void) beep();
    }
}

/*
00000000001111111111222222222233333333334444444444555555555566666666667777777777
01234567890123456789012345678901234567890123456789012345678901234567890123456789
00 
01Modifying disk: xxxxx 
02 
03[a] Initial partitioning: { default | existing | previously saved } 
04[b] Free space hog:       {  3 | 4 | 5 | 6 | 7 } 
05
06[c] Current partitioning: 
07=================================================================== 
08Slice  Size (MB)  Mount Pt.              Preserve (y/n)  Blocks/Cyls 
09 0         20    /                            N          xxxxxxxxx 
10 1         30    swap                         N 
11 2        198                                 N          xxxx-xxxx 
12 3          0                                 N 
13 4          0                                 N 
14 5        148    /usr                         N 
15 6          0                                 N 
16 7          0                                 N 
17 =================================================================== 
18
19Select an option: 
20Type [a] to change initial allocation 
21  or [b] to change free space hog 
22  or [c] to begin modifying this disk's configuration 
23  or [Return] to return to disk menu 
00000000001111111111222222222233333333334444444444555555555566666666677777777777
01234567890123456789012345678901234567890123456789012345678901234567890123456789
 */

#define	ROW1	9

static void 
show_slices(Disk * disk)
{
    int             i;
    Units_t         j = get_units();
    char            unitstr[9];

    switch (j)
    {
    case D_MBYTE:
	strcpy(unitstr, "(MBs)");
	break;
    case D_KBYTE:
	strcpy(unitstr, "(KBs)");
	break;
    case D_BLOCK:
	strcpy(unitstr, "(BLKs)");
	break;
    case D_CYLS:
	strcpy(unitstr, "(Cyls)");
	break;
    case D_BYTE:
	strcpy(unitstr, "(Bytes)");
	break;
    default:
	strcpy(unitstr, "");
	break;
    };

    (void) mvprintw(8, 6,
	"Slice  Start Cyl.  Size %-7.7s Mount Pt.                   Preserve",
		    unitstr);

    for (i = 0; i < NUMPARTS; i++)
    {
	(void) mvprintw(i + ROW1, 8, "%1d      %5d     %10d   %-24.24s%s       %c",
			i,
			(int) start(disk->dinfo,i),
			(daddr_t) blocks2size(disk->dinfo,size(disk->dinfo, i)),
			mount(disk->dinfo, i),
			((int) strlen(mount(disk->dinfo, i))>24)?">":" ",
			(char) preserve(disk->dinfo, i) == PRES_YES ?
			'Y' : 'N');
    }

}

#undef ROW1

#define SELECT_OPTION		gettext("Select an option: ")
#define RETURN_TO_DISK_MENU	gettext("or [Return] to return to Disk Configuration Menu")
#define CHANGE_PARTITIONING	gettext("or [d] to change the current partitioning")
#define CHANGE_UNITS		gettext("or [c] to change the display unit")
#define CHANGE_FREE_HOG		gettext("or [b] to change the free space hog")
#define CHANGE_INIT_ALLOC	gettext("Type [a] to change the initial partitioning")
#define DEFAULT_FS_WONT_FIT     gettext("Some of the default file systems will not fit on this disk...")
#define MODIFYING_DISK		gettext("Modifying disk")

/* 
 * these next four prompts require the trailing ': ' since they are
 * also used as the cycle item prompts.
 */
#define INIT_PARTITIONING_PROMPT    gettext("Initial partitioning: ")
#define FREE_SPACE_HOG_PROMPT 	    gettext("Free space hog:       ")
#define DISPLAY_UNIT_PROMPT	    gettext("Display unit:         ")
#define CURRENT_PARTITIONING_PROMPT gettext("Current partitioning: ")

static void 
show_disk_config_prompt(void)
{
    int             row = LINES - 1;

    (void) move(LINES - 6, 0);
    (void) clrtobot();

    (void) mvprintw(row--, 2, SELECT_OPTION);
    (void) mvprintw(row--, 4, RETURN_TO_DISK_MENU);
    (void) mvprintw(row--, 4, CHANGE_PARTITIONING);
    (void) mvprintw(row--, 4, CHANGE_UNITS);
    (void) mvprintw(row--, 4, CHANGE_FREE_HOG);
    (void) mvprintw(row--, 2, CHANGE_INIT_ALLOC);

}

static void 
clear_disk_config_prompt(void)
{
    (void) move(LINES - 6, 0);
    (void) clrtobot();
}

static void
unconfig_disk(Disk * disk)
{
    int             i;

    if (disk->status == MODIFIED)
    {
	/* clear all mt points */
	for (i=0; i < NUMPARTS; i++)
	    strcpy(mount(disk->dinfo, i), "");

	commit_disk(disk->dinfo);
    }
    disk->status = UNMODIFIED;
}

static void 
config_disk(Disk * disk)
{
    int             ch, err, i;
    char           *cur_alloc, *tmp_alloc;
    char           *cur_hog, *tmp_hog;
    char           *cur_units, *tmp_units;
    int             dirty = TRUE;

    cur_units = (char *) units[(int) get_units()];

    if (disk->status == UNMODIFIED)
    {
	(void) init_disk(disk->dinfo, D_DEFAULT);
	cur_alloc = (char *) allocs[D_DEFAULT];
	if (filesys_ok())
	    overlay_error(DEFAULT_FS_WONT_FIT);
    } else
    {
	cur_alloc = (char *) allocs[NALLOCS - 1];
    }

    for (;;)
    {
	if (dirty)
	{

	    if (free_hog(disk->dinfo) == -1)
		cur_hog = freehogs[NHOGS - 2];
	    else
		cur_hog = freehogs[free_hog(disk->dinfo)];

	    /*
	     * erase only after trying to set or find a starting
	     * configuration for editing...
	     */
	    (void) erase();
	    (void) mvprintw(0, 2, "%s: %s", MODIFYING_DISK, 
				            disk_name(disk->dinfo));

	    (void) mvprintw(2, 2, "[a] %s%s", INIT_PARTITIONING_PROMPT, 
	    				      cur_alloc);
	    (void) mvprintw(3, 2, "[b] %s%s", FREE_SPACE_HOG_PROMPT, cur_hog);
	    (void) mvprintw(4, 2, "[c] %s%s", DISPLAY_UNIT_PROMPT, cur_units);
	    (void) mvprintw(6, 2, "[d] %s", CURRENT_PARTITIONING_PROMPT);

	    /* show this disk's current partitioning */
	    (void) show_slices(disk);

	    dirty = FALSE;
	}
	(void) show_disk_config_prompt();

	move(LINES - 1, strlen(SELECT_AN_OPTION)+3);
	ch = Zgetch();

	(void) clear_disk_config_prompt();

	if (ch == 'a')
	{			/* edit starting allocation */
	    tmp_alloc = cycle(2, 6, INIT_PARTITIONING_PROMPT, cur_alloc,
			      allocs[0], allocs[1], allocs[2], allocs[3],
			      (char *) NULL);

	    /*
	     * figure out which one they selected... pass the index of the
	     * matching string.
	     */
	    if (strlen(tmp_alloc) == 0)
	      {
		undo_disk(disk->dinfo);
		cur_alloc=tmp_alloc;
		dirty=TRUE;
	      }
	    else if (strcoll(tmp_alloc, cur_alloc))
	    {
		for (i = 0; i < NALLOCS; i++)
		    if (strcoll(tmp_alloc, allocs[i]) == 0)
		    {
			init_disk(disk->dinfo, i);
			cur_alloc = tmp_alloc;
			dirty = TRUE;
			break;
		    }
	    }
	    continue;

	} else if (ch == 'b')
	{			/* change free hog slice */
	    tmp_hog = cycle(3, 6, FREE_SPACE_HOG_PROMPT, cur_hog,
			 freehogs[0], freehogs[1], freehogs[2], freehogs[3],
			 freehogs[4], freehogs[5], freehogs[6], freehogs[7],
			    freehogs[8], (char *) NULL);

	    /*
	     * no free hog is valid, it is the 8th item in the cycle
	     */
	    if (strcoll(tmp_hog, freehogs[8]) == 0)
		err = set_free_hog(disk->dinfo,(int) atoi(freehogs[9]));
	    else
		err = set_free_hog(disk->dinfo, (int) atoi(tmp_hog));

/*
 * this sucks.  I can't use the edit_partition_err_msg function because the error
 * message changes slightly in the context of setting the free hog.
 * I need separate error messages here.
 */
#define PRESERVED_SLICE_ERROR gettext("The free hog can not be set to be a preserved slice.")
#define AFTER_PRESERVED_SLICE_ERROR gettext("There can be no preserved slice(s) before the slice designated as the free hog.")

	    if (err >= 0)
		cur_hog = tmp_hog;	
	    else
	    	overlay_error(set_freehog_err_msg(err));
	    	
	    dirty = TRUE;
	    continue;
	} else if (ch == 'c')
	{
	    tmp_units = cycle(4, 6, DISPLAY_UNIT_PROMPT, cur_units,
			   units[0], units[1], units[2], units[3], units[4],
			      (char *) NULL);

	    if (strcoll(tmp_units, cur_units))
	    {
		for (i = 0; i < NUNITS; i++)
		    if (strcoll(units[i], tmp_units)==0)
		    {
			set_units(i);
			cur_units = tmp_units;
		    }
	    }
	    dirty = TRUE;
	    continue;
	} else if (ch == 'd')
	    edit_disk(disk);
	else if (ch == RETURN)
	{
	    if ((err = exit_edit()) == AGAIN)
		(void) show_nav_prompt(LINES - 3);
	    else if (err == UNDO)
	    {
		undo_disk(disk->dinfo);
		break;
	    } else if (err == SAVE_AND_EXIT)
	    {
		commit_disk(disk->dinfo);
		disk->status = MODIFIED;
		break;
	    }
	} else
	    (void) beep();
    }
}

/*
 * next array of structures is used by next two functions... declare them
 * global so I don't have to pass them around
 */
#define FLDS_PER_PART	4

static Field    f[NUMPARTS * FLDS_PER_PART] = {
  {9, 15, 5, 5, RSTRING, (char *) 0},   	        /* start cyl   */
    {9, 24, 11, 11, RSTRING, (char *) 0},	        /* size        */
    {9, 38, 24, MAXPATHLEN, LSTRING, (char *) 0},	/* mount point */
    {9, 70, 1, 1, LSTRING, (char *) 0},	                /* preserve?   */

    {10, 15, 5, 5, RSTRING, (char *) 0},	        /* start cyl   */
    {10, 24, 11, 11, RSTRING, (char *) 0},	        /* size        */
    {10, 38, 24, MAXPATHLEN,  LSTRING, (char *) 0},	/* mount point */
    {10, 70, 1, 1, LSTRING, (char *) 0},	        /* preserve?   */

    {11, 15, 5, 5, RSTRING, (char *) 0},	        /* start cyl   */
    {11, 24, 11, 11, RSTRING, (char *) 0},	        /* size        */
    {11, 38, 24, MAXPATHLEN, LSTRING, (char *) 0},	/* mount point */
    {11, 70, 1, 1, LSTRING, (char *) 0},	        /* preserve?   */

    {12, 15, 5, 5, RSTRING, (char *) 0},	        /* start cyl   */
    {12, 24, 11, 11, RSTRING, (char *) 0},	        /* size        */
    {12, 38, 24, MAXPATHLEN, LSTRING, (char *) 0},	/* mount point */
    {12, 70, 1, 1, LSTRING, (char *) 0},	        /* preserve?   */

    {13, 15, 5, 5, RSTRING, (char *) 0},	        /* start cyl   */
    {13, 24, 11, 11, RSTRING, (char *) 0},	        /* size        */
    {13, 38, 24, MAXPATHLEN, LSTRING, (char *) 0},	/* mount point */
    {13, 70, 1, 1, LSTRING, (char *) 0},	        /* preserve?   */

    {14, 15, 5, 5, RSTRING, (char *) 0},	        /* start cyl   */
    {14, 24, 11, 11, RSTRING, (char *) 0},	        /* size        */
    {14, 38, 24, MAXPATHLEN, LSTRING, (char *) 0},	/* mount point */
    {14, 70, 1, 1, LSTRING, (char *) 0},	        /* preserve?   */

    {15, 15, 5, 5, RSTRING, (char *) 0},	        /* start cyl   */
    {15, 24, 11, 11, RSTRING, (char *) 0},	        /* size        */
    {15, 38, 24, MAXPATHLEN, LSTRING, (char *) 0},	/* mount point */
    {15, 70, 1, 1, LSTRING, (char *) 0},	        /* preserve?   */

    {16, 15, 5, 5, RSTRING, (char *) 0},	        /* start cyl   */
    {16, 24, 11, 11, RSTRING, (char *) 0},	        /* size        */
    {16, 38, 24, MAXPATHLEN, LSTRING, (char *) 0},	/* mount point */
    {16, 70, 1, 1, LSTRING, (char *) 0},	        /* preserve?   */

};

/*
 * keep an editable copy of the disk partitioning
 * 
 */

struct edit_parts
{
    char            start_cyl[25];
    char            size[25];
    char            mount_pt[MAXPATHLEN];
    char            preserve[2];
};

static struct edit_parts e_part[NUMPARTS];

static void 
set_field_values(Disk * disk)
{
    int             i, j;

    for (i = 0; i < NUMPARTS; i++)
    {
	/*
	 * copy values for editing
	 */

#define d_part	disk->dinfo

	sprintf(e_part[i].size, "%-ld", (daddr_t) blocks2size(disk->dinfo, 
							size(disk->dinfo, i)));
	strcpy(e_part[i].mount_pt, mount(d_part, i));
	strcpy(e_part[i].preserve, (preserve(d_part, i) == PRES_YES 
								? "Y" : "N"));
	sprintf(e_part[i].start_cyl, "%-ld", start(d_part,i));

#undef d_part

	/*
	 * point the editable fields at the editable copies...
	 */
	j = i * FLDS_PER_PART;

	f[j].val = (char *) e_part[i].start_cyl;
	f[++j].val = (char *) e_part[i].size;
	f[++j].val = (char *) e_part[i].mount_pt;
	f[++j].val = (char *) e_part[i].preserve;
    }
}

static int 
edit_disk(Disk * disk)
{
    int             ch, err;
    int             fld = 0, nflds = NUMPARTS * FLDS_PER_PART;
    int             fhstartcyl = (free_hog(disk->dinfo) * FLDS_PER_PART);
    int             fhszfld = fhstartcyl + 1;
    int             fhpresfld = fhstartcyl + 3;

    (void) show_nav_prompt(LINES - 3);
    (void) set_field_values(disk);
    (void) show_slices(disk);

    /* skip start cyl and size field if free hog set */
    if (free_hog(disk->dinfo) >= 0)
	if (++fld == fhszfld)
	    ++fld;

    for (;;)
    {
	ch = get_field(&f[fld]);
	err = update_field(f[fld], fld, disk);
	(void) set_field_values(disk);
	(void) show_slices(disk);

	if (err != D_OK)
	    continue;

	if (nav_cmd(ch) || ch == RETURN)
	{
	    if (ch == D_ARROW)
	    {			/* move to next row */
		fld = (fld + FLDS_PER_PART) % nflds;

		if ((free_hog(disk->dinfo) >= 0) && 
				(fld == fhszfld || fld == fhpresfld))
		    fld = (fld + FLDS_PER_PART) % nflds;

	    } else if (ch == U_ARROW)
	    {			/* move to previous row */
		fld = ((fld - FLDS_PER_PART) + nflds) % nflds;

		if ((free_hog(disk->dinfo) >= 0) && 
					(fld == fhszfld || fld == fhpresfld))
		    fld = ((fld - FLDS_PER_PART) + nflds) % nflds;

	    } else if (bkw_cmd(ch))
	    {			/* move to previous field */
		fld = (fld + (nflds - 1)) % nflds;

		if (free_hog(disk->dinfo) >= 0)
		{
		    if (!(fld % FLDS_PER_PART))
			fld = (fld + (nflds - 1)) % nflds;

		    if (fld == fhpresfld)
			--fld;

		    if (fld == fhszfld)
			fld = (fld + (nflds - 1)) % nflds;

		    if (!(fld % FLDS_PER_PART))
			fld = (fld + (nflds - 1)) % nflds;
		}
	    } else if (fwd_cmd(ch) || ch == RETURN)
	    {			/* move to next field */
		fld = (++fld == nflds) ? 0 : fld;

		if (free_hog(disk->dinfo) >= 0)
		{
		    if (fld == fhstartcyl || fld == fhpresfld)
			fld = (++fld == nflds) ? 0 : fld;

		    if (!(fld % FLDS_PER_PART))
			fld = (++fld == nflds) ? 0 : fld;

		    if (fld == fhszfld)
			++fld;
		}
	    }
	} else if (ch == DONE)
	{
	    break;
	} else
	    beep();
    }

    return (err);
}

/*
 * disk error messages to be used when editing the partitioning, 
 */
 
#define NO_CURRENT_DISK		gettext("There is no current disk.")
#define BAD_ARGUMENT		gettext("A bad argument was supplied.")
#define CANT_PRESERVE_FREE_HOG	gettext("The preserve flag may not be set on the free hog slice.")
#define INSUFFICIENT_SPACE	gettext("There is insufficient space left on this disk.")
#define DUPLICATE_MOUNT_POINT	gettext("This mount point already exists.")
#define CANT_UPDATE_FREE_HOG	gettext("There is a preserved slice between this slice and the free space hog.  The free space hog cannot be updated.")
#define CANT_PRESERVE_NO_MOUNT_POINT	gettext("A slice with no mount point may not be preserved.")
#define CANT_PRESERVE_MODIFIED  gettext("This slice may not be preserved since its size has been modified.")
#define CANT_PRESERVE		gettext("This mount point may not be preserved.")
#define CANT_CHANGE_SIZE	gettext("This slice is marked as preserved, its size may not be changed.")
#define GENERIC_DISK_ERROR	gettext("Unknown disk error...")

static char    *edit_partition_err_msg(int err)
{
	/* err vals are negative */
	switch (err)	{
		case D_NODISK:
			return(NO_CURRENT_DISK);
			break;
		case D_BADARG:
			return(BAD_ARGUMENT);
			break;
		case D_FREEHOG:
			return(CANT_PRESERVE_FREE_HOG);
			break;
		case D_NOSPACE:
			return(INSUFFICIENT_SPACE);
			break;
		case D_DUPMNT:
			return(DUPLICATE_MOUNT_POINT);
			break;
		case D_UPDATE:
		        return(CANT_UPDATE_FREE_HOG);
		        break;
		case D_NOMNT:
			return(CANT_PRESERVE_NO_MOUNT_POINT);
			break;
		case D_CHANGED:
			return(CANT_PRESERVE_MODIFIED);
			break;
		case D_CANTPRES:
			return(CANT_PRESERVE);
			break;
		case D_PRESERVED:
			return(CANT_CHANGE_SIZE);
			break;
		case D_BADDISK:
			return(GENERIC_DISK_ERROR);
			break;
		default:
			return("");
			break;
	}
}

/*
 * error message strings for setting free hog.
 */
#define FH_NO_CURRENT_DISK	gettext("Can't set the freehog: there is no current disk.")
#define FH_BAD_ARGUMENT		gettext("Can't set the freehog: invalid slice.")
#define FH_CANT_PRESERVE_FREE_HOG	gettext("Can't set the freehog: the specified slice is already preserved.  A preserved slice may not be used as the free hog.")
#define FH_INSUFFICIENT_SPACE	gettext("Can't set the freehog: there is insufficient space left on this disk.")
#define FH_DUPLICATE_MOUNT_POINT	gettext("Can't set the freehog: this mount point already exists.")
#define FH_CANT_UPDATE_FREE_HOG	gettext("Can't set the freehog: there is a preserved slice preceeding the specified free hog slice.  There can be no preserved slice(s) prior to the free hog slice.")
#define FH_CANT_PRESERVE_NO_MOUNT_POINT	gettext("Can't set the freehog: a slice with no mount point may not be preserved.")
#define FH_CANT_PRESERVE_MODIFIED  gettext("Can't set the freehog: this slice may not be preserved since its size has been modified.")
#define FH_CANT_PRESERVE	gettext("Can't set the freehog: this mount point may not be preserved.")
#define FH_CANT_CHANGE_SIZE	gettext("Can't set the freehog: this slice is marked as preserved, its size may not be changed.")
#define FH_GENERIC_DISK_ERROR	gettext("Can't set the freehog: unknown disk error...")

static char    *set_freehog_err_msg(int err)
{
	/* err vals are negative */
	switch (err)	{
		case D_NODISK:
			return(FH_NO_CURRENT_DISK);
			break;
		case D_BADARG:
			return(FH_BAD_ARGUMENT);
			break;
		case D_FREEHOG:
			return(FH_CANT_PRESERVE_FREE_HOG);
			break;
		case D_NOSPACE:
			return(FH_INSUFFICIENT_SPACE);
			break;
		case D_DUPMNT:
			return(FH_DUPLICATE_MOUNT_POINT);
			break;
		case D_UPDATE:
		        return(FH_CANT_UPDATE_FREE_HOG);
		        break;
		case D_NOMNT:
			return(FH_CANT_PRESERVE_NO_MOUNT_POINT);
			break;
		case D_CHANGED:
			return(FH_CANT_PRESERVE_MODIFIED);
			break;
		case D_CANTPRES:
			return(FH_CANT_PRESERVE);
			break;
		case D_PRESERVED:
			return(FH_CANT_CHANGE_SIZE);
			break;
		case D_BADDISK:
			return(FH_GENERIC_DISK_ERROR);
			break;
		default:
			return("");
			break;
	}
}


static int 
update_field(Field f, int fld, Disk * disk)
{
    int             slice = (int) (fld / 4);
    int             err;

    switch (fld % 4)
    {
    case 0:			/* start cyl */
	err = set_start(disk->dinfo, slice, atol(f.val));
	break;
    case 1:			/* size */
	err = set_size(disk->dinfo, slice, atol(f.val));
	break;
    case 2:			/* mount point */
	err = set_mnt_pnt(disk->dinfo, slice, f.val);
	break;
    case 3:			/* preserve */
	err = set_preserve(disk->dinfo, slice, 
			   (*(f.val) == 'Y' || *(f.val) == 'y')
			   ? PRES_YES : PRES_NO);
	break;
    default:
	break;
    }

    if (err != D_OK)
    {
	overlay_error(edit_partition_err_msg(err));
    }
    return (err);
}

static int 
exit_edit(void)
{
    int             ch, err;
    int             row = LINES - 2;
    char            buf[BUFSIZ + 1];

#define CONFIRM_MSG gettext("Really return to disk menu? (y/n) [n]: ")

    clear_nav_prompt(LINES - 6);

#define SEELCT_OPTION 		gettext("Select an option:")
#define RETURN_TO_COMMIT	gettext("or [Return] to commit changes")
#define A_TO_UNDO		gettext("Type [a] undo changes")
#define WARNING                 gettext("Warning")
#define ERROR                   gettext("Error")

    (void) mvprintw(row--, 2, SELECT_OPTION);
    --row;

    (void) mvprintw(row--, 4, RETURN_TO_COMMIT);
    (void) mvprintw(row--, 2, A_TO_UNDO);

    for (;;)
    {
	(void) move(LINES - 2, strlen(SELECT_AN_OPTION)+3);
	ch = Zgetch();

	if (ch == 'a')
	{			/* undo edits */
	    ch = UNDO;
	    break;
	} else if (ch == RETURN)
	{			/* really exit */
	    if ((err = chk_disks()) != D_OK)
	    {
		if (err > 0)
		{
		    sprintf(buf, "%s: %s", WARNING, err_text);
		    if (overlay_notice(buf, CONFIRM_MSG, 'y') != 'y')
			ch = AGAIN;
		    else
			ch = SAVE_AND_EXIT;
		} else
		{
		    sprintf(buf, "%s: %s", ERROR, err_text);
		    overlay_error(buf);
		    ch = AGAIN;
		}
	    } else
		ch = SAVE_AND_EXIT;

	    break;
	}
    }
    clear_nav_prompt(LINES - 6);

    return (ch);
}
