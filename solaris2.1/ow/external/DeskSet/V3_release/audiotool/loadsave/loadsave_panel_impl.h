/* Copyright (c) 1990 by Sun Microsystems, Inc. */

#ifndef _MULTIMEDIA_LOADSAVE_PANEL_IMPL_H
#define	_MULTIMEDIA_LOADSAVE_PANEL_IMPL_H

#ident	"@(#)loadsave_panel_impl.h	1.7	91/07/16 SMI"

#define USE_GFM			/* use DevGuide file box */

#include <atool_types.h>
#include "loadsave_panel.h"

/* Map panel item handle fields in case Guide names change */
#define	FILE_PANEL	Popup
#define	DIR_STR		Dir_field
#define	FILE_STR	File_field
#define	SAVE_BUTTON	Save_button
#define	LOAD_BUTTON	Load_button
#define	IMPORT_BUTTON	Import_button

#define	STRCPY	(void) strcpy
#define	SPRINTF	(void) sprintf

struct file_panel_data {
	ptr_t                 owner;	/* handle to owner of file panel */
	ptr_t                 panel;	/* handle to file panel */
	int			ioff;	/* start import at this byte offset */

	/* audio path name */
	char			*dir;
	char			*file;
	char			*path;

	/* call backs for buttons, etc. */
	int			(*load_proc)();
	int			(*save_proc)();
	int			(*import_proc)();
	int			(*filt_proc)();
};

/* struct to map between audio hdr encodings and UI object setting values */
struct file_panel_encodings {
	int			encoding;
	int			setting;
};

/* Define private interfaces */
extern ptr_t  FilePanel_INIT(ptr_t owner, ptr_t dp);
extern void     FilePanel_SHOW(ptr_t fp, FilePanel_Mode mode);
extern void     FilePanel_UNSHOW(ptr_t fp);

extern void     FilePanel_SETFILE(ptr_t fp, char *file);
extern void     FilePanel_SETDIR(ptr_t fp, char *dir);
extern void	FilePanel_SETENCODING(ptr_t fp, int encoding);
extern void	FilePanel_GETFILE(ptr_t fp, char *file);
extern void	FilePanel_GETDIR(ptr_t fp, char *dir);
extern int	FilePanel_GETENCODING(ptr_t fp);
extern void     FilePanel_SETLEFTFOOTER(ptr_t fp, char *str);
extern void     FilePanel_SETLABEL(ptr_t fp, char *str);

#endif /* !_MULTIMEDIA_LOADSAVE_PANEL_IMPL_H */
