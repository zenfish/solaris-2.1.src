/*
 * Copyright (c) 1992 SunSoft, Inc.  All Rights Reserved
 */

#ident  "@(#)software.h 1.2 92/07/30"

/*	"$SunId: @(#)software.h 1.15 92/04/27 SMI [RMTC] $"	*/

#ifndef SWM_SOFTWARE_H
#define	SWM_SOFTWARE_H

#include "defs.h"
#include "hash.h"
#include <sys/param.h>

typedef	enum class {
	OPTIONAL = 0,
	RECOMMENDED = 1,
	REQUIRED = 2,
	UNBUNDLED = 3,
	ENDCLASS = 4
} Class;

typedef enum type {
	PACKAGE = 0,
	CLUSTER = 1,
	UNBUNDLED_4X = 2,
	ENDTYPE = 3
} Type;

typedef enum file_type {
	UNKNOWN = 0,		/* don't known anything about the file */
	TEXTFILE = 1,		/* generic text file, no specific type yet */
	ASCII = 2,		/* ascii text file */
	POSTSCRIPT = 3,		/* postscript text file */
	RUNFILE = 4,		/* generic executable, no specifics yet */
	EXECUTABLE = 5,		/* executable [shell script] */
	ROLLING = 6,		/* "rolling" demo (unimplemented) */
	ICONFILE = 7,		/* generic icon file, unknown specific format */
	X11BITMAP = 8,		/* X11 bitmap icon */
	PIXRECT = 9		/* pixrect bitmap icon */
} FileType;

typedef struct file {
	char		*path;	/* path relative to product dir */
	char		*name;	/* external name (not used) */
	FileType	type;	/* ascii, postscript, exec, pixrect, etc. */
	char		*args;	/* command-line args (for scripts) */
	void		*data;	/* file data (icon image, etc.) */
} File;

/*
 * XXX values used as indices
 * for media type strings
 */
typedef enum media_type {
	ANYTYPE = 0,
	CDROM = 1,
	MOUNTED_FS = 2,
	TAPE = 3,
	FLOPPY = 4,
	REMOVABLE = 5,
	INSTALLED = 6,
	ENDMTYPE = 7
} MediaType;

#define	MAXMAIL		1024

/*
 * Defines where BASEDIR default specified (basesrc, below)
 */
#define	BASE_UNSPEC	0x0		/* no BASEDIR specified */
#define	BASE_PKG	0x1		/* BASEDIR specified at package level */
#define	BASE_PARENT	0x2		/* BASEDIR spec'd in cluster/parent */

/*
 * Status bits
 *	NB:  selected and loaded are NOT mutually exclusive
 */
#define	UNSELECTED	0x0
#define	SELECTED	0x1
#define	LOADED		0x2	/* loaded in some form */
#define	PLOADED		0x4	/* partially loaded */
#define	VLOADED		0x8	/* different version loaded */
#define	MOUNTED		0x10	/* mounted (media only) */

#define	ISMOUNTED(s)	((s) & MOUNTED)
#define	MOUNT(s)	((s) |= MOUNTED)
#define	UNMOUNT(s)	((s) &= ~MOUNTED)

#define	ISLOADED(s)	((s) & LOADED)
#define	ISSELECTED(s)	((s) & SELECTED)

#define	SELECT(s)	((s) |= SELECTED)
#define	DESELECT(s)	((s) &= ~SELECTED)

#define	LOAD(s)		((s) |= LOADED)
#define	UNLOAD(s)	((s) &= ~(LOADED|PLOADED|VLOADED))

/*
 * The category structure is used to maintain the list
 * of categories represented by the software on a piece
 * of media.
 */
typedef struct category {
	char		*cat_name;	/* name of category */
	struct modlist	*cat_contents;	/* modules in category */
	struct media	*cat_media;	/* back pointer to media */
	struct category	*cat_next;	/* next on list */
} Category;

#define	MAXCATNAMELEN	256

/*
 * Media structure -- this can correspond to a directory
 *	on a mounted file system, a CD platter, a floppy
 *	disk, a tape cartridge, etc.  We allocate one of
 *	these structures every time the user looks at a
 *	new piece of media or directory.
 */
typedef struct media {
	MediaType med_type;		/* type, status */
	int	med_status;		/* loaded, unloaded */
	char	*med_host;		/* host where media resides */
	char	*med_device;		/* device name, e.g., "/dev/sr0c" */
	char	*med_dir;		/* directory or mount point */
	char	*med_volume;		/* volume name for removable media */
	List	*med_hash;		/* hashed list of modules on media */
	int	med_nmods;		/* number on contents list */
	struct category	med_categories;	/* list of software categories */
	struct modlist 	*med_contents;	/* list of packages on media or dir */
	struct media	*med_next;	/* next piece of media or dir */
} Media;

