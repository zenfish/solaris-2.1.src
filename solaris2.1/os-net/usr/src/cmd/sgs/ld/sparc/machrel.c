/*	Copyright (c) 1988 AT&T	*/
/*	Copyright (c) 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)machrel.c	1.13	92/07/14 SMI"	/* SVR4 6.2/18.2 */

/*
 *	This file contains the machine-dependent part of the link-
 *	editor. This part participates in relocation. It contains the
 *	following global functions:
 *
 *	reloc_count(),
 *		which counts relocation, Global Offset Table (GOT),
 *		and Program Linkage Table (PLT) entries so that space
 *		may be allocated for them in the first pass for use in
 *		the second pass. It also calculates the PLT and GOT
 *		indices to be used and places them in the appropriate
 *		symbol table entries.
 *
 *	fillin_gotplt(),
 *		which initializes the first GOT entry with the address
 *		of the dynamic section.
 *
 *	reloc_sec(),
 *		which does relocations in the second pass. It assumes
 *		that all relocation entries are of type Elf32_Rela
 *		and cannot handle Elf32_Rel entries. A fundamental
 *		limitation of the entire link-editor is that it can
 *		accept only one type of relocation, even though both
 *		types have been provided for in the ABI.
 */

/*
 *	Imports
 */
#include	<string.h>
#include	"globals.h"
#include	"debug.h"

/*
 *	Local Macros
 */
#define	NOT_REL			0
#define	GOT_REL			(01 << 0)
#define	PC_REL			(01 << 1)
#define	REL_PC			(01 << 2)
#define	IS_GOT_RELATIVE(X)	((pc_rel_type[(X)] & GOT_REL) != 0)
#define	IS_GOT_PC(X)		((pc_rel_type[(X)] & REL_PC) != 0)
#define	IS_PC_RELATIVE(X)	((pc_rel_type[(X)] & PC_REL) != 0)

#define	SETHIG0		0x01000000		/* sethi %hi(val), %g0 */
#define	SETHIG1		0x03000000		/* sethi %hi(val), %g1 */
#define	BA_A		0x30800000		/* ba,a */

/*
 *	NOTE: These macros will work reliably only on 32-bit 2's
 *	complement machines. The type of P in all cases should
 *	by unsigned char *
 */
#define	GET4(P)	((long)(((unsigned long)(P)[0] << 24) | \
			((unsigned long)(P)[1] << 16) | \
			((unsigned long)(P)[2] << 8) | \
			(unsigned long)(P)[3]))
#define	PUT4(V, P)	{ \
				(P)[0] = (unsigned char)((V) >> 24); \
				(P)[1] = (unsigned char)((V) >> 16); \
				(P)[2] = (unsigned char)((V) >> 8); \
				(P)[3] = (unsigned char)(V); \
			}
#define	GETbyte(P)	((long) ((unsigned long) (P)[0]))
#define	GEThalf(P)	((long)	(((unsigned long) (P)[0] << 8) | \
				((unsigned long) (P)[1])))
#define	GETword(P)	GET4(P)
#define	GETdisp30(P)	(GETword(P) & 0x3fffffff)
#define	GETdisp22(P)	(GETword(P) & 0x3fffff)
#define	GETimm22(P)	(GETword(P) & 0x3fffff)
#define	GETsimm13(P)	(GEThalf((P)+2) & 0x1fff)
#define	GETplt22(P)	(GETword((P)+8) & 0x3fffff)
#define	PUTbyte(V, P)	{ \
				(P)[0] = (V); \
			}
#define	PUThalf(V, P)	{ \
				(P)[0] = ((V) >> 8); \
				(P)[1] = ((V)); \
			}
#define	PUTword(V, P)	PUT4(V, P)
#define	PUTdisp30(V, P)	{ \
				unsigned long int temp; \
				temp = GETword(P) & ~0x3fffffff; \
				temp |= ((V) & 0x3fffffff); \
				PUTword(temp, P); \
			}
#define	PUTdisp22(V, P)	{ \
				unsigned long int temp; \
				temp = GETword(P) & ~0x3fffff; \
				temp |= ((V) & 0x3fffff); \
				PUTword(temp, P); \
			}
#define	PUTimm22(V, P)	{ \
				unsigned long int temp; \
				temp = GETword(P) & ~0x3fffff; \
				temp |= ((V) & 0x3fffff); \
				PUTword(temp, P); \
			}
#define	PUTsimm13(V, P)	{ \
				unsigned long int temp; \
				temp = GEThalf(P+2) & ~0x1fff; \
				temp |= ((V) & 0x1fff); \
				PUThalf(temp, (P+2)); \
			}
#define	PUTplt22(V, P)	{ \
				unsigned long int temp; \
				temp = GETword((P)+8) & ~0x3fffff; \
				temp |= ((V) & 0x3fffff); \
				PUTword(temp, ((P)+8)); \
			}

/*
 *	Local Variable Definitions
 */
static Word pltoff = 0;		/* Offset of relocations for PLT from first. */
static Word negative_got_offset = 0;
				/* offset of GOT table from GOT symbol */
static Word countSmallGOT = GOT_XNumber;
				/* number of small GOT symbols */
Word	orels;			/* counter for output relocations */

/*
 * Static bit array used to determine whether a particular relocation type
 * is pc-relative or is a byte-swapped type.
 */
static CONST unsigned char pc_rel_type[] = {
	NOT_REL,		/* R_SPARC_NONE	*/
	NOT_REL,		/* R_SPARC_8 */
	NOT_REL,		/* R_SPARC_16 */
	NOT_REL,		/* R_SPARC_32 */
	PC_REL,			/* R_SPARC_DISP8 */
	PC_REL,			/* R_SPARC_DISP16 */
	PC_REL,			/* R_SPARC_DISP32 */
	PC_REL,			/* R_SPARC_WDISP30 */
	PC_REL,			/* R_SPARC_WDISP22 */
	NOT_REL,		/* R_SPARC_HI22 */
	NOT_REL,		/* R_SPARC_22 */
	NOT_REL,		/* R_SPARC_13 */
	NOT_REL,		/* R_SPARC_LO10	*/
	GOT_REL,		/* R_SPARC_GOT10 */
	GOT_REL,		/* R_SPARC_GOT13 */
	GOT_REL,		/* R_SPARC_GOT22 */
	PC_REL | REL_PC,	/* R_SPARC_PC10	*/
	PC_REL | REL_PC,	/* R_SPARC_PC22	*/
	NOT_REL,		/* R_SPARC_WPLT30 */
	NOT_REL,		/* R_SPARC_COPY	*/
	NOT_REL,		/* R_SPARC_GLOB_DAT */
	NOT_REL,		/* R_SPARC_JMP_SLOT */
	NOT_REL,		/* R_SPARC_RELATIVE */
	NOT_REL			/* R_SPARC_UA32 */
};

/*
 * Zero if address does not fit size. One if address does fit in size.
 * Checks the ABSOLUTE value of the address -- the assumption is that
 * the caller will mask the value to fit the field appropriately.
 */
