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

#ifndef lint
#ident "@(#)sw_ui.c 1.11 92/08/24"
#endif

#include <stdio.h>
#include <string.h>
#include <libintl.h>

#include "disk.h"
#include "filesys.h"
#include "install.h"
#include "software.h"
#include "tty_ui.h"

/*
 * exported functions:
 */
void            do_software(void);

/*
 * local function definitions
 */
static void     sw_menu_prompt(Module * prnt, int ndisp, int pg, int npgs);
static void     sw_menu(Module * first, Module * par, Module ** sel_meta);
static void     show_space_meter(void);
static void     show_props(Module * mod);
static int      show_modules(Module * first);

/*
 * these are constants for the N x {1 | 2} module display.
 */
#define ROW1	2		/* first mod in each column on this row */
#define COL1	1		/* starting screen column for column 1  */
#define COL2	41		/* starting screen column for column 2  */

static int      mods_per_pg=0;	/* modules per page to display          */
static int      nmodlines;	/* number of modules per column         */
static int      twocols = FALSE;/* 1 or 2 col display?                  */

#define SW_DISP_REQ 	'>'	/* indicate required with this symbol */
#define SW_DISP_SEL 	'*'	/* indicate selected with this one */
#define SW_PART_SEL 	'-'	/* indicate part sel with this one */
#define SW_DISP_NONE	' '

#define SW_DISP_EXPAND	'!'	/* user types this to expand    */
#define SW_DISP_PROPS	'?'	/* user types this to see props */

/*
 * legal module identifiers, a-zA-Z
 */
static char    *module_ids =
"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ";

/*
00000000001111111111222222222233333333334444444444555555555566666666667777777777
01234567890123456789012345678901234567890123456789012345678901234567890123456789
00
01Typical Software Configurations:
02*[a] C Required OS.................. |
03+[b] C End User..................... |
04 [c] C Developer.................... |
05 [d] C All.......................... |
06                                     |
07                                     |
08                                     |
09                                     |
10                                     |
11                                     |
12                                     |
13                                     |
14                                     |
15
16Legend: > = required,  * = selected, - = part  +-----------------------------+
17                                               |       (required)    (free)  |
18Type  [a-z] to select/unselect a configuration | /         0.00 Mb   0.00 Mb |
20  or ![a-z] to view properties                 | /usr      0.00 Mb   0.00 Mb |
20  or ?[a-z] to view components                 | /opt      0.00 Mb   0.00 Mb |
21  or  [Return] to return to customization menu | /var      0.00 Mb   0.00 Mb |
22                                               | /export   0.00 Mb   0.00 Mb |
23Select an option:                              +-----------------------------+
00000000001111111111222222222233333333334444444444555555555566666666667777777777
01234567890123456789012345678901234567890123456789012345678901234567890123456789
 */

void            do_software(void)
{
    Module         *mod_hier = get_mod_hier();
    Module         *sel_meta = get_current_metaclst();

    erase();

    nmodlines = LINES - ROW1 - 10;	/* 10 for prompts + whitespace */
    if (mods_per_pg == 0)
        mods_per_pg = nmodlines;
    
    sw_menu(mod_hier, (Module *) NULL, &sel_meta);
    (void) set_current_metaclst(sel_meta);
}

#define SELECT_OPTION_PROMPT gettext("Select an option:")
#define RETURN_WHEN_DONE gettext("or  [Return] when selections are complete")
#define NEXT_PREV_PAGE   gettext("or  [Ctrl-N/Ctrl-P] to view next/prev page")
#define S_PROPS_PROMPT    gettext("or ?[%c] to view software's properties")
#define S_COMPONENTS_PROMPT gettext("or ![%c] to view software's components")
#define S_SELECT_UNSELECT_PROMPT gettext("Type  [%c] to select/unselect software")
#define M_PROPS_PROMPT    gettext("or ?[a-%c] to view software's properties")
#define M_COMPONENTS_PROMPT gettext("or ![a-%c] to view software's components")
#define M_SELECT_UNSELECT_PROMPT gettext("Type  [a-%c] to select/unselect software")


