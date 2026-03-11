/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)elf.c	1.28	92/08/28 SMI" /* from S5R4 1.31 */

#include <sys/types.h>
#include <sys/param.h>
#include <sys/thread.h>
#include <sys/sysmacros.h>
#include <sys/signal.h>
#include <sys/cred.h>
#include <sys/user.h>
#include <sys/errno.h>
#include <sys/vnode.h>
#include <sys/mman.h>
#include <sys/kmem.h>
#include <sys/proc.h>
#include <sys/cmn_err.h>
#include <sys/debug.h>
#include <sys/systm.h>
#include <sys/elf.h>

#ifdef sparc
#include <sys/elf_SPARC.h>
#endif /* sparc */

#include <sys/auxv.h>
#include <sys/exec.h>
#include <sys/prsystm.h>

#include <vm/as.h>

extern short elfmagic;

/*
 * PHEADERSIZE is the typical size of an ELF program header
 * (dynamically linked executables have 5 sections of 32 bytes).
 * If the size is larger than this, a program header needs to be
 * kmem_alloced, otherwise a preallocated one of default size is used.
 */
#define	PHEADERSIZE (5 * 0x20)
long default_phdrsize = PHEADERSIZE;

/*
 * This is the loadable module wrapper.
 */
#include <sys/modctl.h>

extern int elfexec();
extern int elfcore();

static struct execsw esw = {
	&elfmagic,
	elfexec,
	elfcore
};

/*
 * Module linkage information for the kernel.
 */
extern struct mod_ops mod_execops;

static struct modlexec modlexec = {
	&mod_execops, "exec module for elf", &esw
};

static struct modlinkage modlinkage = {
	MODREV_1, (void *)&modlexec, NULL
};

_init()
{
	return (mod_install(&modlinkage));
}

_fini()
{
	return (mod_remove(&modlinkage));
}

_info(modinfop)
	struct modinfo *modinfop;
{
	return (mod_info(&modlinkage, modinfop));
}


static int getelfhead();

int
elfexec(vp, uap, args, idatap, level, execsz, setid, exec_file, cred)
	struct vnode *vp;
	struct execa *uap;
	struct uarg *args;
	struct intpdata *idatap;
	int level;
	long *execsz;
	int setid;
	caddr_t exec_file;
	struct cred *cred;
{
	Elf32_Ehdr	ehdr;
	caddr_t		default_phdr[PHEADERSIZE];
	caddr_t		phdrbase;
	caddr_t 	base = 0;
	char		dl_name[32];	/* XXX - cache for dl name */
	char		*dlnp;
	int		dlnsize, *aux, resid, error;
	u_int		fd = -1;
	long		voffset;
	struct execenv	exenv;
	struct vnode	*nvp;
	Elf32_Phdr	*dyphdr = NULL;
	Elf32_Phdr	*stphdr = NULL;
	Elf32_Phdr	*uphdr = NULL;
	Elf32_Phdr	*junk = NULL;
	long		phdrsize;
	int		elfargs[NUM_AUX_VECTORS * 2];
	int		postfixsize = 0;
	register	int i, hcnt;
	int		hasu = 0;
	int		hasdy = 0;
	int		auxsize = 0;
	struct		vattr vattr;
	struct proc *pp = ttoproc(curthread);
	struct user *up = PTOU(pp);

	phdrbase = (caddr_t)&default_phdr;
	dlnp = dl_name;

	/*
	 * Obtain ELF and program header information.
	 */
	if ((error = getelfhead(vp, &ehdr, &phdrbase, &phdrsize)) != 0)
		goto badret;

	/*
	 * Determine aux size now so that stack can be built
	 * in one shot (except actual copyout of aux image)
	 * and still have this code be machine independent.
	 */
	hcnt = ehdr.e_phnum;
	for (i = 0; i < hcnt; i++) {
		register Elf32_Phdr *phdrp;

		phdrp = (Elf32_Phdr *)(phdrbase + (ehdr.e_phentsize * i));
		switch (phdrp->p_type) {
		case PT_INTERP:
			hasdy = 1;
			break;
		case PT_PHDR:
			hasu = 1;
		}
	}