static int
Fits(a, s)
	long a;			/* Quantity to be sized */
	int s;			/* Size it must fit, in bits. */
{

	if (s == 32)
		return (1);
	return (((ABS(a)) & ~(MASK(s))) == 0);
}

/*
 *	Build an output relocation entry
 *	rloc is a pointer to the current position in the output
 *	relocation section
 */
static void
build_reloc(osp, rtype, ndx, off, rloc, addend, symname, filname, oldoff)
	Os_desc	*osp;
	Word	rtype;
	Word	ndx;
	Addr	off;
	Word	*rloc;
	Elf32_Sword	addend;		/* Value of addend to use, if any. */
	CONST char	*symname;
	CONST char	*filname;
	Addr	oldoff;
{
	Rel	rea;			/* SHT_RELA entry.	*/
	char	*relbits;

	/* Validate some of the arguments. */
	if (osp == NULL)
		lderror(ERR_FATAL, "build_reloc: osp is NULL");
	if (osp->os_outrels == NULL)
		lderror(ERR_FATAL, "build_reloc: osp->os_outrels is NULL");
	if (osp->os_outrels->is_indata == NULL)
		lderror(ERR_FATAL, "build_reloc: "
			"osp->os_outrels->is_indata is NULL");
	if (osp->os_outrels->is_indata->d_buf == NULL)
		lderror(ERR_FATAL, "build_reloc: "
			"osp->os_outrels->is_indata->d_buf is NULL");

	/* Get output section relocation bits */
	relbits = (char *)(osp->os_outrels->is_osdesc->os_outdata->d_buf);

	DBG_CALL((DBG_REL_3, rtype, off, addend, symname, osp));
	rea.r_info = ELF32_R_INFO(ndx, rtype);
	rea.r_offset = off;
	rea.r_addend = addend;
	(void) memcpy((relbits + *rloc), (char *)&rea, sizeof (Rel));
	*rloc += sizeof (Rel);

	/*
	 * If -z text option was given, and we have output relocations for
	 * non-writable, allocatable sections, indicate the symbol at fault.
	 */
	if (dmode && ztflag &&
	    ((osp->os_shdr->sh_flags & (SHF_ALLOC|SHF_WRITE)) == SHF_ALLOC))
		reloc_remain_entry(symname, oldoff, filname);

	return;
}

/*
 * Write a single relocated value to its reference location.
 * We assume we wish to add the relocation amount, value, to the
 * the value of the address already present in the instruction, as
 * specified by the pair (isect, off), the reference location.
 *
 * NAME			VALUE	FIELD		CALCULATION
 *
 * R_SPARC_NONE		0	none		none
 * R_SPARC_8		1	V-byte8		S + A
 * R_SPARC_16		2	V-half16	S + A
 * R_SPARC_32		3	V-word32	S + A
 * R_SPARC_DISP8	4	V-byte8		S + A - P
 * R_SPARC_DISP16	5	V-half16	S + A - P
 * R_SPARC_DISP32	6	V-word32	S + A - P
 * R_SPARC_WDISP30	7	V-disp30	(S + A - P) >> 2
 * R_SPARC_WDISP22	8	V-disp22	(S + A - P) >> 2
 * R_SPARC_HI22		9	T-imm22		(S + A) >> 10
 * R_SPARC_22		10	V-imm22		S + A
 * R_SPARC_13		11	V-simm13	S + A
 * R_SPARC_LO10		12	T-simm13	(S + A) & 0x3ff
 * R_SPARC_GOT10	13	T-simm13	G & 0x3ff
 * R_SPARC_GOT13	14	V-simm13	G
 * R_SPARC_GOT22	15	T-imm22		G >> 10
 * R_SPARC_PC10		16	T-simm13	(S + A - P) & 0x3ff
 * R_SPARC_PC22		17	V-disp22	(S + A - P) >> 10
 * R_SPARC_WPLT30	18	V-disp30	(L + A - P) >> 2
 * R_SPARC_COPY		19	none		none
 * R_SPARC_GLOB_DAT	20	V_word32	S + A
 * R_SPARC_JMP_SLOT	21	V_plt22		S + A
 * R_SPARC_RELATIVE	22	V_word32	S + A
 * R_SPARC_UA32		23	V_word32	S + A
 *
 *	This is Figure 4-20: Relocation Types from the Draft Copy of
 * the ABI, Printed on 11/29/88.
 *
 *	A V in the Field column means the result of the calculation
 * must be tested to Verify if it fits in the address field of the
 * instruction. If it does not, an error message is produced. A T in
 * the Field column means the result of the calculation is to be
 * truncated to fit in the address field of the instruction.
 *	The rest of the field column specifies how much of the data
 * at the reference address is to be used. The data are assumed to be
 * right-justified with the least significant bit at the right.
 *	In the case of plt22 addresses, the reference address is
 * assumed to be that of a 3-word PLT entry. The address is the right-
 * most 22 bits of the third word.
 *
 * The calculations in the CALCULATION column are assumed to have
 * been performed in routine reloc_sec before calling this function
 * except for the addition of the addresses in the instructions.
 */
static void
#ifdef	__STDC__
do_reloc(Is_desc * isp, Os_desc * osp, Word rtype, Addr off, Word value)
#else
do_reloc(isp, osp, rtype, off, value)
	Is_desc	*	isp;	/* input section being relocated. */
	Os_desc	*	osp;	/* output section being relocated. */
	Word		rtype;	/* type of relocation. */
	Addr		off;	/* offset into input section of location */
				/*	to apply relocation. */
	Word		value;	/* the relocation value to apply. */
