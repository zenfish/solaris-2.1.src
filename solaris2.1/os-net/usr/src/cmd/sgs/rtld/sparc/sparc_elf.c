/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

/*
 * Copyright (c) 1991 Sun Microsystems, Inc.
 */

#ident	"@(#)sparc_elf.c	1.13	92/07/14 SMI"

/*
 * SPARC machine dependent and ELF file class dependent functions.
 * Contains routines for performing function binding and symbol relocations.
 */
#include	<sys/elf.h>
#include	<sys/elf_SPARC.h>
#include	<sys/mman.h>
#include	<signal.h>
#include	<dlfcn.h>
#include	<unistd.h>
#include	"thread.h"
#include	"sgs.h"
#include	"machdep.h"
#include	"externs.h"
#include	"rtld.h"
#include	"_elf.h"
#include	"profile.h"

extern int		_rt_no_plt_bind;	/* don't do plt bindings */

static struct rel_copy *_rt_copy_last = 0;

static const char
	* Errmsg_uppe =	"%s: %s: unable to process PLT entry at 0x%x "
			"0x%x: %s";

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
_elf_bndr(caddr_t pc, unsigned long reloc, Rt_pmap * lm, caddr_t from)
{
	Rt_pmap *	nlm;
	unsigned long	pltadd, symval;
	char *		name;
	Elf32_Rela *	rptr;
	Elf32_Sym *	sym, * nsym;
	int		pltndx;

	PRF_MCOUNT(1, _elf_bndr);
#ifdef	XXXX
	_rt_rw_enter(&_rt_rwlock, RW_READER);
#endif

	/*
	 * Must calculate true plt relocation address from reloc.
	 * Take offset, subtract number of reserved PLT entries, and divide
	 * by PLT entry size, which should give the index of the plt
	 * entry (and relocation entry since they have been defined to be
	 * in the same order).  Then we must multiply by the size of
	 * a relocation entry, which will give us the offset of the
	 * plt relocation entry from the start of them given by JMPREL(lm).
	 *
	 * PLT_ENTRY_SIZE should be a constant in some header file as the
	 * size of a PLT entry in bytes!!!!
	 */
	pltadd = reloc - PLT_XNumber * PLT_ENTRY_SIZE;
	pltndx = pltadd / PLT_ENTRY_SIZE;

	DPRINTF(DBG_FUNC, (2, "rtld: _elf_bndr(): plt[%d] (0x%x) "
		"called from file=%s (0x%x)\n", pltndx,
		pc, (NAME(lm) ? NAME(lm) : _proc_name), from));

	/*
	 * Perform some basic sanity checks.  If we didn't get a load map
	 * or the plt offset is invalid then its possible someone has walked
	 * over the plt entries.
	 */
	if (!lm) {
		_rtfprintf(2, Errmsg_uppe, _rt_name, _proc_name, from, reloc,
			(const char *)"unidentifiable procedure reference\n");
		(void) kill(getpid(), _sigkill);
	}

	if ((pltadd % PLT_ENTRY_SIZE) != 0) {
		_rtfprintf(2, Errmsg_uppe, _rt_name, _proc_name, from, reloc,
			(const char *)"bad entry offset\n");
		(void) kill(getpid(), _sigkill);
	}

	reloc = pltndx * sizeof (Elf32_Rela);

	/*
	 * Use relocation entry to get symbol table entry and symbol name.
	 */
	pltadd = (unsigned long)JMPREL(lm);
	rptr = (Elf32_Rela *)(pltadd + reloc);
	sym = (Elf32_Sym *)((unsigned long)SYMTAB(lm) +
		(ELF32_R_SYM(rptr->r_info) * SYMENT(lm)));
	name = (char *)(STRTAB(lm) + sym->st_name);

	/*
	 * Find definition for symbol.
	 */
	if ((nsym = _lookup_sym(name, PERMIT(lm), 0, _lm_head, &nlm,
		LKUP_DEFT)) != (Elf32_Sym *)0) {
		symval = nsym->st_value + (NAME(nlm) ? ADDR(nlm) : 0);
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
		_rtlogbind(name, pc, NAME(lm), NAME(nlm));

	DPRINTF(DBG_FUNC, (2, "rtld:      binding to %s (0x%x) from file=%s\n",
		name, symval, (NAME(nlm) ? NAME(nlm) : _proc_name)));

	if (!_rt_no_plt_bind) {
#ifdef	PROF
		if (PROFILED(nlm)) {
			int	symndx = (((int)nsym - (int)SYMTAB(nlm)) /
						SYMENT(lm));
			/*
			 * Write PLT entry to jump to profile counter
			 */
			_elf_plt_cg_write(pc, symndx);

			/*
			 * Call the call graph interpretor to initialize this
			 * first call.
			 */
			(void) _plt_cg_interp(symndx, (caddr_t)from,
				(caddr_t)symval);
		} else {
#endif
			/*
			 * Write standard PLT entry to jump directly
			 * to newly bound function.
			 */
			_elf_plt_write(pc, symval);
#ifdef	PROF
		}
#endif
	}
#ifdef	XXXX
	_rt_rw_exit(&_rt_rwlock);
#endif
	return (symval);
}

/*
 * The following stolen from linker.  Provides the PC relative relocation if
 * the table entry is non-zero.
 */
#define	IS_PC_RELATIVE(X) (pc_rel_type[(X)] == 1)

static const unsigned char pc_rel_type[] = {
	0,				/* R_SPARC_NONE	*/
	0,				/* R_SPARC_8 */
	0,				/* R_SPARC_16 */
	0,				/* R_SPARC_32 */
	1,				/* R_SPARC_DISP8 */
	1,				/* R_SPARC_DISP16 */
	1,				/* R_SPARC_DISP32 */
	1,				/* R_SPARC_WDISP30 */
	1,				/* R_SPARC_WDISP22 */
	0,				/* R_SPARC_HI22	*/
	0,				/* R_SPARC_22 */
	0,				/* R_SPARC_13 */
	0,				/* R_SPARC_LO10	*/
	0,				/* R_SPARC_GOT10 */
	0,				/* R_SPARC_GOT13 */
	0,				/* R_SPARC_GOT22 */
	1,				/* R_SPARC_PC10	*/
	1,				/* R_SPARC_PC22	*/
	1,				/* R_SPARC_WPLT30 */
	0,				/* R_SPARC_COPY	*/
	0,				/* R_SPARC_GLOB_DAT */
	0,				/* R_SPARC_JMP_SLOT */
	0,				/* R_SPARC_RELATIVE */
	0				/* R_SPARC_UA32	*/
};

/*
 * Read and process the relocations for one link object, we assume all
 * relocation sections for loadable segments are stored contiguously in
 * the file.
 *
 * Accept a pointer to the rt_private_map structure for a given object and
 * the binding mode: if RTLD_LAZY, then don't relocate procedure
 * linkage table entries; if RTLD_NOW, do.
 *
 * Relocation calculations:
 *
 * The FIELD names indicate whether the relocation type checks for overflow.
 * A calculated relocation value may be larger than the intended field, and
 * the relocation type may verify (V) that the value fits, or truncate (T)
 * the result.
 *
 * CALCULATION uses the following notation:
 *	A	the addend used
 *	B	the base address of the shared object in memory
 *	G	the offset into the global offset table
 *	L	the procedure linkage entry
 *	P	the place of the storage unit being relocated
 *	S	the value of the symbol
 *
 *	NAME		FIELD		CALCULATION	comment
 *
 *  0 R_SPARC_NONE	none		none
 *  1 R_SPARC_8		V-byte8		S + A
 *  2 R_SPARC_16	V-half16	S + A
 *  3 R_SPARC_32	V-word32	S + A
 *  4 R_SPARC_DISP8	V-byte8		S + A - P
 *  5 R_SPARC_DISP16	V-half16	S + A - P
 *  6 R_SPARC_DISP32	V-disp32	S + A - P
 *  7 R_SPARC_WDISP30	V-disp30	(S + A - P) >> 2
 *  8 R_SPARC_WDISP22	V-disp22	(S + A - P) >> 2
 *  9 R_SPARC_HI22	T-imm22		(S + A) >> 10
 * 10 R_SPARC_22	V-imm22		S + A
 * 11 R_SPARC_13	V-simm13	S + A
 * 12 R_SPARC_LO10	T-simm13	(S + A) & 0x3ff
 * 13 R_SPARC_GOT10	T-simm13	G & 0x3ff		unsupported
 * 14 R_SPARC_GOT13	V-simm13	G			unsupported
 * 15 R_SPARC_GOT22	T-imm22		G >> 10			unsupported
 * 16 R_SPARC_PC10	T-simm13	(S + A - P) & 0x3ff
 * 17 R_SPARC_PC22	V-disp22	(S + A - P) >> 10
 * 18 R_SPARC_WPLT30	V-disp30	(L + A - P) >> 2
 * 19 R_SPARC_COPY	none		none
 * 20 R_SPARC_GLOB_DAT	V-word32	S + A
 * 21 R_SPARC_JMP_SLOT	none		none
 * 22 R_SPARC_RELATIVE	V-word32	B + A
 * 23 R_SPARC_UA32	V-word32	S + A
 */
int
_elf_reloc(Rt_pmap * lm, int mode)
{
	unsigned long	relabgn, relaend, relasiz, basebgn;
	unsigned long	roffset, rsymndx, etext;
	unsigned int	rtype;
	long		raddend;
	long		value;
	Elf32_Sym *	symref, * symdef;
	char *		name;
	Rt_pmap *	defined, * init, * list;
	Rt_pmap *	tlm;
	struct rel_copy *rcp;
	int		textrel = 0;

	PRF_MCOUNT(2, _elf_reloc);
	DPRINTF(DBG_RELOC, (2, "rtld:\nrtld: _elf_reloc():  file=%s, mode=%s\n",
		(NAME(lm) ? NAME(lm) : _proc_name), (mode == RTLD_LAZY) ?
		(const char *)"lazy" : (const char *)"now"));

	relabgn = (unsigned long)(REL(lm));
	relaend = relabgn + (unsigned long)(RELSZ(lm));
	if (!relabgn || (relabgn == relaend))
		return (1);
	relasiz = (unsigned long)(RELENT(lm));
	basebgn = ADDR(lm);
	etext = ETEXT(lm);

	/*
	 * If lazy binding, initialize first procedure linkage table entry to
	 * go to _elf_rtbndr().
	 */
	if ((mode == RTLD_LAZY) && PLTGOT(lm))
		_elf_plt_init((caddr_t)(PLTGOT(lm)), lm);

	/*
	 * Loop through relocations.
	 */
	while (relabgn < relaend) {
		rtype = ELF32_R_TYPE(((Elf32_Rela *)relabgn)->r_info);
		roffset = ((Elf32_Rela *)relabgn)->r_offset;
		rsymndx = ELF32_R_SYM(((Elf32_Rela *)relabgn)->r_info);
		raddend = (long) (((Elf32_Rela *)relabgn)->r_addend);
		relabgn += relasiz;

		/*
		 * Optimizations.
		 */
		if (rtype == R_SPARC_NONE)
			continue;
		if ((rtype == R_SPARC_JMP_SLOT) && (mode == RTLD_LAZY))
			continue;

		/*
		 * If this is a shared object, add the base address to offset.
		 */
		if (NAME(lm))
			roffset += basebgn;

		/*
		 * If this object has relocations in the text segment, turn
		 * off the write protect.
		 */
		if (roffset < etext) {
			if (!textrel) {
				if (_elf_set_prot(lm, PROT_WRITE) == 0)
					return (0);
				textrel = 1;
			}
		}

		/*
		 * If symbol index is specified get the symbol table entry.
		 */
		if (rsymndx) {
			symref = (Elf32_Sym *)((unsigned long)SYMTAB(lm) +
					(rsymndx * SYMENT(lm)));

			/*
			 * If this is a local symbol, just use the base address.
			 * (we should have no local relocations in the
			 * executable).
			 */
			if (ELF32_ST_BIND(symref->st_info) == STB_LOCAL) {
				value = basebgn;
			} else {
				/*
				 * If the symbol is global or weak, lookup the
				 * symbol definition.
				 */
				name = (char *)(STRTAB(lm) +
					symref->st_name);

				init = 0;
				if (rtype == R_SPARC_COPY) {
					/*
					 * don't look in the executable
					 */
					list = (Rt_pmap *)NEXT(_lm_head);
				} else {
					list = _lm_head;
					/*
					 * Look in the current object first.
					 */
					if (SYMBOLIC(lm))
						init = lm;
				}
				symdef = _lookup_sym(name, PERMIT(lm), init,
				    list, &defined, (rtype == R_SPARC_JMP_SLOT)
				    ? LKUP_DEFT : LKUP_SPEC);

				/*
				 * If the symbol is not found and the reference
				 * was not to a weak symbol, report an error.
				 * Weak references may be unresolved.
				 */
				if ((symdef == (Elf32_Sym *)0) &&
					(ELF32_ST_BIND(symref->st_info) !=
					STB_WEAK)){
					if (_rt_warn) {
						_rtfprintf(2, Errmsg_rsnf,
							name, (NAME(lm) ?
							NAME(lm) : _proc_name));
							;
						continue;
					} else {
						_rtlasterr(Lstmsg_rsnf,
							_rt_name, _proc_name,
							name, (NAME(lm) ?
							NAME(lm) : _proc_name));
						return (0);
					}
				} else {
					/*
					 * Symbol found.  Print binding.
					 */
					if (_rt_print_bindings)
						_rtlogbind(name, 0, NAME(lm),
						    NAME(defined));

					if (symdef == (Elf32_Sym *)0)
						/* undefined weak global */
						continue;

					/*
					 * If symbol was found in an object
					 * other than the referencing object
					 * then set the boundto bit in the
					 * defining object.
					 */
					if (symdef)
						if (lm != defined)
							BTBIT(defined) = 1;

					/*
					 * Calculate the location of definition,
					 * symbol value plus base address of
					 * containing shared object.
					 */
					value = symdef->st_value;
					if (NAME(defined) &&
						(symdef->st_shndx != SHN_ABS))
						value += ADDR(defined);

					/*
					 * If relocation is PC-relative,
					 * subtract offset address.
					 */
					if (IS_PC_RELATIVE(rtype))
						value -= roffset;
				}
			}
		} else
			value = basebgn;

		/*
		 * Call relocation routine to perform required relocation.
		 */
		DPRINTF(DBG_RELOC, (2, "rtld:    reloc offset=0x%x: "
			"type=%d value=0x%x addend=0x%x\n",
			roffset, rtype, value, raddend));

		switch (rtype) {
		case R_SPARC_NONE:
			break;
		case R_SPARC_8:
		case R_SPARC_DISP8:
			value += raddend;
			if (!IN_RANGE(value, 8)) {
				_rtlasterr(Lstmsg_rvob, _rt_name, _proc_name,
					value, 8, roffset, (NAME(lm) ?
					NAME(lm) : _proc_name));
				return (0);
			}
			break;
		case R_SPARC_16:
		case R_SPARC_DISP16:
			value += raddend;
			if (!IN_RANGE(value, 16)) {
				_rtlasterr(Lstmsg_rvob, _rt_name, _proc_name,
					value, 16, roffset, (NAME(lm) ?
					NAME(lm) : _proc_name));
				return (0);
			}
			break;
		case R_SPARC_32:
		case R_SPARC_DISP32:
		case R_SPARC_GLOB_DAT:
		case R_SPARC_RELATIVE:
			value += raddend;
			break;
		case R_SPARC_WDISP30:
		case R_SPARC_WPLT30:
			value += raddend;
			value = (unsigned)value >> 2;
			break;
		case R_SPARC_WDISP22:
			value += raddend;
			value = value >> 2;
			if (!IN_RANGE(value, 22)) {
				_rtlasterr(Lstmsg_rvob, _rt_name, _proc_name,
					value, 22, roffset, (NAME(lm) ?
					NAME(lm) : _proc_name));
				return (0);
			}
			break;
		case R_SPARC_HI22:
			value += raddend;
			value = (unsigned)value >> 10;
			break;
		case R_SPARC_22:
			value += raddend;
			if (!IN_RANGE(value, 22)) {
				_rtlasterr(Lstmsg_rvob, _rt_name, _proc_name,
					value, 22, roffset, (NAME(lm) ?
					NAME(lm) : _proc_name));
				return (0);
			}
			break;
		case R_SPARC_13:
			value += raddend;
			if (!IN_RANGE(value, 13)) {
				_rtlasterr(Lstmsg_rvob, _rt_name, _proc_name,
					value, 13, roffset, (NAME(lm) ?
					NAME(lm) : _proc_name));
				return (0);
			}
			break;
		case R_SPARC_LO10:
		case R_SPARC_PC10:
			value += raddend;
			value &= MASK(10);
			break;
		case R_SPARC_PC22:
			value += raddend;
			value = (unsigned)value >> 10;
			break;
		case R_SPARC_COPY:
			if ((rcp = (struct rel_copy *)
				_rtmalloc(sizeof (struct rel_copy))) == 0) {
				if (!_rt_warn)
					return (0);
			} else {
				DPRINTF(DBG_RELOC, (2, "rtld:    reloc copy "
					"entry, to=0x%x from=0x%x size=%d\n",
					roffset, value, symdef->st_size));

				rcp->r_to = (char *)roffset;
				rcp->r_size = symdef->st_size;
				rcp->r_from = (char *)value;
				if (!_rt_copy_entries) {
					_rt_copy_entries = rcp;
					_rt_copy_last = rcp;
				} else {
					_rt_copy_last->r_next = rcp;
					_rt_copy_last = rcp;
				}
			}
			value = 0;
			break;
		case R_SPARC_JMP_SLOT:
			value += raddend;
#ifdef	PROF
			if (PROFILED(lm)) {
				int	symndx = (((int)symdef -
					(int)SYMTAB(lm)) / SYMENT(lm));

				/*
				 * Write PLT entry to jump to profile counter
				 */
				_elf_plt_cg_write((caddr_t) roffset, symndx);

				/*
				 * Call the call graph interpretor to
				 * initialize this first call element.
				 */
				(void) _plt_cg_interp(symndx,
					(caddr_t)PRF_UNKNOWN, (caddr_t)value);
			} else {
#endif
				/*
				 * Write standard PLT entry to jump directly
				 * to newly bound function.
				 */
				_elf_plt_write((caddr_t)roffset, value);
#ifdef	PROF
			}
#endif
			value = 0;
			break;
		case R_SPARC_UA32:
			value += raddend;
			break;
		case R_SPARC_GOT10:
		case R_SPARC_GOT13:
		case R_SPARC_GOT22:
		default:
			_rtlasterr(Lstmsg_rirt, _rt_name, _proc_name, rtype,
				roffset, (NAME(lm) ? NAME(lm) : _proc_name));
			return (0);
			/* NOTREACHED */
		}

		/*
		 * Write the value to the relocation offset.
		 */
		if (value)
			_elf_reloc_write((unsigned long *)roffset, value,
				textrel);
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
	 * If we write enabled the text segment to perform these relocations
	 * re-protect by disabling writes.
	 */
	if (textrel) {
		(void) _elf_set_prot(lm, 0);
		textrel = 0;
	}

	return (1);
}