static void     sw_menu_prompt(Module * parent, int ndisp, int pg, int npgs)
{
    int             lastid = module_ids[ndisp - 1];
    char            buf[BUFSIZ];
    int             row = LINES - 1;

    /*
     * show input prompt for software menu start at last line and work up
     */
    mvprintw(row--, 1, "%-46s", SELECT_OPTION_PROMPT);
    
    if (npgs > 1) {
	mvprintw(row--, 3, "%-45s", RETURN_WHEN_DONE);
	mvprintw(row--, 3, "%-45s", NEXT_PREV_PAGE);
    } else {
	mvprintw(row--, 1, "%-47s", " ");
	mvprintw(row--, 3, "%-45s", RETURN_WHEN_DONE);
    }

    if (ndisp == 1) {	/* only one module */
        sprintf(buf, "%-45s", S_PROPS_PROMPT);
        mvprintw(row--, 3, buf, lastid);
        sprintf(buf, "%-45s", S_COMPONENTS_PROMPT);
        mvprintw(row--, 3, buf, lastid);
        sprintf(buf, "%-47s", S_SELECT_UNSELECT_PROMPT);
        mvprintw(row--, 1, buf, lastid);
    } else {
        sprintf(buf, "%-45s", M_PROPS_PROMPT);
        mvprintw(row--, 3, buf, lastid);
        sprintf(buf, "%-45s", M_COMPONENTS_PROMPT);
        mvprintw(row--, 3, buf, lastid);
        sprintf(buf, "%-45s", M_SELECT_UNSELECT_PROMPT);
        mvprintw(row--, 1, buf, lastid);
    }
    
    /*
     * show legend, only need to do this once, should really go elsewhere
     */
#define LEGEND_PROMPT    gettext("Legend")
#define PARTIAL_SELECTED_PROMPT    gettext("partially selected")
#define SELECTED_PROMPT    gettext("selected")
#define REQUIRED_PROMPT    gettext("required")

    --row;
    mvprintw(row--, strlen(LEGEND_PROMPT)+3, "%c = %s", SW_PART_SEL,
    			PARTIAL_SELECTED_PROMPT);
    mvprintw(row--, 1, "%s: %c = %s %c = %s", LEGEND_PROMPT, SW_DISP_REQ,
    			REQUIRED_PROMPT, SW_DISP_SEL, SELECTED_PROMPT);

#define PAGE_PROMPT gettext("Page %d of %d")

    /*
     * show paging if necessary
     */
    if (npgs > 1)
	sprintf(buf, PAGE_PROMPT, pg + 1, npgs);
    else
	buf[0] = '\0';

    mvprintw(1, 1, "%*s", COLS - 2, buf);

#define TYPICAL_CONFIG  gettext("Typical Software Configurations:")
#define CONFIGURATION_PROMPT gettext("Configuration")
#define CLUSTER_PROMPT gettext("Cluster")
#define PKG_PROMPT gettext("Package")

    /*
     * show menu `title'
     */
    if (parent == (Module *) NULL)
	strcpy(buf, TYPICAL_CONFIG);
    else {
	switch (parent->type) {
	case METACLUSTER:
	    sprintf(buf, "%s: %-s", CONFIGURATION_PROMPT,
	          parent->info->name);
	    break;
	case CLUSTER:
	case PCLUSTER:
	    sprintf(buf, "%s: %-s", CLUSTER_PROMPT, parent->info->name);
	    break;
	default:
	    sprintf(buf, "%s: %-s", PKG_PROMPT, parent->info->name);
	    break;
	}
    }
    mvprintw(0, 1, "%-*s", COLS - 2, buf);

}

