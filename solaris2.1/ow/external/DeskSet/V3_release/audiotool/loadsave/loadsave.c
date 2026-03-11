/* Copyright (c) 1990 by Sun Microsystems, Inc. */
#ident	"@(#)loadsave.c	1.15	91/07/18 SMI"


#include <stdio.h>
#include <sys/types.h>
#include <sys/param.h>
#include <sys/stat.h>
#include <errno.h>
extern	char *sys_errlist[];

#include "loadsave_panel_impl.h"
#include "loadsave_panel.h"
#include "atool_i18n.h"

#ifndef TRUE
#define TRUE            1
#endif /*!TRUE*/

#ifndef FALSE
#define FALSE            0
#endif /*!FALSE*/

/* local functions */
void	concat_path(char *path, char *dir, char *file);
void	parse_path(char *path, char *dir, char *file);

int	load(struct file_panel_data *fdp);
int	save(struct file_panel_data *fdp);
int	import(struct file_panel_data *fdp);

#ifdef MAIN
#include <xview/panel.h>

/* 
 * Example usage
 */
main(int argc, char **argv)
{
	char		*prog;
	ptr_t		panel;
	
	prog = argv[0];

	/*
	 * As the default, use the current directory as a pointer to
	 * the message object (.mo) file(s). dgettext() will search for
	 * the file(s) in the "./<current_locale>/LC_MESSAGES" directory.
	 * Change the bindtextdomain() path argument if the .mo files
	 * reside in some other location.
	 */
#ifndef OWV2
	bindtextdomain("atool_labels", ".");
#endif

	/*
	 * Initialize XView.
	 * As the default, use the current directory as a pointer to
	 * the the Resource Database (.db) file. XView will search for
	 * the file in the "./<current_locale>/app-defaults" directory.
	 * Change the value of XV_LOCALE_DIR if the .db file resides
	 * in some other location.
	 */
	
	xv_init(XV_INIT_ARGC_PTR_ARGV, &argc, argv,
#ifndef OWV2
		XV_USE_LOCALE, TRUE,
		XV_LOCALE_DIR, ".",
#endif
		0);

	if ((panel = FilePanel_Init(NULL, load, save, import, NULL)) == NULL)
		fprintf(stderr, "%s: %s\n", prog, 
		    /* STRING_EXTRACTION atool_labels : 
		     * Xview error - panel was not created
		     */
		    MGET("could not create file box panel"));
	FilePanel_Show(panel, LS_Load);

	xv_main_loop(FilePanel_Gethandle(panel));
	fflush(stderr);
	exit(0);
}

/*
 * Stub call back functions for testing only
 */
load(struct file_panel_data *fdp)
{
	char			*path;
        
	path = FilePanel_Getpath(fdp);
	fprintf(stderr, "Load from %s.\n", path);
}

save(struct file_panel_data *fdp)
{
	char			*path;
        
	path = FilePanel_Getpath(fdp);
	fprintf(stderr, "Save to %s.\n", path);
}

import(struct file_panel_data *fdp)
{
	char			*path;
        
	path = FilePanel_Getpath(fdp);
	fprintf(stderr, "Import from %s.\n", path);
}
#endif

/*
 * Create a File Data Panel
 */
ptr_t
FilePanel_Init(ptr_t owner,
               int (*load_proc) (/*XXX*/),
	       int (*save_proc) (/*XXX*/),
	       int (*import_proc) (/*XXX*/),
	       int (*filt_proc) (/*XXX*/))
{
	struct file_panel_data	*dp;

	/* allocate storage for file panel data */
	if ((dp = (struct file_panel_data *)calloc(1, sizeof (*dp))) == NULL)
		return (NULL);
	if ((dp->dir = (char *) calloc(MAXPATHLEN, sizeof (char))) == NULL)
		return (NULL);
	if ((dp->file = (char *) calloc(MAXPATHLEN, sizeof (char))) == NULL)
		return (NULL);
	if ((dp->path = (char *) calloc(MAXPATHLEN, sizeof (char))) == NULL)
		return (NULL);

	dp->owner = owner;

	/* init call backs */
	dp->load_proc = load_proc;
	dp->save_proc = save_proc;
	dp->import_proc = import_proc;
	dp->filt_proc = filt_proc;

	/* Init the file panel window */
	dp->panel = FilePanel_INIT(owner, (ptr_t)dp);
	if (dp->panel == NULL) {
		(void) free((ptr_t)dp);
		return (NULL);
	}

	/* Init panel DIR_STR and dp->dir with $cwd */
#ifdef SVR4
	if (getcwd(dp->dir, MAXPATHLEN))
#else
	if (getwd(dp->dir))
#endif
	    FilePanel_SETDIR(dp->panel, dp->dir);
	
	return ((ptr_t) dp);
}


/*
 *	Set the left lower footer of the panel
 */
void
FilePanel_Setfooter(ptr_t idp, char *str)
{
	struct file_panel_data	*dp;

	dp = (struct file_panel_data *)idp;
	FilePanel_SETLEFTFOOTER(dp->panel, str);
}

/*
 *	Return the file name from the file field of the file panel.
 */
