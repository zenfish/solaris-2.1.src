/*	@(#)cds.h 3.5 89/08/17 SMI	*/
/* Copyright (c) 1988 by Sun Microsystems, Inc. */

/*
 * CD/I Simulator (user-level implementation)
 */

char	*prog;			/* program name */
char	*cds_errormsg[];	/* error message strings */
int	realdevice;		/* TRUE if CDS hardware, else shared memory */
int	childpid;		/* pid of fork()ed child, if any */

/* user-level simulator global routines */
int	cds_parse_arg();
int	cds_map_device();
int	cds_make_diskmap();

int		cds_checkstatus();
int		cds_init();
int		cds_meminit();
int		cds_playrec();
int		cds_sctalloc();
int		cds_sctdone();
int		cds_sctinit();
int		cds_start();
u_long	cds_mapmemory();
u_long	cds_memalloc();
u_long	cds_memmax();
u_long	rmlargest();
void	cds_enable();
void	cds_halt();
void	cds_interrupt();
void	cds_memfree();
void	cds_memfreeall();
void	cds_memrelease();
void	cds_reinit();
void	cds_sctfree();
void	cds_sctfreeall();
void	cds_sctrelease();
void	cds_sctsetup();
void	cds_sctsetvalid();
