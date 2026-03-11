#ident	"@(#)standalloc.c	1.4	92/07/14 SMI"

/*
 * Copyright (c) 1988-1991 Sun Microsystems, Inc.
 * from @(#)standalloc.c 1.27 90/08/22
 */

/*
 * standalloc.c
 *
 * ROM Monitor's routines for allocating resources needed on a temporary
 * basis (eg, for initialization or for boot drivers).
 *
 * Note, all requests are rounded up to fill a page.  This is not a
 * malloc() replacement!
 */

#include <sys/param.h>
#include <sys/sysmacros.h>
#include <sys/pte.h>
#include <sys/mmu.h>
#include <sys/saio.h>
#include <sys/comvec.h>

char *nextrawvirt;
char *nextdmaaddr;
/*
 * Valid, supervisor-only, memory page's map entry.
 * (To be copied to a map entry and then modified.)
 */
struct pte nextmainmap =
	{1, KW, 0, OBMEM, 0, 0, 0, 0};

extern void bzero(), exit(), setpgmap();

char *
resalloc(enum RESOURCES type, unsigned bytes)
{
	register char *addr;	/* Allocated address */
	register char *raddr;	/* Running addr in loop */

	/* Initialize if needed. */
	if (nextrawvirt == 0) {
		/*
		 * The booter loads itself at 2 Meg so we add an extra
		 * Meg to get to a place to allocate virtual addresses
		 * and still have pmegs.  This assumes that the minimum
		 * memory size for "modern" Suns is 4 Meg.
		 * These are all magic numbers for the sun4 architecture.
		 */
		nextrawvirt = (char *)0x300000;
		nextdmaaddr = (char *)DVMABASE;
		nextmainmap.pg_pfnum = 
				btop(*romp->sunmon.v_memoryavail) - 1;
	}
	if (bytes == 0)
		return (char *)0;

	bytes = (bytes + (PAGESIZE - 1)) & ~(PAGESIZE - 1);

	switch (type) {
	case RES_RAWVIRT:
		addr = nextrawvirt;
		nextrawvirt += bytes;
		return addr;
	case RES_MAINMEM:
		addr = nextrawvirt;
		nextrawvirt += bytes;
		break;
	case RES_DMAMEM:
		addr = nextdmaaddr;
		nextdmaaddr += bytes;
		break;
	default:
		exit(0, 0);
	}

	/*
	 * Now map in main memory.
	 * Note that this loop goes backwards!!
	 */
	for (raddr = addr;
	     bytes != 0;
	     raddr += PAGESIZE, bytes -= PAGESIZE,
	      nextmainmap.pg_pfnum -= 1) {
		setpgmap(raddr, *(int *)&nextmainmap);
		bzero((caddr_t)raddr, PAGESIZE);
	} 

	return addr;
}

struct pte devmaps[] = {
/* MAINMEM */
	{1, KW, 0, OBMEM,   0, 0, 0, 0},		
/* OBIO */
	{1, KW, 0, OBIO,    0, 0, 0, 0},			
/* MBMEM */
	{1, KW, 0, VME_D16, 0, 0, 0, btop(0xFF000000) },		
/* MBIO */
	{1, KW, 0, VME_D16, 0, 0, 0, btop(0xFFFF0000) },		
/* VME16A16D */
	{1, KW, 0, VME_D16, 0, 0, 0, btop(0xFFFF0000) },		
/* VME16A32D */
	{1, KW, 0, VME_D32, 0, 0, 0, btop(0xFFFF0000) },		
/* VME24A16D */
	{1, KW, 0, VME_D16, 0, 0, 0, btop(0xFF000000) },		
/* VME24A32D */
	{1, KW, 0, VME_D32, 0, 0, 0, btop(0xFF000000) },		
/* VME32A16D */
	{1, KW, 0, VME_D16, 0, 0, 0, btop(0x00000000) },		
/* VME32A32D */
	{1, KW, 0, VME_D32, 0, 0, 0, btop(0x00000000) },		
};


/*
 * devalloc() allocates virtual memory and maps it to a device
 * at a specific physical address.
 *
 * It returns the virtual address of that physical device.
 */
char *
devalloc(enum MAPTYPES devtype,
	char *physaddr,
	unsigned bytes)
{
	char	       *addr;
	register char  *raddr;
	register unsigned pages;
	struct pte	mapper;

	if (!bytes)
		return (char *)0;

	pages = bytes + ((unsigned)(physaddr) & (PAGESIZE-1));
	addr = resalloc(RES_RAWVIRT, pages);
	if (!addr)
		return (char *)0;

	mapper = devmaps[(int)devtype];		/* Set it up first */
	mapper.pg_pfnum += btop(physaddr);

	raddr = addr;
	while (pages != 0) {
		setpgmap(raddr, *(int *)&mapper);
		raddr += PAGESIZE;
		pages -= MIN(PAGESIZE, pages);
		mapper.pg_pfnum += 1;
	} 

	return (addr + ((int)(physaddr) & (PAGESIZE-1)));
}