	if (hasdy)
		auxsize = (hasu ? (16 * NBPW) : (10 * NBPW)) + (8 * NBPW);

	args->auxsize = auxsize;
	/*
	 * Move args to the user's stack.
	 */
	if (error = exec_args(uap, args, idatap)) {
		if (error == -1) {
			error = ENOEXEC;
			goto bad;
		}
		if (phdrbase != (caddr_t)&default_phdr)
			kmem_free(phdrbase, phdrsize);
		goto badret;
	}

	if ((error = mapelfexec(vp, &ehdr, phdrbase, &uphdr, &dyphdr,
	    &stphdr, &base, &voffset, 0, execsz)) != 0)
		goto bad;

#ifdef COFF_SUPPORT	/* XXX - May be required */
	if (stphdr != NULL) {
		/* call coff stuff. */
		if (error = elf_coffshlib(vp, stphdr, execsz, ehdp))
			goto bad;
	}
#endif

	if (uphdr != NULL && dyphdr == NULL)
		goto bad;

	if (dyphdr != NULL) {
		u_int len = 0;

		if (phdrbase != (caddr_t)&default_phdr)
			kmem_free(phdrbase, phdrsize);
		phdrbase = (caddr_t)&default_phdr;
		dlnsize = dyphdr->p_filesz;

		if (dlnsize > MAXPATHLEN || dlnsize <= 0)
			goto bad;

		if (dlnsize > sizeof (dl_name))
			dlnp = kmem_alloc(dlnsize, KM_SLEEP);
		/*
		 * Read in "interpreter" pathname.
		 */
		if (error = vn_rdwr(UIO_READ, vp, dlnp, dyphdr->p_filesz,
		    dyphdr->p_offset, UIO_SYSSPACE, 0, (long) 0,
		    CRED(), &resid)) {
			uprintf("%s: Cannot obtain interpreter pathname\n",
			    exec_file);
			goto bad;
		}

		if (resid != 0 || dlnp[dlnsize - 1] != '\0')
			goto bad;

		if (error = lookupname(dlnp, UIO_SYSSPACE, FOLLOW,
		    NULLVPP, &nvp)) {
			uprintf("%s: Cannot find %s\n", exec_file, dlnp);
			goto bad;
		}

		/*
		 * Setup the "aux" vector.
		 */
		aux = elfargs;
		if (uphdr) {
			exenv.ex_brkbase = base;
			exenv.ex_brksize = 0;
			exenv.ex_magic = elfmagic;
			exenv.ex_vp = vp;
			setexecenv(&exenv);

			*aux++ = AT_PHDR;
			*aux++ = (int)uphdr->p_vaddr + voffset;
			*aux++ = AT_PHENT;
			*aux++ = ehdr.e_phentsize;
			*aux++ = AT_PHNUM;
			*aux++ = ehdr.e_phnum;
			*aux++ = AT_ENTRY;
			*aux++ = ehdr.e_entry + voffset;
			postfixsize += (8 * NBPW);
		} else {
			if (error = execopen(&vp, &fd)) {
				VN_RELE(nvp);
				goto bad;
			}

			*aux++ = AT_EXECFD;
			*aux++ = fd;
			postfixsize += (2 * NBPW);
		}

		if ((error = execpermissions(nvp, &vattr, args)) != 0) {
			VN_RELE(nvp);
			uprintf("%s: Cannot execute %s\n", exec_file, dlnp);
			goto bad;
		}

		/*
		 * Now obtain the ELF header along with the entire program
		 * header contained in "nvp".
		 */
		if ((error = getelfhead(nvp, &ehdr, &phdrbase,
		    &phdrsize)) != 0) {
			VN_RELE(nvp);
			uprintf("%s: Cannot read %s\n", exec_file, dlnp);
			goto bad;
		}

		/*
		 * Determine memory size of the "interpreter's" loadable
		 * sections.  This size is then used to obtain the virtual
		 * address of a hole, in the user's address space, large
		 * enough to map the "interpreter".
		 */
		hcnt = ehdr.e_phnum;
		for (i = 0; i < hcnt; i++) {
			register Elf32_Phdr *phdrp;

			phdrp =
			    (Elf32_Phdr *)(phdrbase + (ehdr.e_phentsize * i));
			if (phdrp->p_type == PT_LOAD)
				len += phdrp->p_memsz;
		}

		error = mapelfexec(nvp, &ehdr, phdrbase, &junk, &junk,
		    &junk, NULL, &voffset, len, execsz);

		VN_RELE(nvp);
		if (error || junk != NULL) {
			uprintf("%s: Cannot map %s\n", exec_file, dlnp);
			goto bad;
		}

		*aux++ = AT_BASE;
#ifdef sparc
		*aux++ = voffset;
#endif
		*aux++ = AT_FLAGS;
		*aux++ = 0;
		*aux++ = AT_PAGESZ;
		*aux++ = PAGESIZE;

		/*
		 * Save uid, ruid, gid and rgid information
		 * for the linker.
		 */
		*aux++ = AT_SUN_UID;
		*aux++ = cred->cr_uid;
		*aux++ = AT_SUN_RUID;
		*aux++ = cred->cr_ruid;
		*aux++ = AT_SUN_GID;
		*aux++ = cred->cr_gid;
		*aux++ = AT_SUN_RGID;
		*aux++ = cred->cr_rgid;
		*aux++ = AT_NULL;
		*aux = 0;
		postfixsize += (16 * NBPW);
		ASSERT(postfixsize == args->auxsize);
	}

