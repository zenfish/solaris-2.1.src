#ident	"@(#)tmp_dir.c	1.7	92/07/14 SMI"
/*  tmp_dir.c 1.9 90/03/30 SMI */

/*
 * Copyright (c) 1989, 1990, 1991 by Sun Microsystems, Inc.
 */

#include <sys/types.h>
#include <sys/param.h>
#include <sys/sysmacros.h>
#include <sys/time.h>
#include <sys/vfs.h>
#include <sys/vnode.h>
#include <sys/errno.h>
#include <sys/cmn_err.h>
#include <sys/cred.h>
#include <sys/stat.h>
#include <sys/debug.h>
#include <sys/fs/tmpnode.h>
#include <sys/fs/tmp.h>

extern char *tmp_memalloc();
extern void tmp_memfree();
extern int tmp_taccess();
extern void tmpnode_hold();

extern int strcmp();
extern int strlen();
extern void strcpy();

/*
 * Search directory 'parent' for entry 'name'.
 *
 * The calling thread can't hold the write version
 * of the rwlock for the directory being searched
 *
 * 0 is returned on success and *foundtp points
 * to the found tmpnode with its vnode held.
 */
int
tdirlookup(
	struct tmpnode *parent,
	char *name,
	struct tmpnode **foundtp,
	struct cred *cred)
{
	int error;
	struct tdirent *tdp;

	TMP_PRINT(T_DEBUG, "tdirlookup: parent %x name %s\n",
	    parent, name, 0, 0, 0);
	ASSERT(RW_LOCK_HELD(&parent->tn_contents));
	*foundtp = NULL;
	if (parent->tn_type != VDIR)
		return (ENOTDIR);

	if (error = tmp_taccess(parent, VEXEC, cred))
		return (error);

	/*
	 * XXX Are null names checked for at higher level?
	 * 	remove this for FCS...
	 */
	if (*name == '\0') {
		printf("tdirlookup: null lookup tp %x\n", (int)*foundtp);
		tmpnode_hold(parent);
		*foundtp = parent;
		return (0);
	}

	tmp_accessed(parent);
	rw_enter(&parent->tn_rwlock, RW_READER);
	/*
	 * Search the directory for the matching name
	 * XXX faster search algorithm
	 */
	for (tdp = parent->tn_dir; tdp; tdp = tdp->td_next) {
		if (strcmp(tdp->td_name, name) == 0) {
			ASSERT(tdp->td_tmpnode);
			*foundtp = tdp->td_tmpnode;
			TMP_PRINT(T_DIR, "tdirlookup: foundtp %x\n",
			    *foundtp, 0, 0, 0, 0);
			tmpnode_hold(*foundtp);
			rw_exit(&parent->tn_rwlock);
#ifdef TMPFSDEBUG
			/*
			 * Make sure a tmpnode for this actually exists
			 */
			if (tmpcheck && !tmp_findnode(VTOTM(TNTOV(parent)),
			    tdp->td_tmpnode)) {
				printf(
"tdirlookup: tmpnode for %s doesn't exist!!\n", name);
				ASSERT(tmp_findnode(VTOTM(TNTOV(parent)),
				    tdp->td_tmpnode));
			}
#endif TMPFSDEBUG
			return (0);
		}
	}
	rw_exit(&parent->tn_rwlock);
	TMP_PRINT(T_DIR, "tdirlookup: return ENOENT\n", 0, 0, 0, 0, 0);
	return (ENOENT);
}

/*
 * This is the "fake" size of a tdirent structure that is used in
 * assigning offsets to directory entries
 */
#define	FAKEDIRSIZ 1

/*
 * Enter a directory entry for 'name' and 'tp' into directory 'dir'
 *
 * Returns 0 on success.
 */
int
tdirenter(
	struct tmount *tm,
	struct tmpnode *dir,
	char *name,
	struct tmpnode *tp,
	struct cred *cred)
{
	struct tdirent *tdp, *tpdp;
	int error, namelen;

	TMP_PRINT(T_DEBUG, "tdirenter: tm %x dir %x name %s tp %x\n",
	    tm, dir, name, tp, 0);

	/*
	 * tn_rwlock is held to serialize direnter and dirdeletes
	 * The tn_contents lock is held to prevent size updates
	 * tn_contents on the entered file is held for link manipulations
	 */
	ASSERT(RW_WRITE_HELD(&dir->tn_contents));
	ASSERT(RW_WRITE_HELD(&tp->tn_contents));
	ASSERT(dir->tn_type == VDIR);

	if (error = tmp_taccess(dir, VWRITE|VEXEC, cred))
		return (error);

	/*
	 * directories should have been initialized with tdirinit
	 */
	if (dir->tn_dir == NULL)
		cmn_err(CE_PANIC, "tdirenter: uninitialized directory! 0x%x\n",
		    (int)dir);
	/*
	 * allocate and initialize directory entry
	 */
	namelen = strlen(name) + 1;
	TMP_PRINT(T_ALLOC, "tdirenter: allocating tdirent for %s\n",
	    name, 0, 0, 0, 0);
	tdp = (struct tdirent *)tmp_memalloc(tm,
	    (sizeof (struct tdirent) + namelen));
	if (tdp == NULL)
		return (ENOSPC);