#endif
{
	char *	addr;		/* real memory address to relocate. */
	long	uvalue;		/* Updated (relocated) address.	*/

	/* Validate arguments.	*/
	if (isp == NULL)
		lderror(ERR_FATAL, "do_reloc: isp is NULL.");
	if (isp->is_indata == NULL)
		lderror(ERR_FATAL, "do_reloc: isp->is_indata is NULL.");
	if (isp->is_indata->d_buf == NULL)
		lderror(ERR_FATAL, "do_reloc: "
			"isp->is_indata->d_buf is NULL.");

	/* Find bits in input section */
	addr = (char*) osp->os_outdata->d_buf + isp->is_indata->d_off + off;
	DBG_CALL((DBG_REL_6, addr, value, osp->os_name));

	/*
	 * Same order as in the Figure 4-20.  Note that we add the address
	 * part of the instruction to `value' because in the case of Rel
	 * sections that is where the addend must be.  In the case of Rela
	 * sections, this should not be a problem because there is a zero in
	 * the address part of the instruction.  This routine does not know if
	 * we are processing a Rel or a Rela section and doesn't need to know.
	 */
	switch (rtype) {
	case R_SPARC_NONE:
		break;

	case R_SPARC_8:
		uvalue = GETbyte((unsigned char *)addr);
		uvalue += value;
		if (Fits(uvalue, 8))
			PUTbyte(uvalue, (unsigned char *)addr)
		else
			goto doesnotfit;
		break;

	case R_SPARC_16:
		uvalue = GEThalf((unsigned char *)addr);
		uvalue += value;
		if (Fits(uvalue, 16))
			PUThalf(uvalue, (unsigned char *)addr)
		else
			goto doesnotfit;
		break;

	case R_SPARC_32:
		uvalue = GETword((unsigned char *)addr);
		uvalue += value;
		PUTword(uvalue, (unsigned char *)addr)
		break;

	case R_SPARC_DISP8:
		uvalue = GETbyte((unsigned char *)addr);
		uvalue += value;
		if (Fits(uvalue, 8))
			PUTbyte(uvalue, (unsigned char *)addr)
		else
			goto doesnotfit;
		break;

	case R_SPARC_DISP16:
		uvalue = GEThalf((unsigned char *)addr);
		uvalue += value;
		if (Fits(uvalue, 16))
			PUThalf(uvalue, (unsigned char *)addr)
		else
			goto doesnotfit;
		break;

	case R_SPARC_DISP32:
		uvalue = GETword((unsigned char *)addr);
		uvalue += value;
		PUTword(uvalue, (unsigned char *)addr)
		break;

	case R_SPARC_WDISP30:
		uvalue = GETdisp30((unsigned char *)addr);
		uvalue <<= 2;
		uvalue += value;
		if (uvalue & 0x3)
			goto dropsbits;
		uvalue >>= 2;
		uvalue &= MASK(30);
		PUTdisp30(uvalue, (unsigned char *)addr)
		break;

	case R_SPARC_WDISP22:
		uvalue = GETdisp22((unsigned char *)addr);
		uvalue <<= 2;
		uvalue += value;
		if (uvalue & 0x3)
			goto dropsbits;
		uvalue >>= 2;
		if (Fits(uvalue, 22))
			PUTdisp22(uvalue, (unsigned char *)addr)
		else
			goto doesnotfit;
		break;

	case R_SPARC_HI22:
		uvalue = GETimm22((unsigned char *)addr);
		uvalue <<= 10;
		uvalue += value;
		uvalue >>= 10;
		PUTimm22(uvalue, (unsigned char *)addr)
		break;

	case R_SPARC_22:
		uvalue = GETimm22((unsigned char *)addr);
		uvalue += value;
		if (Fits(uvalue, 22))
			PUTimm22(uvalue, (unsigned char *)addr)
		else
			goto doesnotfit;
		break;

	case R_SPARC_13:
		uvalue = GETsimm13((unsigned char *)addr);
		uvalue += value;
		if (Fits(uvalue, 13))
			PUTsimm13(uvalue, (unsigned char *)addr)
		else
			goto doesnotfit;
		break;

	case R_SPARC_LO10:
		uvalue = GETsimm13((unsigned char *)addr);
		uvalue += value;
		uvalue &= MASK(10);
		PUTsimm13(uvalue, (unsigned char *)addr)
		break;

	case R_SPARC_GOT10:
		uvalue = GETsimm13((unsigned char *)addr);
		uvalue += value;
		uvalue &= MASK(10);
		PUTsimm13(uvalue, (unsigned char *)addr)
		break;

	case R_SPARC_GOT13:
		uvalue = GETsimm13((unsigned char *)addr);
		uvalue += value;
		if (Fits(uvalue, 13))
			PUTsimm13(uvalue, (unsigned char *)addr)
		else
			goto doesnotfit;
		break;

	case R_SPARC_GOT22:
		uvalue = GETimm22((unsigned char *)addr);
		uvalue <<= 10;
		uvalue += value;
		uvalue >>= 10;
		PUTimm22(uvalue, (unsigned char *)addr)
		break;

	case R_SPARC_PC10:
		uvalue = GETsimm13((unsigned char *)addr);
		uvalue += value;
		uvalue &= MASK(10);
		PUTsimm13(uvalue, (unsigned char *)addr)
		break;

	case R_SPARC_PC22:
		uvalue = GETdisp22((unsigned char *)addr);

		/*
		 * ICL: "The ABI seems to be wrong, so I had to put in this
		 * correction."
		 */
		uvalue <<= 10;
		uvalue += value;
		uvalue >>= 10;
		if (Fits(uvalue, 22))
			PUTdisp22(uvalue, (unsigned char *)addr)
		else
			goto doesnotfit;
		break;

	case R_SPARC_WPLT30:
		uvalue = GETdisp30((unsigned char *)addr);
		uvalue <<= 2;
		uvalue += value;
		if (uvalue & 0x3)
			goto dropsbits;
		uvalue >>= 2;
		uvalue &= MASK(30);
		PUTdisp30(uvalue, (unsigned char *)addr)
		break;

	case R_SPARC_COPY:
		break;

	case R_SPARC_GLOB_DAT:
		uvalue = GETword((unsigned char *)addr);
		uvalue += value;
		PUTword(uvalue, (unsigned char *)addr)
		break;

	case R_SPARC_JMP_SLOT:
#ifdef NO_HIDE	/* Commented out due to ever-changing PLT structure. */
		uvalue = GETplt22((unsigned char *)addr);
		uvalue += value;
		if (Fits(uvalue, 22))
			PUTplt22(uvalue, (unsigned char *)addr)
		else
			goto doesnotfit;
#endif
		break;

	case R_SPARC_RELATIVE:
		uvalue = GETword((unsigned char *)addr);
		uvalue += value;
		PUTword(uvalue, (unsigned char *)addr)
		break;

	case R_SPARC_UA32:
		uvalue = GETword((unsigned char *)addr);
		uvalue += value;
		PUTword(uvalue, (unsigned char *)addr)
		break;

	default:
		lderror(ERR_FATAL,
			"unknown relocation type %d in section %s of file %s",
			rtype, isp->is_name, isp->is_file->ifl_name);

	}
	return;

doesnotfit:
	lderror(ERR_FATAL, "do_reloc: file: %s, %s: new value does not fit.",
		isp->is_file->ifl_name, conv_rel_type_str(rtype));
	/*NOTREACHED*/

dropsbits:
	lderror(ERR_FATAL, "do_reloc: file: %s, %s: dropping bits.",
		isp->is_file->ifl_name, conv_rel_type_str(rtype));
	/*NOTREACHED*/
}

/*
 *	Build a single P.L.T. entry - code is:
 *
 *	sethi	(. - .L0), %g1
 *	ba,a	.L0
 *	sethi	0, %g0		(nop)
 *
 *	.L0 is the address of the first entry in the P.L.T.
 *	This one is filled in by the run-time link editor. We just
 *	have to leave space for it.
 */

static void
#ifdef	__STDC__
plt_entry(Ofl_desc * ofl, Word pltndx)
#else
plt_entry(ofl, pltndx)
	Ofl_desc *	ofl;
	Word		pltndx;		/* PLT index of this one */
