/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ifndef lint
#ident "@(#)disk_ui.h 1.5 92/06/19"
#endif

/*
 * this structure is for remembering the status of each disk: whether it has
 * been `modified' or not.  Define `modified' to mean that the partitioning
 * has been committed.
 */
typedef enum diskstat
{
    UNMODIFIED = 0,
    MODIFIED = 1,
    CORRUPTED = 2
} Diskstat;

typedef struct diskinfo
{
    struct disk    *dinfo;	/* disk name from disk code    */
    short           status;	/* { MODIFIED | UNMODIFIED }   */
} Disk;

extern void            do_disks(void);
extern void            set_disk_list(struct disk *list);
extern struct disk    *init_disk_list(void);