	if (*execsz > btoc(up->u_rlimit[RLIMIT_VMEM].rlim_cur)) {
		error = ENOMEM;
		goto bad;
	}

	bzero((caddr_t)up->u_auxv, sizeof (up->u_auxv));
	if (postfixsize) {
		error = execpoststack(args, elfargs, postfixsize);
		if (error)
			goto bad;
		ASSERT(postfixsize <= sizeof (up->u_auxv));
		bcopy((caddr_t)elfargs, (caddr_t)up->u_auxv, postfixsize);
	}

	/*
	 * XXX -- should get rid of this stuff.
	 */
	up->u_exdata.ux_mag = 0413;
	up->u_exdata.ux_entloc = (caddr_t)(ehdr.e_entry + voffset);

	if (!uphdr) {
		exenv.ex_brkbase = base;
		exenv.ex_brksize = 0;
		exenv.ex_magic = elfmagic;
		exenv.ex_vp = vp;
		setexecenv(&exenv);
	}

	/*
	 * Now free the buffer containing the original program
	 * header.
	 */
	if (phdrbase != (caddr_t)&default_phdr)
		kmem_free(phdrbase, phdrsize);
	if (dlnp != dl_name)
		kmem_free(dlnp, dlnsize);
	return (0);

bad:
	if (phdrbase != (caddr_t)&default_phdr)
		kmem_free(phdrbase, phdrsize);
	if (dlnp != dl_name)
		kmem_free(dlnp, dlnsize);

	if (fd != -1)		/* did we open the a.out yet */
		(void) execclose(fd);

	psignal(pp, SIGKILL);

	if (error == 0)
		error = ENOEXEC;
badret:
	return (error);
}

/*
 * Read in the ELF header and program header table.
 */

static int
getelfhead(vp, ehdr, phdrbase, phdrsize)
	struct vnode *vp;
	Elf32_Ehdr *ehdr;
	register caddr_t *phdrbase;
	long *phdrsize;
{
	int resid, error = 0;

	/*
	 * We got here by the first two bytes in ident,
	 * now read the entire ELF header.
	 */
	if (error = vn_rdwr(UIO_READ, vp, (caddr_t) ehdr,
	    sizeof (Elf32_Ehdr), (off_t) 0, UIO_SYSSPACE, 0,
	    (long) 0, CRED(), &resid))
		goto bad;

	if (resid != 0 ||
	    ehdr->e_ident[EI_MAG2] != ELFMAG2 ||
	    ehdr->e_ident[EI_MAG3] != ELFMAG3 ||
	    ehdr->e_ident[EI_CLASS] != ELFCLASS32 ||
	    ehdr->e_ident[EI_DATA] != ELFDATA2MSB ||
	    (ehdr->e_type != ET_EXEC && ehdr->e_type != ET_DYN) ||
#ifdef sparc
	    ehdr->e_machine != EM_SPARC ||
#endif
	    ehdr->e_phentsize == 0)
		goto bad;

	/*
	 * Determine the size of the program header table
	 * and read it in.
	 */
	*phdrsize = ehdr->e_phnum * ehdr->e_phentsize;

	/*
	 * NOTE: We assume that phdrsize has been initialized to point
	 * to a buffer large enough to contain a program header of the
	 * default size.
	 */
	if (*phdrsize > default_phdrsize)
		*phdrbase = (caddr_t)kmem_alloc(*phdrsize, KM_SLEEP);
	if (error = vn_rdwr(UIO_READ, vp, (caddr_t) *phdrbase,
	    *phdrsize, (off_t) ehdr->e_phoff, UIO_SYSSPACE, 0,
	    (long) 0, CRED(), &resid))
		goto bad;

	return (0);

bad:
	if (error == 0)
		error = ENOEXEC;
	return (error);
}