	dir->tn_size += sizeof (struct tdirent) + namelen;

	tdp->td_tmpnode = tp;

	/*
	 * The directory entry and its name were allocated sequentially.
	 */
	tdp->td_name = (char *)tdp + sizeof (struct tdirent);
	strcpy(tdp->td_name, name);

	/*
	 * Some utilities expect the size of a directory to remain
	 * somewhat static.  For example, a routine which unlinks
	 * files between calls to readdir(); the size of the
	 * directory changes from underneath it and so the real
	 * directory offset in bytes is invalid.  To circumvent
	 * this problem, we initialize a directory entry with an
	 * phony offset, and use this offset to determine end of
	 * file in tmp_readdir.
	 */
	/*
	 * Get the tn_rwlock to serialize direnter and dirdeletes
	 */
	rw_enter(&dir->tn_rwlock, RW_WRITER);
	tpdp = dir->tn_dir;
	/*
	 * Install at first empty "slot" in directory list.
	 */
	while (tpdp->td_next != NULL && (tpdp->td_next->td_offset -
	    tpdp->td_offset) <= FAKEDIRSIZ) {
		ASSERT(tpdp->td_next->td_offset > tpdp->td_offset);
		tpdp = tpdp->td_next;
	}
	tdp->td_offset = tpdp->td_offset + FAKEDIRSIZ;
	tdp->td_next = tpdp->td_next;
	tpdp->td_next = tdp;
	rw_exit(&dir->tn_rwlock);
	tmp_modified(dir);

	INCR_COUNT(&tp->tn_nlink, &tp->tn_tlock);
	INCR_COUNT(&tm->tm_direntries, &tm->tm_contents);

	return (0);
}

/*
 * Delete entry tp of name "nm" from dir.
 * Free dir entry space and decrement link count on tmpnode(s).
 *
 * Return 0 on success.
 */
int
tdirdelete(
	register struct tmount *tm,
	register struct tmpnode *dir,
	register struct tmpnode *tp,
	register char *nm,
	struct cred *cred)
{
	register struct tdirent *tpdp, **tpdpp;
	register int error, namelen;

	TMP_PRINT(T_DEBUG, "tdirdelete: tm %x dir %x tp %x nm %s\n",
	    tm, dir, tp, nm, 0);
	ASSERT(RW_WRITE_HELD(&dir->tn_contents));
	ASSERT(RW_WRITE_HELD(&tp->tn_contents));
	ASSERT(dir->tn_type == VDIR);
	ASSERT(strcmp(nm, ".") != 0);

	if (strlen(nm) == 0)
		cmn_err(CE_PANIC, "tdirdelete: NULL strlen for 0x%x", (int)tp);

	if (error = tmp_taccess(dir, VWRITE|VEXEC, cred))
		return (error);

	/*
	 * Can't delete from directory with sticky-bit set unless
	 * you own the directory and the file
	 */
	if ((dir->tn_mode & S_ISVTX) && cred->cr_uid != 0 &&
	    cred->cr_uid != dir->tn_uid && tp->tn_uid != cred->cr_uid)
		return (EPERM);

	/*
	 * tn_rwlock is held to serialize direnters and dirdeletes
	 */
	rw_enter(&dir->tn_rwlock, RW_WRITER);
	if ((tpdpp = &dir->tn_dir) == NULL)
		cmn_err(CE_PANIC, "tdirdelete: null directory list 0x%x",
		    (int)dir);
	for (;;) {
		tpdp = *tpdpp;
		if (tpdp == NULL) {
			cmn_err(CE_WARN, "tdirdelete: No entry for %s\n", nm);
			rw_exit(&dir->tn_rwlock);
			return (ENOENT);
		}
		if ((tp == tpdp->td_tmpnode) &&
		    (strcmp(tpdp->td_name, nm) == 0))
			break;
		tpdpp = &tpdp->td_next;
	}

	/*
	 * tpdp points to the correct directory entry
	 */
	ASSERT(tpdp->td_next != tpdp);
	*tpdpp = tpdp->td_next;
	rw_exit(&dir->tn_rwlock);
	namelen = strlen(tpdp->td_name) + 1;
	TMP_PRINT((T_DIR | T_ALLOC), "tdirdelete: removing entry for %s\n",
	    tpdp->td_name, 0, 0, 0, 0);

	tmp_memfree(tm, (char *)tpdp, sizeof (struct tdirent) + namelen);
	dir->tn_size -= (sizeof (struct tdirent) + namelen);
	tmp_modified(dir);

	DECR_COUNT(&tm->tm_direntries, &tm->tm_contents);
	ASSERT(tp->tn_nlink > 0);
	DECR_COUNT(&tp->tn_nlink, &tp->tn_tlock);