char *
FilePanel_Getfile(ptr_t idp)
{
	struct file_panel_data	*dp;

	dp = (struct file_panel_data *)idp;

	FilePanel_GETFILE(dp->panel, dp->file);
	return (dp->file);
}

/*
 *	Return the directory name from the directory field of the file panel.
 */
char *
FilePanel_Getdirectory(ptr_t idp)
{
	struct file_panel_data	*dp;

	dp = (struct file_panel_data *)idp;

	FilePanel_GETDIR(dp->panel, dp->dir);
	return (dp->dir);
}

/*
 *	Return a full path name generated from the directory and file fields of
 *	the file panel.
 */
char *
FilePanel_Getpath(ptr_t idp)
{
	struct file_panel_data	*dp;

	dp = (struct file_panel_data *)idp;

	FilePanel_GETFILE(dp->panel, dp->file);
	FilePanel_GETDIR(dp->panel, dp->dir);
	concat_path(dp->path, dp->dir, dp->file);
	return (dp->path);
}

/*
 *	Given a full path name, set the direcory and file fields of
 *	the file panel.
 *	Return TRUE if successful, FALSE if bad directory.
 */
int
FilePanel_Setpath(ptr_t idp, char *path)
{
	struct file_panel_data	*dp;
	struct stat		ps;	/* path's file stats */

	dp = (struct file_panel_data *)idp;

	/* clear footer */
	FilePanel_Setfooter(dp, "");

	/* parse path into a directory and a file name */
	parse_path(path, dp->dir, dp->file);

	/* verify path */
	if (stat(dp->dir, &ps) < 0) {
		FilePanel_Setfooter(dp, sys_errlist[errno]);
		return(FALSE);
	}

	/* verify it's a directory */
	if (!S_ISDIR(ps.st_mode)) {
		FilePanel_Setfooter(dp, 
		    /* STRING_EXTRACTION atool_labels : 
		     * invalid directory path
		     */
		    MGET("Not a Directory") );
		return(FALSE);
	}
	
	/* if full path is a directory, just set directory field */
	if ((stat(path, &ps) == 0) &&  (S_ISDIR(ps.st_mode))) {
		(void) strcpy(dp->dir, path);
		*(dp->file) = '\0';
		FilePanel_SETDIR(dp->panel, dp->dir);
		FilePanel_SETFILE(dp->panel, "");
		return(TRUE);
	} 

	FilePanel_SETDIR(dp->panel, dp->dir);
	FilePanel_SETFILE(dp->panel, dp->file);
	return(TRUE);
}

/* set encoding setting for filebox (only shown durin Save As...) */
void
FilePanel_Setencoding(ptr_t idp, int encoding)
{
	struct file_panel_data	*dp;

	dp = (struct file_panel_data *)idp;

	FilePanel_SETENCODING(dp->panel, encoding);
}

/* get encoding setting from filebox */
int
FilePanel_Getencoding(ptr_t idp)
{
	struct file_panel_data	*dp;

	dp = (struct file_panel_data *)idp;

	return (FilePanel_GETENCODING(dp->panel));
}

/* Return the File Data Panel owner handle */
ptr_t
FilePanel_Getowner(ptr_t idp)
{
	struct file_panel_data	*dp;

	dp = (struct file_panel_data *)idp;
	return ((ptr_t)dp->owner);
}

/* Return the File Data Panel window handle */
ptr_t
FilePanel_Gethandle(ptr_t idp)
{
	struct file_panel_data	*dp;

	dp = (struct file_panel_data *)idp;
	return ((ptr_t)dp->panel);
}
/* Pop up the File Data Panel */
void
FilePanel_Show(ptr_t idp, FilePanel_Mode mode)
{
	struct file_panel_data	*dp;

	dp = (struct file_panel_data *)idp;

	/* Make sure the panel info is current */
	FilePanel_SHOW(dp->panel, mode);
}

/* Dismiss the File Data Panel */
void
FilePanel_Unshow(ptr_t idp)
{
	struct file_panel_data	*dp;

	dp = (struct file_panel_data *)idp;
	FilePanel_UNSHOW(dp->panel);
}

/* concatonate the directory and file names to make one full path name */
void
concat_path(char *path, char *dir, char *file)
{
	if (*dir == '\0')
		/* just copy the file name */
		sprintf(path, "%s", file);
	else
		/* create a full path name */
		sprintf(path, "%s/%s", dir, file);
}

/* 
 * parse the path name into a directory and a file.
 * if there are no directory dividers (/), then assume it's
 * just a file name and return a null directory
 */
void
parse_path(char *path, char *dir, char *file)
{
	int		dir_exists;	/* true if directory component exists */
	char		*p;

	p = path;
	/* look for a directory separator (/) */
	while ((*p != '\0') && (*p != '/')) p++;

	if (*p == '\0') {
		/* directory component does not exist */
		*dir = '\0';
		(void) strcpy(file, path);
	} else {
		/* directory component exists, find start of file name */
		p = path;
		p += strlen(path) - 1;
		while (*p != '/') p--;

		/* copy file name */
		(void) strcpy(file, p+1);

		/* copy dir name */
		(void) strncpy(dir, path, p - path);
		/* strncpy does not null terminate */
		dir[p - path] = '\0';
	}
}
