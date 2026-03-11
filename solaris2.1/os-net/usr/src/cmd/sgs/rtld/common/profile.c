/*
 *	Copyright (c) 1991 by Sun Microsystems, Inc.
 */
#ident	"@(#)profile.c	1.4	92/07/14 SMI"

/*
 * Routines to provide profiling of ld.so itself, or any shared libraries
 * required by the called executable.
 */
#include	"externs.h"
#include	<stdio.h>
#include	<fcntl.h>
#include	<sys/mman.h>
#include	<unistd.h>
#include	<string.h>
#include	<sys/stat.h>
#include	<signal.h>
#include	"thread.h"
#include	"rtld.h"
#include	"profile.h"

#ifdef	PROF

static const char
	* Errmsg_ctfl =	"%s: %s: %s: can't truncate profile buffer: error=%d\n",
	* Errmsg_cmfl =	"%s: %s: %s: can't map profile buffer: error=%d\n",
	* Errmsg_nlib = "%s: %s: %s: file being profiled has changed size;\n"
			"\trecreate profile buffer\n";

char *		_profile_name;		/* file to be profiled */
int		_profile_rtld = 0;	/* Indicate rtld is being profiled */
					/*	for LD_MCOUNT test */

static char *	Profile;		/* Profile pathname */
static L_hdr *	Hptr;			/* profile buffer header pointer */
static L_cgarc *Cptr;			/* profile buffer call graph pointer */
static caddr_t	Hpc, Lpc;		/* Range of addresses being monitored */

/*
 * Signal mask for everything except SIGWAITING.
 */
static const sigset_t	iset = { ~0UL, ~0UL, ~0UL, ~0UL };
static sigset_t		oset;

int
_profile(caddr_t lpc, caddr_t hpc, unsigned int nsym, const char * file)
{
	int		hsize;		/* struct hdr size */
	int		psize;		/* profile histogram size */
	int		csize;		/* call graph array size */
	int		fsize;		/* total buffer size (all of above) */
	int		msize;		/* size of memory being profiled */
	int		fd;
	caddr_t		addr;
	struct stat	status;

	/*
	 * From the filename specified generate the appropriate profile
	 * buffer name.  The profile file is created if it does not already
	 * exist.
	 */
	Profile = (char *)_rtmalloc(strlen(file) + PRF_FILESIZE);
	_rtsprintf(Profile, PRF_FILEFORM, file);
	if ((fd = open(Profile, (O_RDWR|O_CREAT), 0666)) == -1) {
		return (0);
	}

	/*
	 * Determine the (minimum) size of the buffer to allocate
	 */
	Lpc = lpc = (caddr_t)PRF_ROUNDWN(lpc, sizeof (int));
	Hpc = hpc = (caddr_t)PRF_ROUNDUP(hpc, sizeof (int));

	hsize = sizeof (L_hdr);
	msize = (int)(hpc - lpc);
	psize = PRF_ROUNDUP((msize / PRF_BARSIZE), sizeof (int));
	csize = nsym * PRF_CGINIT * sizeof (L_cgarc);
	fsize = (hsize + psize + csize);

	/*
	 * If the file size is zero (ie. we just created it), truncate it
	 * to the minimum size.
	 */
	(void) stat(Profile, &status);
	if (status.st_size == 0) {
		if (ftruncate(fd, fsize) == -1) {
			_rtfprintf(2, Errmsg_ctfl, _rt_name, _proc_name,
				Profile, errno);
			(void) close(fd);
			return (0);
		}
	}

	/*
	 * Map the file in.
	 */
	if ((addr = (caddr_t)mmap(0, PRF_MMAPSIZE, (PROT_READ | PROT_WRITE),
	    /* LINTED */
	    MAP_SHARED, fd, 0)) == (char *)-1) {
		_rtfprintf(2, Errmsg_cmfl, _rt_name, _proc_name, Profile,
			errno);
		(void) close(fd);
		return (0);
	}
	(void) close(fd);

	/*
	 * Initialize the remaining elements of the header.  All pc addresses
	 * that are recorded are relative to zero thus allowing the recorded
	 * entries to be correlated with the symbols in the original file,
	 * and to compensate for any differences in where the file is mapped.
	 * If the high pc address has been initialized from a previous run,
	 * and the new entry is different from the original then a new library
	 * must have been installed.  In this case bale out.
	 */
	/* LINTED */
	Hptr = (L_hdr *)addr;
	(void) sigprocmask(SIG_BLOCK, &iset, &oset);
	_rt_mutex_enter((mutex_t *)addr);
	if (Hptr->hd_hpc) {
		if (Hptr->hd_hpc != (caddr_t)(hpc - lpc)) {
			_rtfprintf(2, Errmsg_nlib, _rt_name, _proc_name,
				Profile);
			_rt_mutex_exit((mutex_t *)addr);
			(void) sigprocmask(SIG_SETMASK, &oset, NULL);
			return (0);
		}
	} else {
		/*
		 * Initialize the header information as we must have just
		 * created the output file.
		 */
		Hptr->hd_hpc = (caddr_t)(hpc - lpc);
		Hptr->hd_psize = psize;
		Hptr->hd_fsize = fsize;
		Hptr->hd_ncndx = nsym;
		Hptr->hd_lcndx = nsym * PRF_CGINIT;
	}
	_rt_mutex_exit((mutex_t *)addr);
	(void) sigprocmask(SIG_SETMASK, &oset, NULL);
	/* LINTED */
	Cptr = (L_cgarc *)(addr + hsize + psize);

	/*
	 * Turn on profiling
	 */
	/* LINTED */
	profil((unsigned short *)(addr + hsize),
		psize, (unsigned int)lpc, (unsigned int) PRF_SCALE);
	return (1);
}

