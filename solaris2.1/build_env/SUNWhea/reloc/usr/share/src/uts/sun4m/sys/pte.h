/*
 * Copyright (c) 1991, by Sun Microsystems, Inc.
 */

#ifndef _SYS_PTE_H
#define	_SYS_PTE_H

#pragma ident	"@(#)pte.h	1.27	92/08/10 SMI"

/*
 * Copyright (c) 1988, Sun Microsystems, Inc. All Rights Reserved.
 * Sun considers its source code as an unpublished, proprietary
 * trade secret, and it is available only under strict license
 * provisions. This copyright notice is placed here only to protect
 * Sun in the event the source is deemed a published work. Disassembly,
 * decompilation, or other means of reducing the object code to human
 * readable form is prohibited by the license agreement under which
 * this code is provided to the user or company in possession of this
 * copy
 *
 * RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the
 * Government is subject to restrictions as set forth in subparagraph
 * (c) (1) (ii) of the Rights in Technical Data and Computeer Software
 * clause at DFARS 52.227-7013 and in similar clauses in the FAR and
 * NASA FAR Supplement
 */

#ifndef _ASM
#include <sys/types.h>
#endif /* _ASM */

#ifdef	__cplusplus
extern "C" {
#endif

#ifndef _ASM
/* FIXME: This is for non Maxiray SRMMU */
#ifdef FIXME
/* Now define what a flush/probe request looks like */
union flush_probe {
	struct fp_struct {
		u_int VirtualPageNumber:20;
		u_char fp_type:4;
		u_int Reserved:8;	/* Must be 0 */
	} fp;
	u_int fp_word;
};
#endif /* FIXME */

/* FIXME: Maxiray has its own flavor */
union flush_probe {
	struct fp_struct {
		u_int VirtualPageNumber:25;
		u_int Reserved:3;	/* Must be 0 */
		u_char fp_type:4;
	} fp;
	u_int fp_word;
};
#endif /* !_ASM */

/*
 * FIXME: This is for non Maxiray SRMMU, but there seems to
 *	  be no references to these macro in the code anyway.
 */
#ifdef FIXME
#define	FLP_VPN(a)	(((a) << 12) & 0xFFFFF000)
#define	FLP_TYPE(b)	(((b) << 8) & 0x00000F00)
#define	FLP_XVPN(a)	(((a) >> 12) & 0xFFFFF)
#define	FLP_XTYPE(b)	(((b) >> 8) & 0xF)
#endif /* FIXME */

/* The values of the type field above */
#define	MMU_FLP_PTE		0
#define	MMU_FLP_LEVEL2		1	/* segment */
#define	MMU_FLP_LEVEL1		2	/* region */
#define	MMU_FLP_ROOT		3	/* context */
#define	MMU_FLP_ALL		4	/* all */
/* 5-0xf are reserved */

#ifndef _ASM

/*
 * generate a pte for the specified page frame, with the
 * specified permissions, possibly cacheable.
 * note: upper bits of page frame may modify the space value,
 * this is a feature not a bug.
 */

#define	MRPTEOF(s, p, a, c, m, r)		\
	(((s)<<28)|((p)<<8)|((c)<<7)|((m)<<6)|	\
	((r)<<5)|((a)<<2)|MMU_ET_PTE)

#define	PTEOF(s, p, a, c)	MRPTEOF(s, p, a, c, 0, 0)

typedef struct pte {
	u_int PhysicalPageNumber:24;
	u_char Cacheable:1;
	u_char Modified:1;
	u_char Referenced:1;
	u_char AccessPermissions:3;
	u_char EntryType:2;
} pte_t;

struct proot {
	u_int rootMap:4;
	u_int rootBoundary:20;
	u_char Cacheable:1;
	u_char Modified:1;
	u_char Referenced:1;
	u_char AccessPermissions:3;
	u_char EntryType:2;
};

struct pfirst {
	u_int firstTopMap:4;
	u_int firstMap:8;
	u_int firstBoundary:12;
	u_char Cacheable:1;
	u_char Modified:1;
	u_char Referenced:1;
	u_char AccessPermissions:3;
	u_char EntryType:2;
};

struct psecond {
	u_int secondTopMap:12;
	u_int secondMap:6;
	u_int secondBoundary:6;
	u_char Cacheable:1;
	u_char Modified:1;
	u_char Referenced:1;
	u_char AccessPermissions:3;
	u_char EntryType:2;
};

union ptes {
	struct pte pte;
	u_int pte_int;
};
#endif /* !_ASM */

#define	PTE_REF_MASK		0x20
#define	PTE_MOD_MASK		0x40
#define	PTE_RM_MASK		0x60
#define	PTE_ETYPE(a)		((a) & 0x3)
#define	PTE_ETYPEMASK		(0x3)
#define	PTE_PERMS(b)		(((b) & 0x7) << 2)
#define	PTE_PERMMASK		((0x7 << 2))
#define	PTE_PERMSHIFT		(2)
#define	PTE_REF(c)		(((c) & 0x1) << 5)
#define	PTE_MOD(c)		(((c) & 0x1) << 6)
#define	PTE_CACHEABLE(d)	(((d) & 0x1) << 7)
#define	PTE_PFN(p)		((p >> 8) & 0xFFFFFF)
#define	PTE_DSI_PPN(d, p)	((((d) & 0x3) << 22) | (p) & 0x3FFFFF)

#define	PTE_DSI_MAINMEM		0
#define	PTE_DSI_REGS		1
#define	PTE_DSI_VME16		2
#define	PTE_DSI_VME32		3

#define	PTE_BUSTYPE(p)		(((p) >> 20) & 0xF)
#define	PTE_BUSTYPE_PFN(b, p)	((((b) & 0xF) << 20) | (p) & 0xFFFFF)

#define	pte_valid(pte) (((pte)->EntryType) == MMU_ET_PTE)

#define	pte_konly(pte) (((pte)->AccessPermissions == MMU_STD_SRX) || \
			((pte)->AccessPermissions == MMU_STD_SRWX))