static void     sw_menu(Module * first, Module * parent, Module ** sel_meta)
{
    Module         *mod;	/* mod is a scratch ptr              */

    int             ndisp;	/* number of modules on this page    */
    int             nmods;	/* number of modules at this level   */
    int             ch,
                    n;
    char           *cp;

    Module         *pages[20];	/* ptrs to first module on each page */
    int             pg;		/* current page being displayed      */
    int             npgs;	/* always at least one page          */
    int             dirty = TRUE;

    /*
     * number of pages to display all modules on this level
     */
    for (mod = first, nmods = 1, npgs = 0;
	    mod;
	    mod = mod->next) {
        if (selectable_package(mod))
	  nmods++;

	if (!(nmods % (mods_per_pg + 1)))
	    ++npgs;
      }

    /*
     * set up for first page of modules.
     */
    pg = 0;
    pages[pg] = first;
    ++npgs;
   
    for (;;) {

	if (dirty) {
	    ndisp = show_modules(pages[pg]);
	    show_space_meter();
	    sw_menu_prompt(parent, ndisp, pg, npgs);
	    dirty = FALSE;
	}
	
	/* put the cursor after the input prompt... */
	move(LINES - 1, strlen(SELECT_OPTION_PROMPT)+2);
	ch = zgetch();

	if ((cp = strchr(module_ids, ch)) != 0) {	/* simple selection */
	    if ((n = (cp - module_ids)) >= 0 && n < ndisp) {
		for (mod = pages[pg]; n; mod = mod->next)
		  if (selectable_package(mod))
		    --n;

		/*
		 * track selected meta-clusters
		 */
		if (mod->type == METACLUSTER)
		    if (*sel_meta != (Module *) NULL) {
			if (*sel_meta == mod)	/* handles select/unselect */
			    *sel_meta = (Module *) NULL;
			else {
			    /* unselect previous metacluster */
			    (*sel_meta)->info->status =
				toggle_module(*sel_meta);
			    *sel_meta = mod;
			}
		    } else {
			*sel_meta = mod;
		    }

		mod->info->status = toggle_module(mod);
			
		dirty = TRUE;
	    } else
		beep();		/* no module here */
	} else if (ch == SW_DISP_EXPAND) {
	    ch = zgetch();
	    if ((cp = strchr(module_ids, ch)) != 0)
		if ((n = (cp - module_ids)) >= 0 && n < ndisp) {
		  for (mod = pages[pg]; n; mod = mod->next)
		    if (selectable_package(mod))
		      --n;

		    switch (mod->type) {

		    case METACLUSTER:
			/*
			 * expand metacluster configuration make sure it is
			 * selected before expanding
			 */

			if (*sel_meta != (Module *) NULL) {
			    if (*sel_meta != mod) {
				/*
				 * unselect previous metacluster
				 */
				(*sel_meta)->info->status =
				    toggle_module(*sel_meta);
				*sel_meta = mod;
				(*sel_meta)->info->status =
				    toggle_module(*sel_meta);
			    }
			} else {
			    /* no current meta-cluster, make one */
			    *sel_meta = mod;
			    (*sel_meta)->info->status =
				toggle_module(*sel_meta);
			}

			sw_menu(mod->all, mod, sel_meta);
			break;
		    case CLUSTER:
		    case PCLUSTER:
			sw_menu(mod->sub, mod, sel_meta);
			mod->info->status = cluster_status(mod);
			break;
		    case PACKAGE:
			show_props(mod);
			break;
		    }
		    dirty = TRUE;
		} else
		    beep();	/* no cluster there */
	} else if (ch == SW_DISP_PROPS) {
	    ch = zgetch();
	    if ((cp = strchr(module_ids, ch)) != 0)
		if ((n = (cp - module_ids)) >= 0 && n < ndisp) {
		  for (mod = pages[pg]; n; mod = mod->next)
		    if (selectable_package(mod))
		      --n;

		    show_props(mod);

		    dirty = TRUE;
		} else
		    beep();	/* no cluster there */
	} else if (fwd_cmd(ch)) {
	    /*
	     * find first module on next page: go forward mods_per_pg
	     * modules...
	     */
  	  n = mods_per_pg;
	  for (mod = pages[pg]; mod && n; mod = mod->next)
	    if (selectable_package(mod))
	      --n;

	    /* another page of modules? */
	    if (mod) {
		pages[++pg] = mod;
		dirty = TRUE;
	    } else
		beep();

	} else if (bkw_cmd(ch)) {
	    if (pg) {
		--pg;
		dirty = TRUE;
	    } else
		beep();
	} else if (ch == '1' || ch == '2') {
	    twocols = (ch == '1' ? FALSE : TRUE);
	    mods_per_pg = (ch == '1' ? nmodlines : 2 * nmodlines);
	    /*
	     * reset page counter
	     */
	    for (mod = first, nmods = 1, npgs = 0;
		    mod;
		    mod = mod->next) {
	      if (selectable_package(mod)) {
	        ++nmods;
		if (!(nmods % (mods_per_pg + 1)))
		    ++npgs;
	      }
	    }

	    ++npgs;

	    /*
	     * reset to first page of modules.
	     */
	    pg = 0;
	    pages[pg] = first;
	    dirty = TRUE;
	} else if (ch == RETURN) {
	    break;
	} else
	    beep();
    }
}