/*
 * Update a call graph arc entry.  This routine can be called three ways;
 * 	o	On initialization from one of the bndr() functions.
 *		In this case the `to' address is known, and may be used to
 *		initialize the call graph entry if this function has not
 *		been entered before.
 *	o	On initial relocation (ie. LD_BIND_NOW). In this case the `to'
 *		address is known but the `from' isn't.  The call graph entry
 *		is initialized to hold this dummy `to' address, but will be
 *		re-initialized later when a function is first called.
 *	o	From an initialized plt entry.  When profiling, the plt entries
 *		are filled in with the calling functions symbol index and
 *		the plt_cg_elf interface function.  This interface function
 *		calls here to determine the `to' functions address, and in so
 *		doing increments the call count.
 */
caddr_t
/* VARARGS2 */
_plt_cg_interp(int ndx, caddr_t from, caddr_t to)
{
	L_cgarc *	cptr, cbucket;

	DPRINTF(DBG_FUNC, (2, "rtld: _plt_cg(): symbol[%d] "
		"from=%x:", ndx, from));

	/*
	 * If the from address is outside of the address range being profiled,
	 * simply assign it to the `outside' address.
	 */
	if (from != PRF_UNKNOWN) {
		if ((from > Hpc) || (from < Lpc))
			from = PRF_OUTADDR;
		else
			from = (caddr_t)(from - Lpc);
	}

	cptr = &Cptr[ndx];

	(void) sigprocmask(SIG_BLOCK, &iset, &oset);
	_rt_mutex_enter((mutex_t *)Hptr);
	if (cptr->cg_to == 0) {
		/*
		 * If this is the first time this function has been called we
		 * got here from one of the binders or an initial relocation
		 * (ie. LD_BIND_NOW).  In this case the `to' address is
		 * provided.  Initialize this functions call graph entry with
		 * the functions address (retained as a relative offset).
		 * If we know where the function call originated from
		 * initialize the count field.
		 */
		cptr->cg_to = (caddr_t)(to - Lpc);
		cptr->cg_from = from;
		if (from != PRF_UNKNOWN)
			cptr->cg_count = 1;
	} else {
		/*
		 * If a function has been called from a previous run, but we
		 * don't know where we came from (ie. LD_BIND_NOW), then later
		 * calls through the plt will be able to obtain the required
		 * functions address, thus there is no need to proceed further.
		 */
		if (from != PRF_UNKNOWN) {
			/*
			 * If the from addresses match simply bump the count.
			 * If not scan the link list to find a match for this
			 * `from' address.  If one doesn't exit create a new
			 * entry and link it in.
			 */
			while ((cptr->cg_from != from) &&
				(cptr->cg_from != PRF_UNKNOWN)) {
				if (cptr->cg_next != 0)
					cptr = &Cptr[cptr->cg_next];
				else {
					to = cptr->cg_to;
					cptr->cg_next = Hptr->hd_ncndx++;
					cptr = &Cptr[cptr->cg_next];
					/*
					 * If we've run out of file, extend it.
					 */
					if (Hptr->hd_ncndx == Hptr->hd_lcndx) {
						int	fd;
						Hptr->hd_fsize += PRF_CGNUMB *
						    sizeof (L_cgarc);
						fd = open(Profile, O_RDWR, 0);
						if (ftruncate(fd,
						    Hptr->hd_fsize) == -1) {
							_rtfprintf(2,
							    Errmsg_ctfl,
							    _rt_name,
							    _proc_name,
							    Profile, errno);
							(void) close(fd);
							cptr = &cbucket;
						}
						Hptr->hd_lcndx += PRF_CGNUMB;
					}
					cptr->cg_from = from;
					cptr->cg_to = to;
				}
			}
			/*
			 * If we're updating an entry from an unknow call
			 * address initialize this element, otherwise
			 * increment the call count.
			 */
			if (cptr->cg_from == PRF_UNKNOWN) {
				cptr->cg_from = from;
				cptr->cg_count = 1;
			} else
				cptr->cg_count++;
		}
	}
	/*
	 * Return the real address of the function.
	 */
	_rt_mutex_exit((mutex_t *)Hptr);
	(void) sigprocmask(SIG_SETMASK, &oset, NULL);
	DPRINTF(DBG_FUNC, (2, "%x to=%x:%x <%d>\n", from,
		((int)cptr->cg_to + (int)Lpc), (int)cptr->cg_to,
		cptr->cg_count));
	return ((caddr_t)((int)cptr->cg_to + (int)Lpc));
}

#endif