#define	pte_ronly(pte) (((pte)->AccessPermissions == MMU_STD_SRUR) || \
			((pte)->AccessPermissions == MMU_STD_SXUX) || \
			((pte)->AccessPermissions == MMU_STD_SRXURX) || \
			((pte)->AccessPermissions == MMU_STD_SRX))

#ifdef sun4m
#define	pte_memory(pte) (((pte)->PhysicalPageNumber & 0xf00000) == 0)
#endif sun4m

#ifdef sun4d
#define	pte_memory(pte) ((pte)->Cacheable)
#endif sun4d

#define	MAKE_PFNUM(a)	\
	(((struct pte *)(a))->PhysicalPageNumber)

/* Definitions for EntryType */

#define	MMU_ET_INVALID		0
#define	MMU_ET_PTP		1
#define	MMU_ET_PTE		2

#define	PG_V			MMU_ET_PTE

/* Definitions for AccessPermissions */

#define	MMU_STD_SRUR		0
#define	MMU_STD_SRWURW		1
#define	MMU_STD_SRXURX		2
#define	MMU_STD_SRWXURWX	3
#define	MMU_STD_SXUX		4
#define	MMU_STD_SRWUR		5
#define	MMU_STD_SRX		6
#define	MMU_STD_SRWX		7

#define	MAKE_PROT(v)		PTE_PERMS(v)
#define	PG_PROT			MAKE_PROT(0x7)
#define	PG_KW			MAKE_PROT(MMU_STD_SRWX)
#define	PG_KR			MAKE_PROT(MMU_STD_SRX)
#define	PG_UW			MAKE_PROT(MMU_STD_SRWXURWX)
#define	PG_URKR			MAKE_PROT(MMU_STD_SRUR)
#define	PG_UR			MAKE_PROT(MMU_STD_SRUR)
#define	PG_UPAGE		MAKE_PROT(MMU_SRWUR)

#define	MMU_STD_PAGEMASK	0xFFFFFF000
#define	MMU_STD_PAGESHIFT	12 /* only maps 35:12 */
#define	MMU_STD_PTPSHIFT	6 /* Pointer is 35:6 */
#define	MMU_STD_PAGESIZE	(1 << MMU_STD_PAGESHIFT)

#define	MMU_STD_SEGSHIFT	18
#define	MMU_STD_RGNSHIFT	24

#define	MMU_STD_ROOTMASK	0xFFFFF /* after pageshift */
#define	MMU_STD_ROOTSHIFT	20
#define	MMU_STD_FIRSTMASK	0xFFF
#define	MMU_STD_FIRSTSHIFT	12
#define	MMU_STD_SECONDMASK	0x3F
#define	MMU_STD_SECONDSHIFT	6
#define	MMU_STD_THIRDMASK	0x0
#define	MMU_STD_THIRDSHIFT	0