static int
mapelfexec(vp, ehdr, phdrbase, uphdr, dyphdr, stphdr,
    base, voffset, len, execsz)
	struct vnode *vp;
	Elf32_Ehdr *ehdr;
	caddr_t phdrbase;
	Elf32_Phdr **uphdr, **dyphdr, **stphdr;
	caddr_t *base;
	long *voffset;
	u_int len;
	long *execsz;
{
	struct proc *pp = ttoproc(curthread);
	Elf32_Phdr *phdr;
	int i, prot, error;
	caddr_t addr;
	size_t zfodsz;
	int ptload = 0;
	int page;
	off_t offset;


	if (ehdr->e_type == ET_DYN) {
		/*
		 * Obtain the virtual address of a hole in the
		 * address space to map the "interpreter".
		 */
		as_rangelock(pp->p_as);
		map_addr(&addr, len, 0, 1);
		as_rangeunlock(pp->p_as);
		if (addr == NULL)
			return (ENOMEM);
		*voffset = (long)addr;
	} else
		*voffset = 0;

	for (i = 0; i < (int)ehdr->e_phnum; i++) {
		phdr = (Elf32_Phdr *)(phdrbase + (ehdr->e_phentsize * i));

		switch (phdr->p_type) {
		case PT_LOAD:
			if ((*dyphdr != NULL) && (*uphdr == NULL))
				return (0);

			ptload = 1;
			prot = PROT_USER;
			if (phdr->p_flags & PF_R)
				prot |= PROT_READ;
			if (phdr->p_flags & PF_W)
				prot |= PROT_WRITE;
			if (phdr->p_flags & PF_X)
				prot |= PROT_EXEC;

			addr = (caddr_t) phdr->p_vaddr + *voffset;
			zfodsz = (size_t) phdr->p_memsz - phdr->p_filesz;

			offset = phdr->p_offset;
			if (((long)offset & PAGEOFFSET) ==
			    ((long)addr & PAGEOFFSET) &&
			    (!(vp->v_flag & VNOMAP)))
				page = 1;
			else
				page = 0;

			if (error = execmap(vp, addr, phdr->p_filesz,
			    zfodsz, phdr->p_offset, prot, page))
				goto bad;

			if (base != NULL && addr >= *base)
				*base = addr + phdr->p_memsz;

			*execsz += btoc(phdr->p_memsz);
			break;

		case PT_INTERP:
			if (ptload)
				goto bad;
			*dyphdr = phdr;
			break;

		case PT_SHLIB:
			*stphdr = phdr;
			break;

		case PT_PHDR:
			if (ptload)
				goto bad;
			*uphdr = phdr;
			break;

		case PT_NULL:
		case PT_DYNAMIC:
		case PT_NOTE:
			break;

		default:
			break;
		}
	}
	return (0);
bad:
	if (error == 0)
		error = ENOEXEC;
	return (error);
}


#define	WRT(vp, base, count, offset, rlimit, credp) \
	vn_rdwr(UIO_WRITE, vp, (caddr_t)base, count, offset, UIO_SYSSPACE, \
	0, rlimit, credp, (int *)NULL)
typedef struct {
	Elf32_Nhdr	Nhdr;
	char		name[8];
} Elf32_Note;