#endif
{
	unsigned char *	pltent;	/* PLT entry being created. */
	Sword		pltoff;	/* Offset of this entry from PLT top */

	pltoff = pltndx * PLTENTSZ;
	pltent = (unsigned char *)ofl->ofl_isplt->is_osdesc->os_outdata->d_buf +
		pltoff;

	/*
	 * PLT[0]: sethi %hi(. - .L0), %g0
	 */
	PUTword(SETHIG1, pltent);
	PUTdisp22(pltoff, pltent);

	/*
	 * PLT[1]: ba,a .L0 (.L0 accessed as a PC-relative index of longwords)
	 */
	pltent += PLT_INST_SZ;
	pltoff += PLT_INST_SZ;
	pltoff = -pltoff;
	PUTword(BA_A, pltent);
	PUTdisp22((pltoff >> 2), pltent);

	/*
	 * PLT[2]: sethi 0, %g0 (NOP for delay slot of eventual CTI).
	 */
	pltent += PLT_INST_SZ;
	PUTword(SETHIG0, pltent);

	/*
	 * PLT[3]: sethi 0, %g0 (NOP for PLT padding).
	 */
	pltent += PLT_INST_SZ;
	PUTword(SETHIG0, pltent);
}

/*
 *	Global Function Definitions
 */

/*
 *	Count relocation, G.O.T. and P.L.T. entries for a single
 *	relocation section
 *	this code parallels the code for reloc_sec, below,
 *	which is more heavily commented and actually
 *	performs the relocations counted here
 */
void
#ifdef	__STDC__
reloc_count(Ofl_desc * ofl, Is_desc * isect, Is_desc * rsect, Os_desc * osect)
#else
reloc_count(ofl, isect, rsect, osect)
	Ofl_desc *	ofl;
	Is_desc *	isect;
	Is_desc	*	rsect;
	Os_desc *	osect;
