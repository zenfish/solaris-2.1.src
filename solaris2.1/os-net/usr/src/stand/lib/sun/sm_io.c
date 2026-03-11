/*
 * Copyright (c) 1985-1991, by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)sm_io.c	1.4	92/05/04 SMI"

/*
 * Device interface code for standalone I/O system.
 *
 * Most simply indirect thru the table to call the "right" routine.
 */

#include <sys/machparam.h>
#include <sys/saio.h>
#include <sys/pte.h>
#include <sys/mmu.h>
#include <sys/promcommon.h>
#include <sys/bootconf.h>

#define	MIN(a, b)	((a < b) ? a : b)
#define	roundup(x, y)   ((((x)+((y)-1))/(y))*(y))

#ifdef ALLOC_DEBUG
static int debug = 1;
#else
static int debug = 0;
#endif

#define	dprintf		if (debug) printf


extern caddr_t	resalloc(enum RESOURCES type, unsigned bytes,
			caddr_t virthint, int align);
extern int devread(struct saioreq *s);
extern int devopen(struct saioreq *s);
extern int devclose(struct saioreq *s);
extern caddr_t devalloc(enum MAPTYPES devtype, char *physaddr,
	unsigned bytes);
extern void map_pages(caddr_t v, u_int sz);

extern int pagesize;

static struct pte devmaps[] = {
/* MAINMEM */
	{1, KW, 0, OBMEM,   0, 0, 0, 0},
/* OBIO */
	{1, KW, 1, OBIO,    0, 0, 0, 0},
/* MBMEM */
	{1, KW, 1, VME_D16, 0, 0, 0, btop(0xFF000000) },
/* MBIO */
	{1, KW, 1, VME_D16, 0, 0, 0, btop(0xFFFF0000) },
/* VME16A16D */
	{1, KW, 1, VME_D16, 0, 0, 0, btop(0xFFFF0000) },
/* VME16A32D */
	{1, KW, 1, VME_D32, 0, 0, 0, btop(0xFFFF0000) },
/* VME24A16D */
	{1, KW, 1, VME_D16, 0, 0, 0, btop(0xFF000000) },
/* VME24A32D */
	{1, KW, 1, VME_D32, 0, 0, 0, btop(0xFF000000) },
/* VME32A16D */
	{1, KW, 1, VME_D16, 0, 0, 0, btop(0x00000000) },
/* VME32A32D */
	{1, KW, 1, VME_D32, 0, 0, 0, btop(0x00000000) },
};

/*
 * See comment below for special treatment of ie() systems.
 */
#define IE_CHIP_VA	0xFFFFE000

int
devread(struct saioreq *sip)
{
	return ((*sip->si_boottab->b_strategy)(sip, READ));
}

int
devopen(struct saioreq *sip)
{
	register struct devinfo *dp;
	register caddr_t a;
	static caddr_t dmap = (caddr_t)DVMABASE;

	sip->si_devaddr = sip->si_devdata = sip->si_dmaaddr = (char *)0;
	dp = sip->si_boottab->b_devinfo;
	dprintf("devinfo = %x\n", dp);
	if (dp) {
		/* Map controller number into controller address */
		if (sip->si_ctlr < dp->d_stdcount) {
			sip->si_ctlr = (int)((dp->d_stdaddrs)[sip->si_ctlr]);
		}
		/* Map in device itself */
		if (dp->d_devbytes) {
			dprintf("devalloc: args = %x, %x, %x\n",
			dp->d_devtype, sip->si_ctlr, dp->d_devbytes);
			a = devalloc(dp->d_devtype, (char *)sip->si_ctlr,
				dp->d_devbytes);
			if (!a)
				return (-1);
			sip->si_devaddr = a;
		}
		if (dp->d_dmabytes) {
		/* Just do it all here */
			sip->si_dmaaddr = dmap;
			map_pages(dmap, dp->d_dmabytes);
			dprintf("dmap = %x, size = %x\n", dmap, dp->d_dmabytes);
			dmap += dp->d_dmabytes;

			
			if (dmap >= (caddr_t)(DVMABASE + DVMASIZE))
				return (-1);
		}

		/*
		 * Next, map in the last VM page for the ie device.
		 * The IE device accesses 0xFFFFFFF4 (for some long
		 * lost reason.
		 */
		if (sip->si_boottab->b_dev[0] == 'i' &&
		    sip->si_boottab->b_dev[1] == 'e') {
			long pme;
			a = resalloc(RES_BOOTSCRATCH,1, 0, BO_NO_ALIGN);
			pme = getpgmap(a);
			setpgmap(IE_CHIP_VA, pme);
		}

		if (dp->d_localbytes) {
			a = resalloc(RES_BOOTSCRATCH, dp->d_localbytes,
					0, BO_NO_ALIGN);
			if (!a)
				return (-1);
			dprintf("resalloc: args = %x, %x, returning %x\n",
				RES_BOOTSCRATCH, dp->d_localbytes, a);
			sip->si_devdata = a;
		}
	}

	return ((sip->si_boottab->b_open)(sip));
}


