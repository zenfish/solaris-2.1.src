#ifndef lint
#ident    "@(#)disk.h 1.8 92/07/14 SMI"
#endif  lint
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

/*
#include <sys/dklabel.h>
#include <sys/dkio.h>
*/
#include <stdio.h>
#include <sys/param.h>

#ifndef _DISK_H
#define _DISK_H

#ifndef NUMPARTS
#define NUMPARTS 8
#endif

/* disk display units */
typedef enum {PRES_NO=0, PRES_YES=1} Pres_t;

/* disk states */
typedef enum {D_OK=0, D_BADCTRL=1, D_UNKNOWN=2, D_GEOM=3, D_VTOC=4} Dstate_t;

struct parts {  
    int       start_cyl;
    daddr_t   num_blocks;
    char      mount_pt[MAXPATHLEN];
    Pres_t    preserve;               /* don't change this partition */
};

struct disk {
    struct disk  *next;
    char         name[MAXPATHLEN];    /* short name of device */
    char         path[MAXPATHLEN];    /* fully qualified pathname */
    Dstate_t     state;               /* disk state */
    int          ncyl;                /* number of cylinders */
    int          nhead;               /* number of heads */
    int          nsect;               /* number of sectors */
    int          freehog;             /* number of free hog part */
    int          commit;              /* flag for initial disk set up */
    int          comm_hog;            /* committed free hog */
    int          c_status;            /* status of slice 2 (c part) */
    int          comm_c_status;       /* committed slice 2 status */
    struct parts part[NUMPARTS];    
    struct parts comm[NUMPARTS];    
    struct parts orig[NUMPARTS];    
};

/* struct for passing params in find_disk */
struct mnt_pnt {
    struct disk *dp;
    int         slice;
};

extern struct disk *disk;  

extern char err_text[];

/****************************************************/
/* macros for accessing parts of the disk structure */

/* #define PART(i) current_disk->part[i] */

#define next_disk(disk)    ((disk)->next)
#define disk_name(disk)    (disk->name)
#define disk_state(disk)   (disk->state)
#define free_hog(disk)     (disk->freehog)
#define touch2(disk)     (disk->c_status)

/* macros for accessing components of part struct */
#define start(disk, p)     (disk->part[p].start_cyl)
#define size(disk, p)      (disk->part[p].num_blocks)
#define mount(disk, p)     (disk->part[p].mount_pt)
#define preserve(disk, p)  (disk->part[p].preserve)

/*****************************************************/

/* Error return codes */
#define D_OK          0
#define D_NODISK     -1  /* current disk not set */
#define D_BADARG     -2  /* incorrect argument to func */
#define D_FREEHOG    -3  /* can't set free hog to a preserved slice */
#define D_NOSPACE    -4  /* not enough space on disk */
#define D_DUPMNT     -5  /* duplicate mount point */
#define D_UPDATE     -6  /* can't update free hog due to a preserved slice */
#define D_NOMNT      -7  /* can't preserve a slice with no mount point */
#define D_CHANGED    -8  /* can't preserve a slice that has been changed */
#define D_CANTPRES   -9  /* this mount point can't be preserved */
#define D_PRESERVED  -10 /* can't update a preserved slice */
#define D_BADDISK    -11 /* can't update this disk */

/* check disk error return codes */
#define D_ZERO       -11 /* size is less then 1 cylinder */
#define D_OVER       -12 /* overlapping slices */

/* check disk warning return codes */
#define D_BEGIN      1   /* a slice doesn't start at beginning of disk */
#define D_END        2   /* a slice doesn't go to end of disk */
#define D_GAP        3   /* gaps between slices */


/* disk display units */
typedef enum {D_MBYTE=0, D_KBYTE=1, D_BLOCK=2, D_CYLS=3, D_BYTE=4} Units_t;

/* installation type */
typedef enum {D_STANDALONE=0, D_SERVER=1, D_DATALESS=2} Install_t;

/* label source */
typedef enum {D_NONE=0, D_DEFAULT=1, D_EXISTING=2, D_SAVED=3} Label_t;

/****************************************************/
/* function prototypes                              */

struct disk *find_disks();
struct disk * _load_disks();

void init_disk(struct disk *, Label_t);
int set_free_hog(struct disk *, int);
int set_start(struct disk *, int, int);
int set_size(struct disk *, int, daddr_t);
int set_mnt_pnt(struct disk *, int, char *);
int set_preserve(struct disk *, int, Pres_t);

void set_units(Units_t);
Units_t get_units();
void set_type(Install_t);
Install_t get_type();
void set_clients(int);
int get_clients(void);
void set_client_swap(int);
int get_client_swap(void);

daddr_t blocks2size(struct disk *, daddr_t);
daddr_t size2blocks(struct disk *, daddr_t);
daddr_t disk_size(struct disk *);

int commit_disk(struct disk *);
void undo_disk(struct disk *);
int find_mnt_pnt(char *, struct mnt_pnt *);
daddr_t mnt_pnt_size(char *);

int chk_disks();
int label_disks();
int newfs_disks();

int gen_inst(char *, char *);

#endif /* _DISK_H */
