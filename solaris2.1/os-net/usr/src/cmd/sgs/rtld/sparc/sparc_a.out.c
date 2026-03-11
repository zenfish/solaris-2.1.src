/*
 * Copyright (c) 1991 Sun Microsystems, Inc.
 */

#ident	"@(#)sparc_a.out.c	1.13	92/07/14 SMI"

/*
 * SPARC machine dependent and a.out format file class dependent functions.
 * Contains routines for performing function binding and symbol relocations.
 */

#include	<sys/mman.h>
#include	<signal.h>
#include	<unistd.h>
#include	"rtld.h"
#include	"machdep.h"
#include	"externs.h"
#include	"_a.out.h"
#include	"profile.h"

extern int _rt_no_plt_bind;		/* don't do plt bindings */

/*
 * Function binding routine - invoked on the first call to a function through
 * the procedure linkage table;
 * passes first through an assembly language interface.
 *
 * Takes the address of the PLT entry where the call originated,
 * the offset into the relocation table of the associated
 * relocation entry and the address of the link map (rt_private_map struct)
 * for the entry.
 *
 * Returns the address of the function referenced after re-writing the PLT
 * entry to invoke the function directly.
 *
 * On error, causes process to terminate with a signal.
 */
unsigned long
_aout_bndr(caddr_t pc)
{
	Rt_pmap *	lm, * nlm;
	struct relocation_info *rp;
	struct nlist *	sp;
	Elf32_Sym *	nsym;
	char *		name;
	int 		rndx;
	unsigned long	symval;
	char *		cp;

	PRF_MCOUNT(3, _aout_bndr);
#ifdef	XXXX
	_rt_rw_enter(&_rt_rwlock, RW_READER);
#endif

	for (lm = _lm_head; lm; lm = (Rt_pmap *)NEXT(lm)) {
		if (FCT(lm) == &_aout_fct) {
			if (pc > (caddr_t)(LM2LP(lm)->lp_plt) &&
			    pc < (caddr_t)((int)LM2LP(lm)->lp_plt +
				    AOUTDYN(lm)->v2->ld_plt_sz))  {
				break;
			}
		}
	}

#define	LAST22BITS	0x3fffff

	/* LINTED */
	rndx = *(int *)(pc + (sizeof (unsigned long *) * 2)) & LAST22BITS;
	rp = &LM2LP(lm)->lp_rp[rndx];
	sp = &LM2LP(lm)->lp_symtab[rp->r_symbolnum];
	cp = name = &LM2LP(lm)->lp_symstr[sp->n_un.n_strx];

	/*
	 * Find definition for symbol.
	 */
	if ((nsym = _aout_lookup_sym(name, PERMIT(lm), 0, _lm_head, &nlm,
		LKUP_DEFT)) != (Elf32_Sym *)0) {
		symval = nsym->st_value + (int)(ADDR(nlm));
		if (lm != nlm)

			/*
			 * Save info that nlm is bound to lm.
			 */
			if (!(_so_btsave(lm, nlm)))
				(void) kill(getpid(), _sigkill);
	} else {
		_rtfprintf(2, Lstmsg_rsnf, _rt_name, _proc_name,
			name, (NAME(lm) ? NAME(lm) : _proc_name));
		_rtfprintf(2, "\n");
		(void) kill(getpid(), _sigkill);
	}

	/*
	 * Print binding information and rebuild PLT entry.
	 */
	if (_rt_print_bindings)
		_rtlogbind(cp, pc, NAME(lm), NAME(nlm));

	if (!_rt_no_plt_bind)
		_aout_plt_write((caddr_t)(ADDR(lm)+rp->r_address), symval);

#ifdef	XXXX
	_rt_rw_exit(&_rt_rwlock);
#endif
	return (symval);
}


#define	IS_PC_RELATIVE(X) (pc_rel_type[(X)] == 1)