devclose(struct saioreq *sip)
{
	return ((sip->si_boottab->b_close)(sip));
}


caddr_t
devalloc(enum MAPTYPES devtype, char *physaddr, unsigned bytes)
{
	caddr_t		addr;
	u_long		offset;
	register caddr_t  raddr;
	register unsigned pages;
	struct pte	mapper;

	if (!bytes)
		return ((caddr_t)0);

	offset = (u_int)physaddr & (pagesize-1);
	pages = bytes + offset;
	dprintf("pages = %x pgsize = %x\n", pages, pagesize);

	addr = resalloc(RES_BOOTSCRATCH, pages, 0, BO_NO_ALIGN);
	dprintf("addr = %x\n", addr);
	if (!addr)
		return ((caddr_t)0);

	mapper = devmaps[(int)devtype];		/* Set it up first */

	dprintf("physaddr = %x, btop() = %x, pfnum = %x\n",
		physaddr,  btop(physaddr), mapper.pg_pfnum);
	mapper.pg_pfnum += btop(physaddr);

	dprintf("pfnum = %x, mapper = %x, devtype = %x\n",
			mapper.pg_pfnum, *(int *)&mapper, devtype);
	raddr = addr;
	while (pages != 0) {
		dprintf("mapping %x with pte = %x\n", raddr, *(int *)&mapper);
		setpgmap(raddr, *(int *)&mapper);
		raddr += pagesize;
		pages -= MIN(pagesize, pages);
		mapper.pg_pfnum += 1;
	}

	return (addr + ((int)(physaddr) & (pagesize-1)));
}

void
map_pages(caddr_t vaddr, u_int bytes)
{
	static struct pte nextmainmap = {1, KW, 1, OBMEM, 0, 0, 0, 0};
	caddr_t raddr;
	caddr_t v;
	short dma_seg = 0x60;
	static char init = 0;

	if (!bytes) return;

	if (!init) {
		for (v = (caddr_t)DVMABASE; v-1 < (caddr_t)-1; v += PMGRPSIZE)
			setsegmap(v, dma_seg++);
		init++;
	}

	bytes = roundup(bytes, pagesize);

	/* init our pfnum */
	if (nextmainmap.pg_pfnum == 0) {
		nextmainmap.pg_pfnum = btop(SUNMON_MEMORYAVAIL) - 15;
		dprintf("sm_memavail = %x, pg_pfnum = %x\n",
			SUNMON_MEMORYAVAIL, nextmainmap.pg_pfnum);
	}
	dprintf("vaddr = %x, sz = %x\n", vaddr, bytes);

	for (raddr = vaddr; bytes != 0;
		raddr += pagesize, bytes -= pagesize,
		nextmainmap.pg_pfnum -= 1)  {

			dprintf("raddr = %x, pme= %x\n", raddr,
						*(int *)&nextmainmap);
			setpgmap(raddr, *(int *)&nextmainmap);
	}

	bzero(vaddr, bytes);
	return;
}