static int
elfnote(vp, offsetp, type, descsz, desc, rlimit, credp)
	vnode_t *vp;
	off_t *offsetp;
	int descsz, type;
	caddr_t desc;
	struct cred *credp;
	rlim_t rlimit;
{
	Elf32_Note note;
	int error;

	bzero((caddr_t)&note, sizeof (note));
	bcopy("CORE", note.name, 4);
	note.Nhdr.n_type = type;
	note.Nhdr.n_namesz = 5;	/* ABI says this is strlen(note.name)+1 */
	note.Nhdr.n_descsz = roundup(descsz, sizeof (Elf32_Word));
	if (error = WRT(vp, &note, sizeof (note), *offsetp, rlimit, credp))
		return (error);
	*offsetp += sizeof (note);
	if (error = WRT(vp, desc, note.Nhdr.n_descsz, *offsetp, rlimit, credp))
		return (error);
	*offsetp += note.Nhdr.n_descsz;
	return (0);
}

elfcore(vp, pp, credp, rlimit, sig)
	vnode_t *vp;
	proc_t *pp;
	struct cred *credp;
	rlim_t rlimit;
	int sig;
{
	Elf32_Ehdr ehdr;
	Elf32_Phdr *v;
	u_long hdrsz;
	off_t offset, poffset;
	int error, i, nhdrs;
	u_int nlwp;
	struct seg *seg;
	struct as *as = pp->p_as;
	kthread_t *t;
	klwp_t *lwp = ttolwp(curthread);
	union {		/* save some stack space */
		prpsinfo_t psinfo;
		prstatus_t prstat;
		prfpregset_t fpregs;
	} un;

	/*
	 * Make sure we have everything we need (registers, etc.).
	 * All other lwps have already stopped and are in an orderly state.
	 */
	ASSERT(pp == ttoproc(curthread));
	prstop(lwp, 0, 0);

	nhdrs = (prnsegs(pp) + 1);
	hdrsz = nhdrs * sizeof (Elf32_Phdr);

	v = (Elf32_Phdr *)kmem_zalloc(hdrsz, KM_SLEEP);

	bzero((caddr_t)&ehdr, sizeof (Elf32_Ehdr));
	ehdr.e_ident[EI_MAG0] = ELFMAG0;
	ehdr.e_ident[EI_MAG1] = ELFMAG1;
	ehdr.e_ident[EI_MAG2] = ELFMAG2;
	ehdr.e_ident[EI_MAG3] = ELFMAG3;
	ehdr.e_ident[EI_CLASS] = ELFCLASS32;
	ehdr.e_ident[EI_DATA] = ELFDATA2MSB;
	ehdr.e_type = ET_CORE;
#ifdef sparc
	ehdr.e_machine = EM_SPARC;
#endif
	ehdr.e_version = EV_CURRENT;
	ehdr.e_phoff = sizeof (Elf32_Ehdr);
	ehdr.e_ehsize = sizeof (Elf32_Ehdr);
	ehdr.e_phentsize = sizeof (Elf32_Phdr);
	ehdr.e_phnum = (unsigned short)nhdrs;
	if (error = WRT(vp, &ehdr, sizeof (Elf32_Ehdr), 0, rlimit, credp))
		goto done;

	offset = sizeof (Elf32_Ehdr);
	poffset = sizeof (Elf32_Ehdr) + hdrsz;

	nlwp = pp->p_lwpcnt + pp->p_zombcnt;

	v[0].p_type = PT_NOTE;
	v[0].p_flags = PF_R;
	v[0].p_offset = poffset;
	v[0].p_filesz = (sizeof (Elf32_Note) * (1 + nlwp))
	    + roundup(sizeof (prpsinfo_t), sizeof (Elf32_Word))
	    + nlwp*roundup(sizeof (prstatus_t), sizeof (Elf32_Word));
	if (prhasfp())
		v[0].p_filesz += nlwp * sizeof (Elf32_Note)
		    + nlwp*roundup(sizeof (prfpregset_t), sizeof (Elf32_Word));
	poffset += v[0].p_filesz;

	AS_LOCK_ENTER(as, &as->a_lock, RW_READER);
	for (i = 1, seg = as->a_segs; i < nhdrs; seg = seg->s_next) {
		caddr_t naddr;
		caddr_t saddr = seg->s_base;
		caddr_t eaddr = seg->s_base + seg->s_size;

		do {
			u_int prot, size;
			prot = as_getprot(as, saddr, &naddr);
			size = naddr - saddr;
			v[i].p_type = PT_LOAD;
			v[i].p_vaddr = (Elf32_Word)saddr;
			v[i].p_memsz = size;
			if (prot & PROT_WRITE)
				v[i].p_flags |= PF_W;
			if (prot & PROT_READ)
				v[i].p_flags |= PF_R;
			if (prot & PROT_EXEC)
				v[i].p_flags |= PF_X;
			if ((prot & PROT_READ) &&
			    (prot & (PROT_WRITE|PROT_EXEC)) != PROT_EXEC) {
				v[i].p_offset = poffset;
				v[i].p_filesz = size;
				poffset += size;
			}
			saddr = naddr;
			i++;
		} while (naddr < eaddr);
	}
	AS_LOCK_EXIT(as, &as->a_lock);

	error = WRT(vp, v, hdrsz, offset, rlimit, credp);
	if (error)
		goto done;
	offset += hdrsz;

	/*
	 * The order of the elfnote entries should be same here
	 * and in the gcore(1) command.  Synchronization is
	 * needed between the kernel and gcore(1).
	 */

	mutex_enter(&pp->p_lock);
	prgetpsinfo(pp, &un.psinfo);
	mutex_exit(&pp->p_lock);
	error = elfnote(vp, &offset, NT_PRPSINFO, sizeof (un.psinfo),
	    (caddr_t)&un.psinfo, rlimit, credp);

	t = curthread;
	nlwp = pp->p_lwpcnt;
	do {
		ASSERT(nlwp != 0);
		nlwp--;

		mutex_enter(&pp->p_lock);
		if (t == curthread && lwp->lwp_cursig == 0) {
			/*
			 * Restore current signal information
			 * in order to get a correct prstatus.
			 */
			lwp->lwp_cursig = sig;
			t->t_whystop = PR_FAULTED;	/* filthy */
			prgetstatus(t, &un.prstat);
			un.prstat.pr_why = 0;
			t->t_whystop = 0;
			lwp->lwp_cursig = 0;
		} else {
			prgetstatus(t, &un.prstat);
		}
		mutex_exit(&pp->p_lock);
		error = elfnote(vp, &offset, NT_PRSTATUS,
		    sizeof (un.prstat), (caddr_t)&un.prstat,
		    rlimit, credp);
		if (error)
			goto done;

		if (prhasfp()) {
			prgetprfpregs(ttolwp(t), &un.fpregs);
			error = elfnote(vp, &offset, NT_PRFPREG,
			    sizeof (un.fpregs), (caddr_t)&un.fpregs,
			    rlimit, credp);
			if (error)
				goto done;
		}
	} while ((t = t->t_forw) != curthread);
	ASSERT(nlwp == 0);

	/* dump out zombied LWPs */
	if (nlwp = pp->p_zombcnt) {
		t = pp->p_zomblist;
		while (nlwp-- > 0) {
			mutex_enter(&pp->p_lock);
			prgetstatus(t, &un.prstat);
			mutex_exit(&pp->p_lock);
			error = elfnote(vp, &offset, NT_PRSTATUS,
			    sizeof (un.prstat), (caddr_t)&un.prstat,
			    rlimit, credp);
			if (error)
				goto done;
			if (prhasfp()) {
				prgetprfpregs(ttolwp(t), &un.fpregs);
				error = elfnote(vp, &offset, NT_PRFPREG,
				    sizeof (un.fpregs), (caddr_t)&un.fpregs,
				    rlimit, credp);
				if (error)
					goto done;
			}
			t = t->t_next;
		}
		ASSERT(t == pp->p_zomblist);
	}

	for (i = 1; !error && i < nhdrs; i++) {
		if (v[i].p_filesz == 0)
			continue;
		error = core_seg(pp, vp, v[i].p_offset, (caddr_t)v[i].p_vaddr,
		    v[i].p_filesz, rlimit, credp);
	}

done:
	kmem_free(v, hdrsz);
	return (error);
}