static int      show_modules(Module * first)
{
    register int    i,
                    row,
                    col;
    int             colsiz;
    int             colsiz1;
    int             modnamlen;
    int             spacelen;
    int             lastmenuline = ROW1 + nmodlines;
    Module         *mod;
    char            spacestr[50];
    char            dots2col[] = ".................................";	/* 33 */
    char            dots1col[] =/* 73 */
    ".........................................................................";
    char           *dots;

#define mod_info ((Modinfo *) mod->info)

    if (twocols) {
	dots = dots2col;
	colsiz1 = strlen(dots);
	colsiz = colsiz1 - 1;
    } else {
	dots = dots1col;
	colsiz1 = strlen(dots);
	colsiz = colsiz1 - 1;
    }

    /* clear software module portion of screen  */
    for (row = ROW1; row < lastmenuline; row++) {
	(void) move(row, COL1);
	(void) clrtoeol();
    }

    row = ROW1;
    col = COL1;

    for (mod = first, i = 0; (mod && i < mods_per_pg); mod = mod->next) {

    if (selectable_package(mod)) {
#ifdef notdef
      switch (mod_info->sunw_ptype) {
      case PTYPE_ROOT:
	(void) sprintf(spacestr, "(%s:%.2f MB)",
		       "/", ((float) mod_info->reqd_in_root) / MBYTE);
	break;
      case PTYPE_USR:
      case PTYPE_KVM:
      case PTYPE_APP:
      case PTYPE_OW:
      default:
	(void) sprintf(spacestr, "");
	break;
      }
      spacelen = strlen(spacestr);
      
#else
      spacestr[0] = '\0';
      spacelen = 0;
#endif
      
      if (twocols && row == lastmenuline) {
	row = ROW1;
	col = COL2;
      }
      if (twocols)
	modnamlen = strlen(mod_info->pkgid);
      else
	modnamlen = strlen(mod_info->name);
      
#ifdef notdef
      (void) mvprintw(row, col, "%c[%c] %.*s",
		      ( (mod_info->mclass == REQUIRED) ? SW_DISP_REQ :
		       (mod_info->status == SELECTED) ? SW_DISP_SEL:
		       
		       (mod_info->status == PARTIAL) ? SW_PART_SEL :
		       SW_DISP_NONE),
		      module_ids[i],
		      modnamlen >= colsiz ? colsiz : modnamlen,
		      twocols ? mod_info->pkgid : mod_info->name);
#endif
      
      (void) mvprintw(row, col, "%c[%c] %.*s%.*s%s",
		      ((mod_info->mclass == REQUIRED) ? SW_DISP_REQ :
		       (mod_info->status == SELECTED) ? SW_DISP_SEL:
		       (mod_info->status == PARTIAL) ? SW_PART_SEL :
		       SW_DISP_NONE),
		      module_ids[i],
		      modnamlen >= colsiz ? colsiz : modnamlen,
		      twocols ? mod_info->pkgid : mod_info->name,
		      colsiz1 - modnamlen - spacelen,
		      modnamlen >= colsiz ? ">" : dots,
		      spacestr);
      
        row++;
        i++;
    }
  }
#undef mod_info

    /* return number of modules displayed */
    return (i);
}

/*
00000000001111111111222222222233333333334444444444555555555566666666667777777777
01234567890123456789012345678901234567890123456789012345678901234567890123456789
00
01 Properties for package:  UUCP Utilities...
02
03                 Vendor:  Sun Microsystems
04                Version:  5.0
05            Description:  asdl;ka;sldka;lskd
06
07
08       Default Location:  /
09
10    Estimated Size (MB):  /    xxxxx.xx Mb     /opt     xxxxx.xx Mb
11		            /usr xxxxx.xx Mb     /export  xxxxx.xx Mb
12		            /var xxxxx.xx Mb
13
14Architectures supported:  sparc
15
15
17
18
19
20Select an option: _
21  Type [a] to change default location
22    or [Return] to return to package selection menu
23
00000000001111111111222222222233333333334444444444555555555566666666667777777777
01234567890123456789012345678901234567890123456789012345678901234567890123456789
*/

/*
 * this is for a 2 column display of space usage in the property
 * displays...
 */
static RowCol   fs_size[] = {
    {0, 28}, {0, 49},
    {1, 28}, {1, 49},
    {2, 28}, {2, 49}
};

