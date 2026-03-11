/* Copyright (c) 1990 by Sun Microsystems, Inc. */

#ifndef _MULTIMEDIA_LOADSAVE_PANEL_H
#define	_MULTIMEDIA_LOADSAVE_PANEL_H

#ident	"@(#)loadsave_panel.h	1.7	91/07/16 SMI"

#include <atool_types.h>

typedef enum {
	LS_Load,
	LS_Save,
	LS_Insert
} FilePanel_Mode;

/* Define public interfaces */
extern ptr_t	FilePanel_Init(ptr_t owner,
	int (*load_proc) (/*XXX*/),
	int (*save_proc) (/*XXX*/),
	int (*import_proc) (/*XXX*/),
	int (*filt_proc) (/*XXX*/));
extern ptr_t	FilePanel_Gethandle(ptr_t idp);
extern ptr_t	FilePanel_Getowner(ptr_t idp);
extern void	FilePanel_Show(ptr_t idp, FilePanel_Mode mode);
extern void	FilePanel_Unshow(ptr_t idp);

extern int	FilePanel_Setpath(ptr_t idp, char *path);	/* set the path name */
extern char	*FilePanel_Getpath(ptr_t idp);	/* get the path name */
extern char	*FilePanel_Getfile(ptr_t idp);	/* get the file name */
extern char	*FilePanel_Getdirectory(ptr_t idp);	/* get the dir name */
extern void	FilePanel_Setfooter(ptr_t idp, char *str);	/* set the path name */
extern void	FilePanel_Setencoding(ptr_t idp, int encoding);
extern int	FilePanel_Getencoding(ptr_t idp);

#endif /* !_MULTIMEDIA_LOADSAVE_PANEL_H */
