/*
 * Tool Talk Database Manager (DM) - dm_mfs.h
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 *
 * Declaration of class _Tt_mfs which implements a linked element
 * containing a mount table (/etc/mtab) entry.
 *
 */

#ifndef  _TT_DM_MFS_H
#define  _TT_DM_MFS_H

#include <stdio.h>

#if defined(SVR4)
#	include <sys/mntent.h>
#	include <sys/mnttab.h>
#	define MOUNTED		MNTTAB
#	define MNTENT		mnttab
#	define MNT_FSNAME	mnt_special
#	define MNT_PT		mnt_mountp
#	define MNT_TYPE		mnt_fstype
#	define MNT_OPTS		mnt_mntopts
#	define setmntent	fopen
#	define endmntent	fclose
#else
// SGI's <mntent.h> is unguarded.
#	if defined(sgi)
#		ifndef __MNTENT_H__
#			define __MNTENT_H__
#			include <mntent.h>
#		endif
#	else
#		include <mntent.h>
#	endif
#	define MNTENT		mntent
#	define MNT_FSNAME	mnt_fsname
#	define MNT_PT		mnt_dir
#	define MNT_TYPE		mnt_type
#	define MNT_OPTS		mnt_opts
#endif /* SVR4 */

#include <util/tt_object.h>
#include <util/tt_list.h>

class _Tt_mfs : public _Tt_object {
      public:
	_Tt_mfs() {}
	_Tt_mfs(const MNTENT *e);
	virtual ~_Tt_mfs();
	MNTENT		*mntentry() const;
	void		print(FILE *fs = stdout) const;
      private:
	MNTENT		*_mntentry;
};

declare_list_of(_Tt_mfs)

#endif /* _TT_DM_MFS_H */