#define	MMU_STD_THIRDTOP	0xFFF
#define	MMU_STD_SECONDTOP	0x3FFFF
#define	MMU_STD_FIRSTTOP	0xFFFFFF

#define	MMU_ROOT_XTR(a)		(((a) & 0xFFFFF000) >> MMU_STD_PAGESHIFT)
#define	MMU_FIRST_XTR(a)	(((a)&0x00FFF000) >> MMU_STD_PAGESHIFT)
#define	MMU_SECOND_XTR(a)	(((a)&0x0003F000) >> MMU_STD_PAGESHIFT)

#define	MMU_L1_INDEX(a) (((a) & 0xFF000000) >> \
	(MMU_STD_PAGESHIFT + MMU_STD_FIRSTSHIFT))
#define	MMU_L2_INDEX(a) (((a)&0x00FC0000) >>  \
	(MMU_STD_PAGESHIFT + MMU_STD_SECONDSHIFT))
#define	MMU_L3_INDEX(a) (((a)&0x0003F000) >>  \
	(MMU_STD_PAGESHIFT + MMU_STD_THIRDSHIFT))

#define	MMU_L1_VA(a)	((a << \
	(MMU_STD_PAGESHIFT + MMU_STD_FIRSTSHIFT)) & 0xff000000)
#define	MMU_L2_VA(a)	((a << \
	(MMU_STD_PAGESHIFT + MMU_STD_SECONDSHIFT)) & 0xfc0000)
#define	MMU_L3_VA(a)	((a  << \
	(MMU_STD_PAGESHIFT + MMU_STD_THIRDSHIFT)) & 0x3f000)

/*
 * Macro for translating a virtual address to a physical page frame
 * number.
 */
#define	VA_TO_PFN(va)	(PTE_PFN(mmu_probe(va)))

/*
 * Macro for translating a virtual address to a physical address.
 * Assumes that bits <35:32> of the physical address are 0.
 */
#define	VA_TO_PA(va)	(VA_TO_PFN(va) << MMU_STD_PAGESHIFT)

#ifndef _ASM
extern struct pte mmu_pteinvalid;
#endif /* _ASM */
#define	MMU_STD_INVALIDPTP	(0)	/* 0 entry type */
#define	MMU_STD_INVALIDPTE	(0)	/* 0 entry type */

/* For vac.s */
#define	SEGMENT_SHIFT (MMU_STD_SECONDSHIFT+MMU_STD_PAGESHIFT)

#ifndef _ASM
/*
 * generate a ptp referencing a table starting at the specified
 * physical address.
 */
#define	PTPOF(pa)	(((((unsigned)(pa))>>MMU_STD_PTPSHIFT)<<2)|MMU_ET_PTP)

struct ptp {
	u_int PageTablePointer:30;
	u_char EntryType:2; /* Checked for validity */
};

union ptpe {
	struct pte pte;
	struct ptp ptp;
	u_int ptpe_int;
};

#endif /* !_ASM */

#define	MMU_NPTE_ONE	256		/* 256 PTEs in first level table */
#define	MMU_NPTE_TWO	64
#define	MMU_NPTE_THREE	64

/*
 * Macros so we can look at page numbers and tell what is on
 * the other end. The function "bustype" is in autoconf.c where
 * it is allowed to know the physical memory layout of the machine,
 * which we SHOULD be getting from the devinfo tree.
 */
#define	BT_UNKNOWN	1	/* not a defined map area */
#define	BT_OBMEM	2	/* system memory */
#define	BT_OBIO		3	/* on-board devices */
#define	BT_VIDEO	4	/* onboard video */
#define	BT_SBUS		5	/* S-Bus */
#define	BT_VME		6	/* VME Bus */

#if !defined(_ASM) && defined(_KERNEL)
/* utilities from autoconf.c */
extern int	bustype();
/* utilities defined in locore.s */
extern	struct pte Sysmap[];
extern	char Sysbase[];
extern	char Syslimit[];
extern	char E_Sysbase[];
extern	char E_Syslimit[];

/* these should be going away soon */
extern	char CADDR1[];
extern	struct pte mmap[];


/*
 * These defines are just here to be an aid
 * for someone that was using these defines.
 */
#define	Usrptmap	Sysmap
#define	usrpt		Sysbase
#endif /* !defined(_ASM) && defined(_KERNEL) */

#ifdef	__cplusplus
}
#endif

#endif /* !_SYS_PTE_H */