#endif
{
	Boolean load;		/* TRUE if section loadable, else FALSE. */
	Rel *	rend;		/* Just past end of relocation section data. */
	Rel *	reloc;		/* Current entry in relocation section data. */
	Ldsym *	lsp;		/* symbol against which to relocate */
	Word	rsize;		/* Size of relocation section data. */
	Word	rstndx;		/* Relocation index of current entry. */
	Word	rtype;		/* Relocation type of current entry. */
	Word	roffset;	/* Relocation offset of current entry. */

	/* Validate the arguments. */
	if (isect == NULL)
		lderror(ERR_FATAL, "reloc_count: isect was NULL");
	if (rsect == NULL)
		lderror(ERR_FATAL, "reloc_count: rsect was NULL");
	if (osect == NULL)
		lderror(ERR_FATAL, "reloc_count: osect was NULL");


	/* Is input section loadable? */
	load = (isect->is_shdr->sh_flags & SHF_ALLOC) ? TRUE : FALSE;
	rsize = rsect->is_shdr->sh_size;
	reloc = (Rel *) rsect->is_indata->d_buf;

	/*
	 * Read relocation records:  there may be 2 types of relocation
	 * entries: one with an addend field and one without.  A relocation
	 * section will be all of one or the other kind.  These (sparc) will
	 * be all with addend.
	 */
	rend =	reloc + (rsize / sizeof (Rel));
	while (reloc < rend) {
		rtype = ELF32_R_TYPE(reloc->r_info);
		roffset = reloc->r_offset;

		/*
		 * Validate the symbol reference and get the ld symbol table
		 * version of the symbol with which to relocate.
		 */
		if ((rstndx = ELF32_R_SYM(reloc->r_info)) >=
			rsect->is_file->ifl_symscnt)
			lderror(ERR_FATAL, "file=%s: section %s: invalid symbol"
				" offset 0x%x\n", rsect->is_file->ifl_name,
				rsect->is_name, rstndx);

		/*
		 * Test for valid pointer.  N.B.: this test is really only
		 * good on the target machine, but it should be good
		 * enough on a SPARC host as well.
		 */
		if ((lsp = rsect->is_file->ifl_oldndx[rstndx]) == (Ldsym *)0)
			lderror(ERR_FATAL, "Bad input file: %s\n"
				"\tattempting to relocate with respect to "
				"unknown symbol.\n"
				"\tinput section: %s, offset=%#x, symndx=%d, "
				"type=%s",
				isect->is_file->ifl_name, isect->is_name,
				roffset, rstndx, conv_rel_type_str(rtype));

		/*
		 * Step for next relocation.
		 */
		reloc += 1;

		/*
		 * Static case preserving relocations. We know it
		 * is static because -r is illegal in dynamic case.
		 */
		if (rflag) {
			osect->os_szoutrel += sizeof (Rel);
			continue;
		}

		/*
		 * Building an executable file (including .so).  Check
		 * for local symbols first.
		 */
		if (ELF32_ST_BIND(lsp->ls_sym->st_info) == STB_LOCAL) {

			/*
			 * GOT relocation: relocate reference to GOT entry
			 * and initialize GOT entry if not already done.
			 * N.B.!!!  Strictly speaking, a new GOT entry must
			 * be allocated for each <symbol,addend> pair, not
			 * just <symbol>! XXX
			 */
			if (IS_GOT_RELATIVE(rtype)) {
				if (lsp->ls_GOTndx == 0) {
					if (rtype == R_SPARC_GOT13) {
						lsp->ls_GOTndx = GOT_SMALL;
						countSmallGOT++;
					} else
						lsp->ls_GOTndx = GOT_LARGE;
					ofl->ofl_gotcnt++;
					if (Gflag)
					    ofl->ofl_relagotsz += sizeof (Rel);
				} else if ((rtype == R_SPARC_GOT13) &&
				    (lsp->ls_GOTndx == GOT_LARGE)) {
					lsp->ls_GOTndx = GOT_SMALL;
					countSmallGOT++;
				}
			} else if (!IS_PC_RELATIVE(rtype)) {
				if (Gflag && load)
					osect->os_szoutrel += sizeof (Rel);
			}
			continue;
		}

		/*
		 * Have a global or a weak symbol.
		 */

		/*
		 * Relocate reference to GOT entry for this symbol;
		 * if GOT entry has not already been initialized,
		 * do so and create an output relocation record
		 * for it if necessary.  N.B.: a new GOT entry must
		 * be allocated for each <symbol,addend> pair, not
		 * just each <symbol>! XXX  Note also that we should
		 * optimize out allocations for _GLOBAL_OFFSET_TABLE_
		 * and _DYNAMIC.
		 */
		if (IS_GOT_RELATIVE(rtype)) {
			/*
			 * If we're an alias use the real symbol.
			 */
			if (lsp->ls_GLOBndx)
				lsp = lsp->ls_file->
					ifl_oldndx[lsp->ls_GLOBndx];

			if (lsp->ls_GOTndx == 0) {
				if (rtype == R_SPARC_GOT13) {
					lsp->ls_GOTndx = GOT_SMALL;
					countSmallGOT++;
				} else
					lsp->ls_GOTndx = GOT_LARGE;
				ofl->ofl_gotcnt++;
				if (Gflag ||
				    (lsp->ls_ref == REF_DYN_NEED) ||
				    (lsp->ls_sym->st_shndx == SHN_UNDEF)) {
					ofl->ofl_relagotsz += sizeof (Rel);
				}
			} else if ((rtype == R_SPARC_GOT13) &&
			    (lsp->ls_GOTndx == GOT_LARGE)) {
				lsp->ls_GOTndx = GOT_SMALL;
				countSmallGOT++;
			}
			continue;
		}

		/*
		 * PC relative to _GOT_ (and possibly others.)
		 * XXX -- should this be generalized?
		 */
		if (IS_GOT_PC(rtype))
			if (strcmp(lsp->ls_name, Got_usym) == SAME ||
			    strcmp(lsp->ls_name, Got_sym) == SAME)
				continue;

		/*
		 * PLT relocation.  If we don't have a definition or
		 * are building a .so (w/o -Bsymbolic), we create a
		 * PLT entry, and relocate this reference to that
		 * entry.  Otherwise, we relocate reference directly
		 * to the symbol.
		 */
		if (rtype == R_SPARC_WPLT30) {
			if (dmode && ((Gflag && !Bflag_symbolic) ||
			    (lsp->ls_ref == REF_DYN_NEED) ||
			    (lsp->ls_sym->st_shndx == SHN_UNDEF))) {
				if (lsp->ls_PLTndx == 0) {
					lsp->ls_PLTndx = ofl->ofl_pltcnt++;
					ofl->ofl_relapltsz += sizeof (Rel);
				}
			}
			continue;
		}

		/*
		 * Symbol defined in a relocatable file --
		 * non-GOT, non-PLT relocation.
		 * If building a .so (w/o Bsymbolic) just create
		 * a reloc entry since we don't know if definition
		 * we have is one that will be used at run-time;
		 * else do relocation if building a .so w/ Bsymbolic
		 * and the reloc type is not pc-relative, then
		 * create a reloc entry, since vaddr is 0-based.
		 */
		if ((lsp->ls_ref == REF_REL_NEED) &&
		    (lsp->ls_sym->st_shndx != SHN_UNDEF)) {
			if (Gflag && !Bflag_symbolic && load) {
				osect->os_szoutrel += sizeof (Rel);
			} else if (!IS_PC_RELATIVE(rtype))
				if (Gflag && load)
					osect->os_szoutrel += sizeof (Rel);
			continue;
		}

		/*
		 * Undefined symbol or defined in a shared object.
		 * If symbol undefined or building a shared object
		 * or bflag is set, then
		 * just create an output reloc entry; if building
		 * an a.out and bflag is not set:
		 *  1) if symbol is a function, create a P.L.T. entry
		 *	for it and relocate reference to that entry
		 *  2) if symbol is an object we have already
		 *	allocated space for it in bss; we relocate
		 *	the reference to that space; if original
		 *	symbol was initialized data we also create
		 *	a special reloc entry that tells the
		 *	dynamic linker to copy the data at run-time;
		 */
		if ((lsp->ls_ref == REF_DYN_NEED) ||
		    (lsp->ls_sym->st_shndx == SHN_UNDEF)) {
			if ((Gflag || bflag ||
			    (lsp->ls_ref != REF_DYN_NEED) ||
			    (ELF32_ST_TYPE(lsp->ls_sym->st_info) ==
			    STT_NOTYPE))) {
				osect->os_szoutrel += sizeof (Rel);
			} else {
				if (ELF32_ST_TYPE(lsp->ls_sym->st_info) ==
				    STT_FUNC) {
					/*
					 * Function.
					 */
					if (lsp->ls_PLTndx == 0) {
						lsp->ls_PLTndx =
							ofl->ofl_pltcnt++;
						ofl->ofl_relapltsz +=
							sizeof (Rel);
					}
				} else if ((ELF32_ST_TYPE(lsp->
				    ls_sym->st_info) == STT_OBJECT) &&
				    (lsp->ls_sym->st_shndx != SHN_ABS)) {

					/*
					 * If we're a weak symbol aliasing
					 * a global definition, grab the
					 * real symbol information.
					 * Assign the symbol to SHN_COMMON
					 * and flag that we need copy
					 * relocations at startup.  This
					 * is the method by which global,
					 * initialized data is exported from
					 * a .so.
					 */
					if (lsp->ls_GLOBndx) {
						lsp = lsp->ls_file->
						    ifl_oldndx[
						    lsp->ls_GLOBndx];
					}

					lsp->ls_sym->st_shndx =
					    SHN_COMMON;
					lsp->ls_sym->st_value =
					    (lsp->ls_sym->st_size < 8) ?
					    WORD_ALIGN : WORD_ALIGN * 2;
					if ((lsp->ls_scn->is_shdr->sh_type
					    != SHT_NOBITS) &&
					    (lsp->ls_COPYalloc == FALSE)) {
						ofl->ofl_relabsssz +=
							sizeof (Rel);
						lsp->ls_COPYalloc = TRUE;
					}
					DBG_CALL((DBG_REL_4, lsp));

					/*
					 * Make sure the .bss alignment is
					 * still accurate.
					 */
					if (!rflag &&
					    (lsp->ls_sym->st_value >
					    bss_align))
						bss_align =
						    lsp->ls_sym->st_value;

				}
			}
		}
	}
	return;
}

/*
 * allocate_got: if a GOT is to be made, after the section is built this
 * function is called to allocate all the GOT slots.  The allocation is
 * deferred until after all GOTs have been counted and sorted according
 * to their size, for only then will we know how to allocate them on
 * a processor like SPARC which has different models for addressing the
 * GOT.  SPARC has two: small and large, small uses a signed 13-bit offset
 * into the GOT, whereas large uses an unsigned 32-bit offset.
 */
static	Word small_index;	/* starting index for small GOT entries */
static	Word large_index;	/* starting index for large GOT entries */

static void
#ifdef	__STDC__
assign_got(Ldsym * lsp)
#else
assign_got(lsp)
	Ldsym *	lsp;
#endif
{
	switch (lsp->ls_GOTndx) {
	case GOT_SMALL:
		lsp->ls_GOTndx = small_index++;
		if (small_index == 0)
			small_index = GOT_XNumber;
		break;
	case GOT_LARGE:
		lsp->ls_GOTndx = large_index++;
		break;
	default:
		lderror(ERR_FATAL, "internal error: "
		    "assign_got() invalid got index 0x%x for "
		    "symbol `%s'", lsp->ls_GOTndx, lsp->ls_name);
	}
}