static void     show_props(Module * mod)
{

#define PACKAGE_STR gettext("Package")
#define CLUSTER_STR gettext("Cluster")

#define  mod_info  ((Modinfo *) mod->info)
#define  mod_type_str(mod)   (((mod)->type == PACKAGE) ? PACKAGE_STR : \
							 CLUSTER_STR)
    char           *cp,
                   *cp1,
                   *cp2;
    char            buf[26];
    int             sizef = 0,
                    row = 3,
                    x,
                    ch;
    char            sz_fmt[] = "%-.3f Mbytes in %s";

    erase();

#define PROPS_FOR_PROMPT gettext("Properties for")
#define MODULE_ABBREV gettext("Abbreviation")
#define MODULE_VENDOR gettext("Vendor")
#define MODULE_VERSION gettext("Version")
#define MODULE_DESCRIP gettext("Description")
#define MODULE_BASEDIR gettext("Default location")
#define MODULE_EST_SIZES gettext("Estimated size")
#define MODULE_ARCHES gettext("Architectures supported")

    (void) mvprintw(1, 0, "%25s:  %s", PROPS_FOR_PROMPT, mod_info->name);

    (void) mvprintw(row++, 0, "%25s:  %s", MODULE_ABBREV, mod_info->pkgid);

    (void) mvprintw(row++, 0, "%25s:  %s", MODULE_VENDOR, mod_info->vendor);

    (void) mvprintw(row++, 0, "%25s:  %s", MODULE_VERSION, mod_info->version);

    (void) mvprintw(row, 0, "%25s:", MODULE_DESCRIP);

    /* split description into lines of < 50 characters */
    for (cp = mod_info->desc; cp && (int) strlen(cp) > 48; row++) {
	/* find a space, break line there */
	for (cp1 = cp + 48; cp1 && (*cp1 != ' '); cp1--);

	*cp1 = '\0';
	(void) mvprintw(row, 28, "%-48s", cp);
	*cp1 = ' ';
	cp = ++cp1;
    }
    if (cp)
        (void) mvprintw(row++, 28, "%-50s", cp);

    if (mod->type == PACKAGE) {
	(void) mvprintw(++row, 0, "%25s:  %s", MODULE_BASEDIR,
			mod_info->basedir);

	++row;
	(void) mvprintw(++row, 0, "%25s:", MODULE_EST_SIZES);
	if (mod_info->reqd_in_root > 0) {
	    (void) mvprintw(row + fs_size[sizef].x, fs_size[sizef].y, sz_fmt,
			    mod_info->reqd_in_root / MBYTE, "/");
	    ++sizef;
	}
	if (mod_info->reqd_in_usr > 0) {
	    (void) mvprintw(row + fs_size[sizef].x, fs_size[sizef].y, sz_fmt,
			    mod_info->reqd_in_usr / MBYTE, "/usr");
	    ++sizef;
	}
	if (mod_info->reqd_in_opt > 0) {
	    (void) mvprintw(row + fs_size[sizef].x, fs_size[sizef].y, sz_fmt,
			    mod_info->reqd_in_opt / MBYTE, "/opt");
	    ++sizef;
	}
	if (mod_info->reqd_in_var > 0) {
	    (void) mvprintw(row + fs_size[sizef].x, fs_size[sizef].y, sz_fmt,
			    mod_info->reqd_in_var / MBYTE, "/var");
	    ++sizef;
	}
	if (mod_info->reqd_in_export > 0) {
	    (void) mvprintw(row + fs_size[sizef].x, fs_size[sizef].y, sz_fmt,
			    mod_info->reqd_in_export / MBYTE, "/export");
	    ++sizef;
	}
	if (mod_info->reqd_in_usrown > 0) {
	    (void) mvprintw(row + fs_size[sizef].x, fs_size[sizef].y, sz_fmt,
			  mod_info->reqd_in_usrown / MBYTE, "/usr/openwin");
	    ++sizef;
	}
	row += (int) ((sizef + 1) / 2);
	(void) mvprintw(++row, 0, "%25s:  %s", MODULE_ARCHES,
			mod_info->arch);
    }
#define ANY_KEY_TO_RETURN gettext("Type any key to return to software selection menu: ")

    (void) mvprintw(LINES - 2, 4, ANY_KEY_TO_RETURN);

    (void) zgetch();
    erase();

#undef mod_info
}

