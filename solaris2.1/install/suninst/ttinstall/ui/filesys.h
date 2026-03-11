/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ifndef lint
#ident "@(#)filesys.h 1.6 92/06/23"
#endif

/*
 * Space overhead required by ufs/ffs
 */
#define DSK_OVERHEAD .15

/*
 * error returns from filesys_ok() used in install.c and filesys.c
 */
#define NO_ROOT			1 << 1
#define NO_SWAP			1 << 2
#define EXPORT_TOO_SMALL	1 << 3
#define ROOT_TOO_SMALL		1 << 4
#define USR_TOO_SMALL		1 << 5
#define OPT_TOO_SMALL		1 << 6
#define USR_OWN_TOO_SMALL	1 << 7
#define EXPORT_EXEC_TOO_SMALL	1 << 8
#define EXPORT_ROOT_TOO_SMALL	1 << 9
#define EXPORT_SWAP_TOO_SMALL	1 << 10

/*
 * allowable lengths in filesystem structures
 */
#define HN_LEN  55
#define IP_ADDR 35
#define MNT_PT  35
#define PATHLEN 60

/*
 * symbolic def's for the various filesystems we track space used and space
 * free info for.
 * 
 * ROOT, USR, OPT, SWAP, VAR are obvious.
 * 
 * USR_OWN is for any space used by packages being put into /usr/openwin track
 * separately in case we have to split /usr/openwin out of /usr so that /usr
 * fits into a 105MB disk.
 * 
 * EXP* are for the software packages that get installed for diskless and
 * dataless clients.  EXP_EXEC contains the /usr and /usr/kvm filesystems for
 * heterogeneous (different architecture from server) clients, EXP_ROOT is
 * where all root packages get spooled for diskless clients (this is really
 * obnoxious, they get put out there even if the server is only serving
 * dataless clients...)  EXP_HOME and EXP_SWAP are not really used, but I
 * might as well put them in here
 * 
 */
typedef enum filesys
{
    ROOT_FS = 0,
    USR_FS = 1,
    USR_OWN_FS = 2,
    OPT_FS = 3,
    SWAP_FS = 4,
    VAR_FS = 5,
    EXP_EXEC_FS = 6,
    EXP_SWAP_FS = 7,
    EXP_ROOT_FS = 8,
    EXP_HOME_FS = 9,
    EXPORT_FS = 10
} FileSys;

#define	N_LOCAL_FS 11

/*
 * filesystem name and size required for it, size is based on the current
 * software selection
 * 
 * unsigned ints handles sizes up to: 4294967295 (from limits.h)
 */

struct local_fs
{
    char            mnt_pt[MAXPATHLEN];	/* mount point            	     */
    unsigned int    reqd;	/* space required in Kbytes 	     */
    unsigned int    needed;	/* total space configured in Kbytes  */
                                /* e.g. includes filesystems rolled  */
			        /* into this one.                    */
    unsigned int    configed;	/* configured part size in Kbytes    */
    unsigned int    err;	/* err-code returned by filesys_ok() */
};

typedef struct local_fs LocalFS;

/*
 * Stuff for dealing with dataless client filesystems
 */
typedef enum cfstype
{
    CLIENT_USR = 0,
    CLIENT_KVM = 1,
    CLIENT_OPT1 = 2,
    CLIENT_OPT2 = 3
} CfsType;

#define N_CLIENT_FS 4

struct client_fs
{
    char            mnt_pt[MAXPATHLEN];	/* local mount point                */
    char            hostname[HN_LEN];	/* Fileserver's hostname            */
    char            ip_addr[IP_ADDR];	/* Fileserver's IP address          */
    char            export_path[MAXPATHLEN];	/* fullpath to filesystem on
						 * server */
};

typedef struct client_fs ClientFS;

/*
 * hook to an array of local filesystem local_fs structures
 * 
 * array is defined in fsinfo.c
 */
extern LocalFS  lfs[];

/*
 * hook to an array of client filesystem client_fs structures
 * 
 * array is defined in filesys.c
 */
extern ClientFS cfs[];

/*
 * functions exported by filesys.c
 */
extern long            get_space_used(char *fsname);
extern int             filesys_ok(void);
extern int             any_filesys(void);