void
allocate_got()
{
	Word		bkt;
	Listnode *	lnp;
	Ldsym *		lsp;
	Ifl_desc *	ifl;
	int		local, ndx;

	/*
	 * Sanity check -- is this going to fit at all?
	 */
	if (countSmallGOT > SMALL_GOT_ENTS)
		lderror(ERR_FATAL,
		    "too many symbols require \"small\" PIC references:\n"
		    "\thave %d, maximum %d -- recompile some modules -K PIC.",
		    countSmallGOT, SMALL_GOT_ENTS);

	/*
	 * Set starting offset to be either 0, or a negative index into
	 * the GOT based on the number of small symbols we've got.
	 */
	negative_got_offset = countSmallGOT > (SMALL_GOT_ENTS / 2) ?
	    -(countSmallGOT - (SMALL_GOT_ENTS / 2)) : 0;

	/*
	 * Scan all symbols, for each symbol, assign it an index appropriate
	 * to the size of instruction used to reference it.
	 */
	small_index = negative_got_offset == 0 ?
	    GOT_XNumber : negative_got_offset;
	large_index = negative_got_offset + countSmallGOT;

	/*
	 * Assign offsets for locals.
	 */
	for (LIST_TRAVERSE(&Ifl_list, lnp, ifl)) {
		if ((local = ifl->ifl_locscnt) == 0)
			continue;
		for (ndx = 1; ndx < local; ndx++) {
			lsp = &(ifl->ifl_locs[ndx]);
			if (lsp->ls_GOTndx)
				assign_got(lsp);
		}
	}

	/*
	 * Assign offsets for globals.
	 */
	for (bkt = 0; bkt < SYM_NBKTS; bkt++)
		for (LIST_TRAVERSE(&Ldsym_bkt[bkt], lnp, lsp)) {
			if (lsp->ls_GOTndx)
				assign_got(lsp);
		}

	/*
	 * Assign bias to GOT symbols.
	 */
	if (lsp = sym_find(Got_sym, SYM_NOHASH)) {
		lsp->ls_sym->st_value = -negative_got_offset * GOTENTSZ;
	}
	if (lsp = sym_find(Got_usym, SYM_NOHASH)) {
		lsp->ls_sym->st_value = -negative_got_offset * GOTENTSZ;
	}
}

/*
 * Machine dependent part of relocate() that initializes the first GOT entry
 * and fills in the reserved slot of the PLT (but not on SPARC.)
 */
void
#ifdef	__STDC__
fillin_gotplt(Ofl_desc * ofl)
#else
fillin_gotplt(ofl)
	Ofl_desc *	ofl;
#endif
{
	Ldsym *		lsp;

	/*
	 * Initialize first GOT entry with address of dynamic section.
	 */
	if ((lsp = sym_find(Dyn_usym, SYM_NOHASH)) == NULL)
		lderror(ERR_FATAL, "internal error: `%s' not found in ld "
			"symbol table", Dyn_usym);

	if (lsp->ls_GOTdone)
		return;

	PUT4(lsp->ls_sym->st_value,
	    ((unsigned char *)ofl->ofl_isgot->is_osdesc->os_outdata->d_buf +
	    (-negative_got_offset * GOTENTSZ)));
}

/*
 *	Process a single relocation section.
 *
 *	There are 2 types of relocation: globals/non-section locals
 *	and section locals.
 *
 *	For globals and non-section locals,
 *	the reference location or relocation
 *	entry addend field contains a signed constant.
 *	The relocated value is the value (vaddr) of the
 *	symbol referenced plus that constant.  If the relocation
 *	type is pc-relative, the address of the reference point
 *	is subtracted from the value.
 *
 *	For section locals, the reference point contains a signed
 *	constant plus the offset of the symbol definition into the
 *	section in which it is defined. The relocated value is the
 *	constant plus offset plus virtual address of the section
 *	containing the symbol definition. Again, if the relocation
 *	type is pc-relative, the address of the reference point
 *	is subtracted from the value.
 */
void
#ifdef	__STDC__
reloc_sec(Ofl_desc * ofl, Is_desc * isect, Is_desc * rsect, Os_desc * osect)
#else
reloc_sec(ofl, isect, rsect, osect)
	Ofl_desc *	ofl;
	Is_desc	*	isect;
	Is_desc	*	rsect;
	Os_desc	*	osect;