static void     show_space_meter(void)
{
    int             row = LINES - 1;
    int             col = 48;
    int             firstrow = ROW1 + nmodlines;
    long            tenK = 10;
    long            rsize;	/* est. partition size req'd   */
    long            psize;	/* free space left in cur part */
    char            blanks[] = "                               ";
    char            edge[] =    "+-----------------------------+";
    char            sz_fmt[] = "|%-12.12s   %6.2f %7s|";
    char            unknown[] = "   ?  ";
    char            buf[15];
    char           *pfree_str;

    update_space();
    set_units(D_KBYTE);
    
    /*
     * display space needed/space used from bottom to top. # of filesystems
     * shown varies by machine type, going bottom to top makes the display
     * come out correctly.
     */
    (void) mvprintw(row, col, edge);

    /* should be a way to do this in a loop... */
    if (get_machinetype() == SERVER) {
	/*
	 * roll the space for /export/exec and /export/root into /export
	 */
	rsize = get_space_used(lfs[EXP_EXEC_FS].mnt_pt);
	rsize += get_space_used(lfs[EXP_ROOT_FS].mnt_pt);
	rsize += get_space_used(lfs[EXPORT_FS].mnt_pt);

	if (rsize > tenK) {
	    psize = mnt_pnt_size(lfs[EXPORT_FS].mnt_pt);
	    if (psize > 0) {
		(void) sprintf(buf, "%6.2f",
			       (float) (psize - rsize) / KBYTE);
		pfree_str = buf;
	    } else
		pfree_str = unknown;

	    (void) mvprintw(--row, col, sz_fmt, lfs[EXPORT_FS].mnt_pt,
			    rsize / KBYTE, pfree_str);

	}
    }
    
    if (rsize = get_space_used(lfs[OPT_FS].mnt_pt)) {
	psize = mnt_pnt_size(lfs[OPT_FS].mnt_pt);
	if (psize > 0) {
	    (void) sprintf(buf, "%6.2f", (float) (psize - rsize) / KBYTE);
	    pfree_str = buf;
	} else
	    pfree_str = unknown;

	(void) mvprintw(--row, col, sz_fmt, lfs[OPT_FS].mnt_pt,
			(float) (rsize / KBYTE), pfree_str);
    }

    rsize=get_space_used(lfs[USR_OWN_FS].mnt_pt);
    if (psize = mnt_pnt_size(lfs[USR_OWN_FS].mnt_pt)) {
	if (psize > 0) {
	    (void) sprintf(buf, "%6.2f", (float) (psize - rsize) / KBYTE);
	    pfree_str = buf;
	} else
	    pfree_str = unknown;

	(void) mvprintw(--row, col, sz_fmt, lfs[USR_OWN_FS].mnt_pt,
			(float) (rsize / KBYTE), pfree_str);
	
	rsize=0;       /* don't add in to /usr */
    }

    rsize += get_space_used(lfs[USR_FS].mnt_pt);
    if (rsize > tenK) {
	psize = mnt_pnt_size(lfs[USR_FS].mnt_pt);
	if (psize > 0) {
	    (void) sprintf(buf, "%6.2f", (float) (psize - rsize) / KBYTE);
	    pfree_str = buf;
	} else
	    pfree_str = unknown;

	(void) mvprintw(--row, col, sz_fmt, lfs[USR_FS].mnt_pt,
			(float) (rsize / KBYTE), pfree_str);
    }

    rsize=get_space_used(lfs[VAR_FS].mnt_pt);
    if (psize = mnt_pnt_size(lfs[VAR_FS].mnt_pt)) {
	if (psize > 0) {
	    (void) sprintf(buf, "%6.2f", (float) (psize - rsize) / KBYTE);
	    pfree_str = buf;
	} else
	    pfree_str = unknown;

	(void) mvprintw(--row, col, sz_fmt, lfs[VAR_FS].mnt_pt, rsize / KBYTE,
			pfree_str);
	
	rsize=0;       /* don't add in to / */
    }

    if (rsize += get_space_used(lfs[ROOT_FS].mnt_pt)) {
	psize = mnt_pnt_size(lfs[ROOT_FS].mnt_pt);
	if (psize > 0) {
	    (void) sprintf(buf, "%6.2f", (float) (psize - rsize) / KBYTE);
	    pfree_str = buf;
	} else
	    pfree_str = unknown;

	(void) mvprintw(--row, col, sz_fmt, lfs[ROOT_FS].mnt_pt,
			(float) (rsize / KBYTE), pfree_str);
    }
    (void) mvprintw(--row, col, "|         Mbytes req'd   free |");
    (void) mvprintw(--row, col, edge);

    for (--row; row >= firstrow; row--)
	(void) mvprintw(row, col, blanks);
}
