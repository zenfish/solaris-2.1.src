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

#ident	"@(#)structs.h 1.3 92/06/23"

struct req_props {
	int		silent; 
	int		checksum;
	int		interactive;
	char		*spool;
	char		*admin_file;
	char		*basedir;
};
typedef struct req_props	REQ_PROPS;


struct package_def {
	struct modinfo		*info;
	struct package_def	*next;
	int			status;
};
typedef struct package_def	Package_def;

/*
 * The structure which contains admin file values
 */
struct admin_files {
	char	*mail;
	char	*instance;
	char	*partial;
	char	*runlevel;
	char	*idepend;
	char	*rdepend;
	char	*space;
	char	*setuid;
	char	*action;
	char	*conflict;
	char	*basedir;
};
typedef struct admin_files	Admin_file;

#define NUMPARTS 8	/* # of partitions per disk */

/* Typedefs */
typedef struct {
	char	mount_pt[MAXPATHLEN];
	char	part_name[MAXPATHLEN];
	char	fs_type[64];
} mount_list_t;

struct fs
{
    char	*name;
    char	*size;
    struct fs	*next;
};

/*
 * ERROR/NOERR defines
 */
#define	NOERR	0
#define ERROR	1
#define WARNING	2

/*
 * installation status values
 */
#define UNTOUCHED	0	/* The product was not installed */
#define INSTALLED	1	/* The product was completly installed */
#define PARTIALLY	2	/* The product was partially installed */

#define NMOUNTS		 40