static const unsigned char pc_rel_type[] = {
	0,				/* RELOC_8 */
	0,				/* RELOC_16 */
	0,				/* RELOC_32 */
	1,				/* RELOC_DISP8 */
	1,				/* RELOC_DISP16 */
	1,				/* RELOC_DISP32 */
	1,				/* RELOC_WDISP30 */
	1,				/* RELOC_WDISP22 */
	0,				/* RELOC_HI22 */
	0,				/* RELOC_22 */
	0,				/* RELOC_13 */
	0,				/* RELOC_LO10 */
	0,				/* RELOC_SFA_BASE */
	0,				/* RELOC_SFA_OFF13 */
	0,				/* RELOC_BASE10 */
	0,				/* RELOC_BASE13 */
	0,				/* RELOC_BASE22 */
	0,				/* RELOC_PC10 */
	0,				/* RELOC_PC22 */
	0,				/* RELOC_JMP_TBL */
	0,				/* RELOC_SEGOFF16 */
	0,				/* RELOC_GLOB_DAT */
	0,				/* RELOC_JMP_SLOT */
	0				/* RELOC_RELATIVE */
};

int
_aout_reloc(Rt_pmap * lm)
{
	int		k;		/* loop temporary */
	int		nr;		/* number of relocations */
	char *		name;		/* symbol being searched for */
	long *		et;		/* cached _etext of object */
	long		value;		/* relocation temporary */
	long *		ra;		/* cached relocation address */
	struct relocation_info *rp;	/* current relocation */
	struct nlist	*sp;		/* symbol table of "symbol" */
	Rt_pmap 	*def_lm;	/* lm which holds symbol definition */
	Rt_pmap		*tlm; 		/* tmp lm for looping */
	Elf32_Sym	*sym;		/* symbol definition */
	int		textrel = 0;

	PRF_MCOUNT(4, _aout_reloc);
	DPRINTF(DBG_RELOC, (2, "rtld:\nrtld: _aout_reloc(): file=%s\n",
		(NAME(lm) ? NAME(lm) : _proc_name)));

	rp = LM2LP(lm)->lp_rp;
	/* LINTED */
	et = (long *)ETEXT(lm);
	nr = GETRELSZ(AOUTDYN(lm)) / sizeof (struct relocation_info);

	/*
	 * Initialize _PLT_, if any.
	 */
	if (AOUTDYN(lm)->v2->ld_plt_sz) {
		int *inst = LM2LP(lm)->lp_plt->jb_inst;
		int tmp = (int)_aout_rtbndr;

		*inst++ |= ((tmp >> (32 - 22)) & MASK(22));
		*inst |= (tmp & MASK(10));
	}

	/*
	 * Loop through relocations.
	 */
	for (k = 0; k < nr; k++, rp++) {
		/* LINTED */
		ra = (long *)&((char *)ADDR(lm))[rp->r_address];

		/*
		 * Check to see if we're relocating in the text segment
		 * and turn off the write protect if necessary.
		 */
		if (ra < et) {
			if (!textrel) {
				if (_aout_set_prot(lm, PROT_WRITE) == 0)
					return (0);
				textrel = 1;
			}
		}

		/*
		 * Perform the relocation.
		 */
		if (rp->r_extern == 0)
			value = ADDR(lm);
		else {
			if (rp->r_type == RELOC_JMP_SLOT)
				continue;
			sp = &LM2LP(lm)->lp_symtab[rp->r_symbolnum];
			name = &LM2LP(lm)->lp_symstr[sp->n_un.n_strx];

			/*
			 * Locate symbol.
			 */
			sym = 0;
			if ((sym = _aout_lookup_sym(name, PERMIT(lm), 0,
			    _lm_head, &def_lm, LKUP_DEFT)) == 0) {
				if (_rt_warn) {
					_rtfprintf(2, Errmsg_rsnf, name,
						(NAME(lm) ? NAME(lm) :
						_proc_name));
					continue;
				} else {
					_rtlasterr(Lstmsg_rsnf, _rt_name,
						_proc_name, name, (NAME(lm) ?
						NAME(lm) : _proc_name));
					return (0);
				}
			}

			/*
			 * If symbol was found in an object other than the
			 * referencing object then set the boundto bit in
			 * the defining object.
			 */
			if (lm != def_lm)
				BTBIT(def_lm) = 1;

			if (_rt_print_bindings)
				_rtlogbind(name, 0, NAME(lm), NAME(def_lm));
			value = sym->st_value +
				(long) (sym->st_shndx == SHN_COMMON ||
				sym->st_shndx == SHN_ABS ? 0 : ADDR(def_lm))
				+ rp->r_addend;
			if (IS_PC_RELATIVE(rp->r_type))
				value -= (long)ADDR(lm);
		}

		/*
		 * Perform a specific relocation operation.
		 */
		switch (rp->r_type) {
		case RELOC_RELATIVE:
			value += *ra << (32-22);
			*(long *)ra = (*(long *)ra & ~MASK(22)) |
					((value >> (32 - 22)) & MASK(22));
			ra++;
			value += (*ra & MASK(10));
			*(long *)ra = (*(long *)ra & ~MASK(10)) |
					(value & MASK(10));
			break;
		case RELOC_8:
		case RELOC_DISP8:
			value += *ra & MASK(8);
			if (!IN_RANGE(value, 8))
				_rtlasterr(Lstmsg_rvob, _rt_name, _proc_name,
					value, 8, rp->r_address, (NAME(lm) ?
					NAME(lm) : _proc_name));
			*ra = value;
			break;
		case RELOC_LO10:
		case RELOC_BASE10:
			value += *ra & MASK(10);
			*(long *)ra = (*(long *)ra & ~MASK(10)) |
					(value & MASK(10));
			break;
		case RELOC_BASE13:
		case RELOC_13:
			value += *ra & MASK(13);
			*(long *)ra = (*(long *)ra & ~MASK(13)) |
					(value & MASK(13));
			break;
		case RELOC_16:
		case RELOC_DISP16:
			value += *ra & MASK(16);
			if (!IN_RANGE(value, 16))
				_rtlasterr(Lstmsg_rvob, _rt_name, _proc_name,
					value, 16, rp->r_address, (NAME(lm) ?
					NAME(lm) : _proc_name));
			*(short *)ra = value;
			break;
		case RELOC_22:
		case RELOC_BASE22:
			value += *ra & MASK(22);
			if (!IN_RANGE(value, 22))
				_rtlasterr(Lstmsg_rvob, _rt_name, _proc_name,
					value, 22, rp->r_address, (NAME(lm) ?
					NAME(lm) : _proc_name));
			*(long *)ra = (*(long *)ra & ~MASK(22)) |
					(value & MASK(22));
			break;
		case RELOC_HI22:
			value += (*ra & MASK(22)) << (32 - 22);
			*(long *)ra = (*(long *)ra & ~MASK(22)) |
					((value >> (32 - 22)) & MASK(22));
			break;
		case RELOC_WDISP22:
			value += *ra & MASK(22);
			value >>= 2;
			if (!IN_RANGE(value, 22))
				_rtlasterr(Lstmsg_rvob, _rt_name, _proc_name,
					value, 22, rp->r_address, (NAME(lm) ?
					NAME(lm) : _proc_name));
			*(long *)ra = (*(long *)ra & ~MASK(22)) |
					(value & MASK(22));
			break;
		case RELOC_WDISP30:
			value += *ra & MASK(30);
			value >>= 2;
			*(long *)ra = (*(long *)ra & ~MASK(30)) |
					(value & MASK(30));
			break;
		case RELOC_32:
		case RELOC_GLOB_DAT:
		case RELOC_DISP32:
			value += *ra;
			*(long *)ra = value;
			break;
		default:
			_rtlasterr(Lstmsg_rirt, _rt_name, _proc_name,
				rp->r_type, rp->r_address, (NAME(lm) ?
				NAME(lm) : _proc_name));
			return (0);
			/* NOTREACHED */
		}
	}

	/*
	 * All objects with BTBIT set hold definitions for the object
	 * we just relocated.  Call _so_btsave to save those references.
	 */
	for (tlm = _lm_head; tlm; tlm = (Rt_pmap *)NEXT(tlm)) {
		if (BTBIT(tlm)) {
			if (!(_so_btsave(lm, tlm))) {

				/*
				 * Cleanup before exiting on failure.
				 */
				for (; tlm; tlm = (Rt_pmap *)NEXT(tlm)) {
					BTBIT(tlm) = 0;
				}
				return (0);
			}
			BTBIT(tlm) = 0;
		}
	}

	/*
	 * If we write enabled the text segment to perform these relocations,
	 * re-protect by disabling writes.
	 */
	if (textrel) {
		(void) _aout_set_prot(lm, 0);
		textrel = 0;
	}

	return (1);
}