/*
 * The modlist structure is used to implement most
 * of the linked lists of modules.
 */
typedef struct modlist {
	struct module	*ml_data;	/* actual module information */
	struct modlist	*ml_next;	/* next module on this list */
} Modlist;

typedef struct depend {
	char	*pkgid;			/* package identifier */
	char	*version;		/* package version (optional) */
	char	*arch;			/* package architecture (optional) */
	struct depend *next;		/* next dependency on list */
} Depend;

/*
 * The modinfo structure contains per cluster or per
 * package information.  There can be only one per
 * uniquely named component.
 */
typedef struct module {
	char	*prod_name;	/* product name */
	char	*full_name;	/* full name of package/cluster */
	char	*short_name;	/* short name of package/cluster */
	char	*hash_name;	/* unique for hashing (short + arch + vers) */
	char	*dir_name;	/* package/cluster directory, rel to prod_dir */
	char	*desc;		/* description of component */
	char	*vendor;	/* Vendor for package */
	char	*version;	/* Version of package */
	char	*arch;		/* Architecture supported by package */
	char	*category;	/* category of package */
	char	*classes;	/* classes for package */
	char	*pkgtype;	/* package type */
	char	basedir[MAXPATHLEN]; /* package specific default base dir */
	char	*instdir;	/* current installation base directory */
	int	basespec;	/* where BASEDIR specified */
	int	basei;		/* index for reqd[ABS][BASEDIR] */
	File	**text;		/* file-based description of product */
	File	**demo;		/* file-based demo program/script */
	File	*install;	/* file-based installation script */
	File	*icon;		/* file-based icon */
	char	*instdate;	/* date installed (for /var/sadm/pkg only) */
	char	*email;		/* e-mail contact for help */
	char	*hotline;	/* phone contact for help */
	Class	class;		/* required, recommended, etc. */
	Type	type;		/* cluster, package, unbundled_4x */
	int	status;		/* selected, loaded, etc. */
	long	reqd[2][FS_MAX]; /* space required */
	int	refcnt;		/* number of times selected */
	int	gen;		/* generation number */
	Depend	*pdepends;	/* list of package dependencies */
	Depend	*idepends;	/* list of package incompatibilities */ 
	Depend	*rdepends;	/* list of package reverse dependencies */
	Modlist	*parent;	/* clusters claiming this module */
	Modlist	*component;	/* clusters/modules claimed by this cluster */
	struct module *product;	/* back-pointer to product */
	Media	*media;		/* back-pointer to media */
} Module;

extern List	*avail_mods;	/* hashed list of available modules */

extern Media	*avail_media;	/* list of media/directories we have read */
extern Media	*inst_media;	/* list of installed modules */

extern int	notinstalled;	/* selected for install but not yet installed */
extern int	notremoved;	/* ditto for removed */

#ifdef __STDC__
extern void	software_init(void);
extern void	set_media(Media *);
extern Media	*get_media(void);
extern void	set_category(Category *);
extern Category	*get_category(void);
extern Media	*find_media(MediaType, char *, char *, char *, char *);
extern Media	*mount_media(MediaType, char *, char *, char *, char *, char *);
extern Media	*load_media(MediaType, char *, char *, char *, char *);
extern void	unload_media(MediaType, char *, char *, char *, char *, int);
extern Media	*load_installed(char *);
extern void	clear_installed(char *);
extern char	*load_label(char *, char *);
extern int	runfile(File *);
extern char	*hashname(char *, char *, char *);
extern void	add_installed(Module *, char *);
extern void	install_software(void);
extern void	remove_software(void);
extern int	incluster(Module *, Module *);
extern int	fsindex(char *, int);
extern void	fsparam(int, u_long *, u_long *);
extern void	calc_cluster_space(Module *, Module *);
extern int	toggle_module(Module *, Function);
extern void	set_pkg_dir(Module *);
extern void	pkg_exec(Node *);
extern void	show_file_menu(File **, char *, char *, char *, char *);
extern void	load_depend(Module *, char *, char *, char *);
extern void	order_pkgs(Media *);
#else
extern void	software_init();
extern void	set_media();
extern Media	*get_media();
extern void	set_category();
extern Category	*get_category();
extern Media	*find_media();
extern Media	*mount_media();
extern Media	*load_media();
extern void	unload_media();
extern Media	*load_installed();
extern void	clear_installed();
extern char	*load_label();
extern int	runfile();
extern char	*hashname();
extern void	add_installed();
extern void	install_software();
extern void	remove_software();
extern int	incluster();
extern int	fsindex();
extern void	fsparam();
extern void	calc_cluster_space();
extern int	toggle_module();
extern void	set_pkg_dir();
extern void	pkg_exec();
extern void	show_file_menu();
extern void	load_depend();
extern void	order_pkgs();
#endif

#endif	/* !SWM_SOFTWARE_H */