	return (0);
}

/*
 * tdirinit is used internally to initialize a directory (dir)
 * with '.' and '..' entries without checking permissions and locking
 *
 * Return 0 on success.
 */
/*ARGSUSED3*/
int
tdirinit(
	struct tmount *tm,
	struct tmpnode *parent,		/* parent of directory to initialize */
	struct tmpnode *dir,		/* the new directory */
	struct cred *cred)
{
	struct tdirent *dot, *dotdot;

	TMP_PRINT(T_DEBUG, "tdirinit: tm %x parent %x\n", tm, parent, 0, 0, 0);
	/*
	 * we need the contents lock on dir to initialize it
	 * the contents lock on parent is to update it's nlink
	 */
	ASSERT(RW_WRITE_HELD(&dir->tn_contents));
	ASSERT(RW_WRITE_HELD(&parent->tn_contents));
	ASSERT(dir->tn_type == VDIR);

	/*
	 * allocate "." entry
	 */
	TMP_PRINT(T_ALLOC, "tdirinit: allocating tdirent for .\n",
	    0, 0, 0, 0, 0);
	dot = (struct tdirent *)tmp_memalloc(tm,
	    sizeof (struct tdirent) + sizeof ("."));
	if (dot == NULL)
		return (ENOSPC);
	/*
	 * allocate ".." entry
	 */
	TMP_PRINT(T_ALLOC, "tdirinit: allocating tdirent for ..\n",
	    0, 0, 0, 0, 0);
	dotdot = (struct tdirent *)tmp_memalloc(tm,
	    sizeof (struct tdirent) + sizeof (".."));
	if (dotdot == NULL) {
		TMP_PRINT(T_ALLOC, "tdirinit: freeing entry for .\n",
		    0, 0, 0, 0, 0);
		tmp_memfree(tm, (char *)dot,
		    (sizeof (struct tdirent) + sizeof (".")));
		return (ENOSPC);
	}

	/*
	 * initialize the entries
	 */
	dot->td_tmpnode = dir;
	dot->td_offset = 0;
	dot->td_name = (char *)dot + sizeof (struct tdirent);
	strcpy(dot->td_name, ".");

	dotdot->td_tmpnode = parent;
	dotdot->td_offset = 1;
	dotdot->td_name = (char *)dotdot + sizeof (struct tdirent);
	strcpy(dotdot->td_name, "..");

	/*
	 * Account for "." in dir
	 */
	dir->tn_nlink++;

	/*
	 * and ".." in parent.
	 */
	INCR_COUNT(&parent->tn_nlink, &parent->tn_tlock);

	/*
	 * Initialize directory entry list.
	 */
	rw_enter(&dir->tn_rwlock, RW_WRITER);
	dir->tn_dir = dot;
	dot->td_next = dotdot;
	dotdot->td_next = NULL;
	rw_exit(&dir->tn_rwlock);

	mutex_enter(&tm->tm_contents);
	tm->tm_direntries += 2;
	mutex_exit(&tm->tm_contents);

	dir->tn_size = (2 * sizeof (struct tdirent)) + 5; /* dot + dotdot */
	tmp_modified(dir);
	return (0);
}

/*
 * tdirtrunc is called to remove all directory entries under this directory.
 * The files themselves are removed elsewhere.
 */
/*ARGSUSED2*/
void
tdirtrunc(struct tmount *tm, struct tmpnode *dir, struct cred *cred)
{
	register struct tdirent *tdp;
	int namelen;

	TMP_PRINT(T_DEBUG, "tdirtrunc: tm %x dir %x\n", tm, dir, 0, 0, 0);
	ASSERT(dir->tn_type == VDIR);
	ASSERT(RW_WRITE_HELD(&dir->tn_contents));
	rw_enter(&dir->tn_rwlock, RW_WRITER);
	for (tdp = dir->tn_dir; tdp; tdp = dir->tn_dir) {
		TMP_PRINT((T_DIR | T_ALLOC),
		    "tdirtrunc: deleting entry for %s\n",
		    tdp->td_name, 0, 0, 0, 0);
		ASSERT(tdp->td_next != tdp);
		dir->tn_dir = tdp->td_next;
		namelen = strlen(tdp->td_name) + 1;
		ASSERT(tdp->td_tmpnode);
		ASSERT(tdp->td_tmpnode->tn_nlink > 0);
		DECR_COUNT(&tdp->td_tmpnode->tn_nlink,
		    &tdp->td_tmpnode->tn_tlock);

		tmp_memfree(tm, (char *)tdp,
		    (sizeof (struct tdirent) + namelen));
		dir->tn_size -= (sizeof (struct tdirent) + namelen);
		DECR_COUNT(&tm->tm_direntries, &tm->tm_contents);
	}
	rw_exit(&dir->tn_rwlock);
	tmp_modified(dir);
	ASSERT(dir->tn_dir == NULL);
	ASSERT(dir->tn_size == 0);
}
