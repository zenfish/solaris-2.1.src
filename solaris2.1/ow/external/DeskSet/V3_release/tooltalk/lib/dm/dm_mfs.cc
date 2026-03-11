/*
 * Tool Talk Database Manager (DM) - dm_mfs.cc
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 *
 * Definition of class _Tt_mfs which implements a linked element containing
 * a mount table (/etc/mtab) entry.
 *
 */

#include <stdio.h>
#include <dm/dm_mfs.h>
#include <stdlib.h>
#include <string.h>

_Tt_mfs::
_Tt_mfs(const MNTENT *e)
{
	_mntentry = (MNTENT *)malloc(sizeof(MNTENT));
	_mntentry->MNT_FSNAME = (char *)malloc(strlen(e->MNT_FSNAME)+1);
	strcpy(_mntentry->MNT_FSNAME, e->MNT_FSNAME);
	_mntentry->MNT_PT = (char *)malloc(strlen(e->MNT_PT)+1);
	strcpy(_mntentry->MNT_PT, e->MNT_PT);
	_mntentry->MNT_TYPE = (char *)malloc(strlen(e->MNT_TYPE)+1);
	strcpy(_mntentry->MNT_TYPE, e->MNT_TYPE);
	_mntentry->MNT_OPTS = (char *)malloc(strlen(e->MNT_OPTS)+1);
	strcpy(_mntentry->MNT_OPTS, e->MNT_OPTS);
#if !defined(SVR4)
	_mntentry->mnt_freq = e->mnt_freq;
	_mntentry->mnt_passno = e->mnt_passno;
#endif /* SVR4 */
}

_Tt_mfs::
~_Tt_mfs()
{
	free((char *)_mntentry);
}

MNTENT *_Tt_mfs::
mntentry() const
{
	return _mntentry;
}

void _Tt_mfs::
print(FILE *fs) const
{
	fprintf(fs, "filesystem name: %s\n", _mntentry->MNT_FSNAME);
	fprintf(fs, "mount point:     %s\n", _mntentry->MNT_PT);
	fprintf(fs, "filesystem type: %s\n", _mntentry->MNT_TYPE);
}
