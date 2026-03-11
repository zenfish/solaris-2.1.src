#ident   "@(#)disk_def.h 1.2 92/06/01"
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

#ifndef __DISK_DEF__
#define __DISK_DEF__

#include "disk.h"

extern int disk_debug;

#define C_PART  2

#define SMALL_DISK_THRESHOLD	110		/* Mbytes */

/* default number of client for server installation */
#define NUM_CLIENTS 5

/* size of one cyl in blocks */
#define one_cyl(disk) (disk->nhead * disk->nsect)

#define NUM_BLKS_ON_DISK(disk) (one_cyl(disk) * disk->ncyl)

/* convert blocks to cyls, round up to the next cylinder boundary */
#define blocks_to_cyls(disk, b) (((b) + (one_cyl(disk) - 1)) / (one_cyl(disk)))

#define mb_to_blocks(disk, m) (blocks_to_cyls(disk, (m) * 2048) * one_cyl(disk))
#define kb_to_blocks(disk, k)    (blocks_to_cyls(disk, (k) * 2) * one_cyl(disk))
#define blocks_to_blocks(disk, b) (blocks_to_cyls(disk, b) * one_cyl(disk))
#define cyls_to_blocks(disk, c)   (c * one_cyl(disk))
#define bytes_to_blocks(disk, b) (blocks_to_cyls(disk, ((b) + 511) / 512) * \
                                  one_cyl(disk))

#define blocks_to_mb(b)     ((b) / 2048)
#define blocks_to_kb(b)     ((b) / 2)
#define blocks_to_bytes(b)  ((b) * 512)

/* prototypes for internal functions */
daddr_t _get_default_size(char *);
void _reset_disk(struct disk *);
void _setup_default(struct disk *);
void _setup_existing(struct disk *);
void _sort_disks();
struct disk *_alloc_disk(char *, char *);

#endif __DISK_DEF__
