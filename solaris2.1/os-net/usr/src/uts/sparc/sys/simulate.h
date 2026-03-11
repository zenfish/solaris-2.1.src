/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */
#ifndef _SYS_SIMULATE_H
#define	_SYS_SIMULATE_H

#ident	"@(#)simulate.h	1.2	92/07/14 SMI"

/*
 * SPARC instruction simulator return codes.
 */
#define	SIMU_SUCCESS	1	/* simulation worked */
#define	SIMU_ILLEGAL	2	/* tried to simulate an illegal instuction */
#define	SIMU_FAULT	3	/* simulation generated an illegal access */
#define	SIMU_DZERO	4	/* simulation generated divide by zero */
#define	SIMU_UNALIGN	5	/* simulation generated an unaligned access */

#ifndef _ASM
extern int simulate_unimp(struct regs *, caddr_t *);
extern int do_unaligned(struct regs *, caddr_t *);
extern int calc_memaddr(struct regs *, caddr_t *);
extern int is_atomic(struct regs *);
#endif /* _ASM */

#endif	/* _SYS_SIMULATE_H */