#endif
{
	Word	R1addr;
	Boolean load;		/* TRUE if section loadable, else FALSE. */
	Boolean	suppress_relocation;
	Word	ovalue;
	Sword	raddend;	/* Addend from relocation entry, if any */
	Rel *	rend;		/* Just past end of relocation section data. */
	Word	refaddr;
	Rel *	reloc;		/* Current entry in relocation section */
	Ldsym *	lsp;		/* symbol against which relocation occurs */
	Word	roff;
	Word	rsize;		/* Size of relocation section data */
	Word	rstndx;
	Word	rtype;		/* Relocation type of current entry */
	Word	value;
	CONST char *symname;
	CONST char *filname;

	CONST char *Errmsg_sgo = "internal error: small GOT overflows field "
				"for local symbol %s with value %d";
	/*
	 * Validate arguments.
	 */
	if (ofl->ofl_isplt) {
		Os_desc	*	osc = ofl->ofl_isplt->is_osdesc;
		if (osc == NULL)
			lderror(ERR_FATAL, "reloc_sec: "
				"plt output section descriptor is null");
		if (osc->os_outrels == NULL)
			lderror(ERR_FATAL, "reloc_sec: "
				"plt output relocation descriptor is null");
	}
	if (isect == NULL)
		lderror(ERR_FATAL, "reloc_sec: isect was NULL");
	if (rsect == NULL)
		lderror(ERR_FATAL, "reloc_sec: rsect was NULL");
	if (osect == NULL)
		lderror(ERR_FATAL, "reloc_sec: osect was NULL");

	/*
	 * Is input section lodable?
	 */
	load = (isect->is_shdr->sh_flags & SHF_ALLOC) ? TRUE : FALSE;
	rsize = rsect->is_shdr->sh_size;
	reloc = (Rel *) rsect->is_indata->d_buf;

	/*
	 * If we've not yet calculated the PLT offset, and we need to, do
	 * it now.
	 */
	if ((pltoff == 0) && dmode && ofl->ofl_isplt)
		pltoff =
		    ofl->ofl_isplt->is_osdesc->os_outrels->is_offset -
		    ofl->ofl_isrela->is_offset;

	/*
	 * Read relocation records.
	 * There may be 2 types of relocation entries: one with
	 * an addend field and one without.  A relocation section will
	 * be all of one or the other kind.  SPARC's will be all with addend.
	 */
	rend = reloc + (rsize / sizeof (Rel));
	while (reloc < rend) {
		roff = reloc->r_offset;
		rtype = ELF32_R_TYPE(reloc->r_info);
		rstndx = ELF32_R_SYM(reloc->r_info);
		raddend = reloc->r_addend;
		reloc += 1;

		/*
		 * Get the ld symbol table version of the relocation symbol,
		 * and its new updated value.  Also determine the symbol
		 * name and the input filename for possible diagnostic
		 * usages (refer build_reloc()).
		 */
		lsp = rsect->is_file->ifl_oldndx[rstndx];
		value = lsp->ls_sym->st_value;
		symname = *lsp->ls_name ? lsp->ls_name : Nullstr;
		filname = rsect->is_file->ifl_name;
		DBG_CALL((DBG_REL_5, rtype, roff, raddend, symname, rsect));

		/*
		 * Calculate virtual address of reference point; equals offset
		 * into section + vaddr of section for loadable sections, or
		 * offset * plus section displacement for nonloadable sections.
		 */
		refaddr = (load && !rflag) ?
		    roff + isect->is_vaddr : roff + isect->is_displ;

		/*
		 * Static case preserving relocations. We know it is static
		 * because -r is illegal in dynamic case.
		 */
		if (rflag) {
			Sym *	sym = lsp->ls_sym;
			if ((ELF32_ST_BIND(sym->st_info) == STB_LOCAL) &&
			    (ELF32_ST_TYPE(sym->st_info) == STT_SECTION))
				/*
				 * Relocation off section symbol: update
				 * reference location to account for
				 * displacement of input section containing
				 * symbol definition.
				 */
				build_reloc(osect, rtype,
					lsp->ls_scn->is_osdesc->
					os_ndxscnsym, refaddr, &orels,
					(Sword) lsp->ls_scn->is_displ +
					raddend, symname, filname, roff);
			else
				build_reloc(osect, rtype, lsp->ls_outndx,
					refaddr, &orels, raddend, symname,
					filname, roff);
			continue;
		}

		/*
		 * Building an executable (including .so.)
		 */

		/*
		 * Handle local symbol references.
		 */
		if (ELF32_ST_BIND(lsp->ls_sym->st_info) == STB_LOCAL) {
			suppress_relocation = FALSE;
			if (ELF32_ST_TYPE(lsp->ls_sym->st_info) ==
			    STT_SECTION)

				/*
				 * For section symbols, value is vaddr of the
				 * section for loadable sections, displacement
				 * of the input section within its output
				 * section for non-loadable.
				 */
				value =
				    (lsp->ls_scn->is_shdr->sh_flags &
				    SHF_ALLOC) ?
				    lsp->ls_scn->is_vaddr :
				    lsp->ls_scn->is_displ;

			/*
			 * Global offset table relocation: relocate reference to
			 * GOT entry and initialize GOT entry if not already
			 * done; if a shared object, create an output reloc
			 * entry for GOT since address we calculate is relative
			 * to 0.
			 */
			if (IS_GOT_RELATIVE(rtype)) {
				ovalue = value;
				value = (Word) (ofl->ofl_isgot->is_vaddr) +
				    (-negative_got_offset * GOTENTSZ) +
				    (lsp->ls_GOTndx * GOTENTSZ);

				if (!lsp->ls_GOTdone) {
					lsp->ls_GOTdone = TRUE;
					R1addr = (Word)((char *)
					    (ofl->ofl_isgot->is_osdesc->
					    os_outdata->d_buf) +
					    (-negative_got_offset * GOTENTSZ) +
					    (lsp->ls_GOTndx * GOTENTSZ));
					PUTword(ovalue, (char *)R1addr);
					DBG_CALL((DBG_REL_6, R1addr, ovalue,
						ofl->ofl_isgot->is_osdesc->
						os_name));

					if (Gflag) {
						build_reloc(
						    ofl->ofl_isgot->is_osdesc,
						    (Word) R_SPARC_RELATIVE,
						    (Word) STN_UNDEF,
						    value, &ofl->ofl_relagotsz,
						    raddend,
						    symname, filname, roff);
					}
				}
			}

			/*
			 * Determine relocations to be emitted from this
			 * relocation entry, and relocations to be performed.
			 * We leave "dangling" relocations to local symbols
			 * that reside in .so files and that are not PC
			 * relative (and therefore are not affected by their
			 * final absolute location) or that are not relative
			 * to the GOT (and similarly unaffected.)
			 */
			if (IS_PC_RELATIVE(rtype))
				value -= refaddr;
			else if (IS_GOT_RELATIVE(rtype)) {
				value = lsp->ls_GOTndx * GOTENTSZ;
				if (rtype == R_SPARC_GOT13)
					if (Fits((long) value, 13))
						value &= MASK(13);
					else
						lderror(ERR_FATAL, Errmsg_sgo,
						    lsp->ls_name, value);
			} else if (Gflag && load) {
				if (rtype != R_SPARC_32)
					build_reloc(osect, rtype,
					    lsp->ls_scn->is_osdesc->
					    os_ndxscnsym,
					    refaddr, &orels,
					    (Sword) value + raddend,
					    symname, filname, roff);
				else
					build_reloc(osect,
					    (Word) R_SPARC_RELATIVE,
					    (Word) STN_UNDEF, refaddr, &orels,
					    (Sword) value + raddend,
					    symname, filname, roff);
				suppress_relocation = TRUE;
			}
			if (!suppress_relocation)
				do_reloc(isect, osect, rtype, roff,
					value + raddend);
			continue;
		}

		/*
		 * If here, we have a global or weak symbol.
		 */

		/*
		 * Relocate reference to GOT entry for this symbol; if GOT
		 * entry has not already been initialized, do so and create
		 * an output relocation record for it if necessary.
		 */
		if (IS_GOT_RELATIVE(rtype)) {
			Ldsym *		_lsp;
			Is_desc *	isc = ofl->ofl_isgot;

			ovalue = value;
			/*
			 * If we're an alias use the real symbol.
			 */
			if (lsp->ls_GLOBndx)
				_lsp = lsp->ls_file->
					ifl_oldndx[lsp->ls_GLOBndx];
			else
				_lsp = lsp;

			value = (Word)(isc->is_vaddr) +
			    (-negative_got_offset * GOTENTSZ) +
			    (_lsp->ls_GOTndx * GOTENTSZ);
			if (!_lsp->ls_GOTdone) {
				_lsp->ls_GOTdone = TRUE;
				R1addr = (Word)((char *)
				    (isc->is_osdesc->os_outdata->d_buf) +
				    (-negative_got_offset * GOTENTSZ) +
				    (_lsp->ls_GOTndx * GOTENTSZ));

				/*
				 * If building a .so (w/o Bsymbolic) or the
				 * symbol is undefined or defined in a .so, we
				 * initialize the GOT entry with 0 and create
				 * a reloc entry; otherwise we place the symbol
				 * value in the GOT entry - if building a
				 * .so w/ Bsymbolic we still need a reloc
				 * entry, since the value calculated is 0-based.
				 */
				if ((_lsp->ls_ref == REF_DYN_NEED) ||
				    (_lsp->ls_sym->st_shndx == SHN_UNDEF) ||
				    (Gflag && !Bflag_symbolic)) {
					DBG_CALL((DBG_REL_6, R1addr, 0,
					isc->is_osdesc->os_name));
					PUTword(0, (char *)R1addr);
					build_reloc(isc->is_osdesc,
					    (Word) R_SPARC_GLOB_DAT,
					    lsp->ls_outndx, value,
					    &ofl->ofl_relagotsz,
					    raddend, symname, filname, roff);
				} else {
					DBG_CALL((DBG_REL_6, R1addr, ovalue,
					isc->is_osdesc->os_name));
					PUTword(ovalue, (char *)R1addr);
					if (Gflag && Bflag_symbolic) {
						build_reloc(isc->is_osdesc,
						    (Word) R_SPARC_RELATIVE,
						    (Word) STN_UNDEF,
						    value, &ofl->ofl_relagotsz,
						    raddend,
						    symname, filname, roff);
					}
				}
			}
			value = _lsp->ls_GOTndx * GOTENTSZ;
			if (rtype == R_SPARC_GOT13)
				if (Fits((long) value, 13))
					value &= MASK(13);
				else
					lderror(ERR_FATAL, Errmsg_sgo,
					    lsp->ls_name, value);
			do_reloc(isect, osect, rtype, roff, value + raddend);
			continue;
		}

		/*
		 * PC relative to _GOT_ (and possibly others.)
		 * XXX -- should this be generalized?
		 */
		if (IS_GOT_PC(rtype))
			if (lsp->ls_sym->st_shndx == SHN_ABS)
				if (strcmp(lsp->ls_name, Got_usym) == SAME ||
				    strcmp(lsp->ls_name, Got_usym) == SAME) {
					value -= refaddr;
					do_reloc(isect, osect, rtype, roff,
					    value + raddend);
					continue;
				}

		/*
		 * Procedure linkage table reloc if we don't have a definition
		 * or are building a shared object (w/o Bsymbolic) we create a
		 * PLT entry, and relocate this reference to that entry - else
		 * we relocate reference directly to symbol.
		 */
		if (rtype == R_SPARC_WPLT30) {
			Is_desc *	isc = ofl->ofl_isplt;

			if (dmode && ((Gflag && !Bflag_symbolic) ||
			    (lsp->ls_ref == REF_DYN_NEED) ||
			    (lsp->ls_sym->st_shndx == SHN_UNDEF))) {
				value = (Word)(isc->is_vaddr) +
				    (lsp->ls_PLTndx * PLTENTSZ);
				if (!lsp->ls_PLTdone) {
					lsp->ls_PLTdone = TRUE;
					plt_entry(ofl, lsp->ls_PLTndx);
					build_reloc(isc->is_osdesc,
					    (Word) R_SPARC_JMP_SLOT,
					    lsp->ls_outndx,
					    value, &ofl->ofl_relapltsz, raddend,
					    symname, filname, roff);
				}
			}
			value -= refaddr;
			do_reloc(isect, osect, rtype, roff, value + raddend);
			continue;
		}

		/*
		 * Symbol defined in a relocatable, non-GOT, non-PLT relocation.
		 * If building a .so (w/o Bsymbolic) just create
		 * a reloc entry since we don't know if definition
		 * we have is one that will be used at run-time;
		 * else do relocation if building a .so w/ Bsymbolic
		 * and the reloc type is not pc-relative,
		 * create a reloc entry, since vaddr is 0-based.
		 */
		if ((lsp->ls_ref == REF_REL_NEED) &&
		    (lsp->ls_sym->st_shndx != SHN_UNDEF)) {
			if (Gflag && !Bflag_symbolic && load)
				build_reloc(osect, rtype, lsp->ls_outndx,
				    refaddr, &orels, raddend, symname,
				    filname, roff);
			else {
				if (IS_PC_RELATIVE(rtype))
					value -= refaddr;
				else if (Gflag && Bflag_symbolic && load) {
					build_reloc(osect,
					    (Word) R_SPARC_RELATIVE,
					    (Word) STN_UNDEF, refaddr, &orels,
					    raddend, symname, filname, roff);
				}
				do_reloc(isect, osect, rtype, roff,
					value + raddend);
			}
			continue;
		}

		/*
		 * Undefined symbol or defined in a shared object.
		 * If symbol undefined or building a shared object
		 * or bflag is set, then just create an output
		 * relocation entry; if building an a.out of no bflag:
		 *  1) if symbol is a function, create a PLT entry
		 *	for it and relocate reference to that entry;
		 *  2) if symbol is an object we have already
		 *	  allocated space for it in bss; we relocate
		 *	  the reference to that space; if original
		 *	  symbol was initialized data we also create
		 *	  a special reloc entry that tells the
		 *	  dynamic linker to copy the data at run-time.
		 */
		if ((lsp->ls_ref == REF_DYN_NEED) ||
		    (lsp->ls_sym->st_shndx == SHN_UNDEF)) {
			if ((Gflag || bflag ||
			    (lsp->ls_ref != REF_DYN_NEED) ||
			    (ELF32_ST_TYPE(lsp->ls_sym->st_info) ==
			    STT_NOTYPE))) {
				build_reloc(osect, rtype, lsp->ls_outndx,
				    refaddr, &orels, raddend, symname,
				    filname, roff);
			} else {
				if (ELF32_ST_TYPE(lsp->ls_sym->st_info) ==
				    STT_FUNC) {
					Is_desc *	isc = ofl->ofl_isplt;

					/*
					 * Function.
					 */
					value = (Word)(isc->is_vaddr) +
					    (lsp->ls_PLTndx * PLTENTSZ);
					if (!lsp->ls_PLTdone) {
						lsp->ls_PLTdone = TRUE;
						plt_entry(ofl,
							lsp->ls_PLTndx);
						build_reloc(
						    isc->is_osdesc,
						    (Word) R_SPARC_JMP_SLOT,
						    lsp->ls_outndx,
						    value, &ofl->ofl_relapltsz,
						    raddend,
						    symname, filname, roff);
					}
				} else if ((ELF32_ST_TYPE(
				    lsp->ls_sym->st_info) ==
				    STT_OBJECT) &&
				    (lsp->ls_sym->st_shndx != SHN_ABS)) {
					Ldsym *	_lsp;

					if (lsp->ls_GLOBndx)
						_lsp = lsp->ls_file->
						    ifl_oldndx[lsp->
						    ls_GLOBndx];
					else
						_lsp = lsp;

					if (_lsp->ls_scn->
					    is_shdr->sh_type != SHT_NOBITS) {
						if (!_lsp->ls_COPYdone) {
							_lsp->ls_COPYdone =
							    TRUE;
							build_reloc(
							    ofl->ofl_isbss->
							    is_osdesc,
							    (Word) R_SPARC_COPY,
							    lsp->ls_outndx,
							    value,
							    &ofl->ofl_relabsssz,
							    raddend, symname,
							    filname, roff);
						}
					}
				}

				/* XXX are other types errors ? */
				if (IS_PC_RELATIVE(rtype))
					value -= refaddr;
				do_reloc(isect, osect, rtype, roff,
					value + raddend);
			}
		}
	}
	return;
}
