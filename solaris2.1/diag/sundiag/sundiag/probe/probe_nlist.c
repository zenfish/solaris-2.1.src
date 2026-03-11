#ifndef lint
static  char sccsid[] = "@(#)probe_nlist.c 1.105 92/10/16 Copyright Sun Micro";
#endif

#include "probe.h"
#include "../../lib/include/probe_sundiag.h"
#include "sdrtns.h"
#include "../../lib/include/libonline.h"
#ifdef SVR4
#include <sys/modctl.h>
#include <sys/mkdev.h>
#endif SVR4
#include "openprom.h"

#define NL_PHYSMEM      0
#define NL_ROMP         1
#define NL_PHYSMEMORY   2
#define NL_ANONINFO     3
#define NL_MBDINIT      4
#define NL_SCSINTYPE    5
#define NL_SCSIUNITSUBR 6
#define FPUEXISTS       7
#define NL_TOPDEVINFO   8
#define NL_LAST         9

#ifdef SVR4
#define DEVFS_DISK      10
#define DEVFS_TAPE      20
#define DEVFS_ISDN      30
#define DEVFS_SOUND     40

#define OBPDIR          "/devices"
#define MODULEDIR       "/kernel/drv/"
#define USRMODULEDIR    "/usr/kernel/drv/"

#define RAWDISKDIR      "/dev/rdsk"
#define RAWTAPEDIR      "/dev/rmt"
#define ISDNDIR         "/dev/isdn"
#define SOUNDDIR        "/dev/sound"
 
#define DRV_ALIASES     "/etc/driver_aliases"
#define CACHESIZE 	10
static char * get_devfsnmpath();
static char * get_logical();
static char * get_special_logical();
static char * bcpy();
static char * get_alias();
static int getnexttoken();
static const char * local_addr();
static int km_fd = -1;		/* fd of /dev/kmem */
static int hitcnt = 0;
static int misscnt = 0;
#endif SVR4

struct nlist nl[] = {
#ifdef SVR4
        { "physmem", 0, 0, 0, 0, 0 },
        { "romp", 0, 0, 0, 0, 0 },
        { "physmemory", 0, 0, 0, 0, 0 },
        { "anoninfo", 0, 0, 0, 0, 0 },
        { "mbdinit", 0, 0, 0, 0, 0 },
        { "scsi_ntype", 0, 0, 0, 0, 0 },
        { "scsi_unit_subr", 0, 0, 0, 0, 0 },
        { "fpu_exists", 0, 0, 0, 0, 0 },
        { "top_devinfo",0, 0, 0, 0, 0 },
        { "" },
#else SVR4
        { "_physmem", 0, 0, 0, 0 },
        { "_romp", 0, 0, 0, 0 },
        { "_physmemory", 0, 0, 0, 0 },
        { "_anoninfo", 0, 0, 0, 0 },
        { "_mbdinit", 0, 0, 0, 0 },
        { "_scsi_ntype", 0, 0, 0, 0 },
        { "_scsi_unit_subr", 0, 0, 0, 0 },
        { "_fpu_exists", 0, 0, 0, 0 },
        { "_top_devinfo",0, 0, 0, 0 },
        { "" },
#endif SVR4
};
 
struct sunromvec  *sunrom, romvec;
struct memlist    **pm, *pmlist, pmem;
extern int devno;
extern struct found_dev found[MAXDEVS];

int    numdev=0;
struct mb_devinfo mbdinfo[MAXDEVS*3];
extern kvm_t *kvm_open();
extern char *malloc();
extern char *calloc();
extern long lseek();
extern void save_mem(), save_dev();
void get_c_devices();

#ifdef SVR4
static	void load_drivers();		/* forward declaration */
static	int load_drv();			/* forward declaration */
static	void get_dev_files();		/* forward declaration */
#endif SVR4

#define MAX_SCSI_DEV_NAME_LENGTH 3
 
struct mb_device *mbdinit;
static struct mb_driver *scdriver;
static int scsi_ntype;
static struct scsi_unit_subr *scsi_unit_subr=(struct scsi_unit_subr *)0;
static char *get_cpuname();
static int get_physmem(), get_vmem();
#ifdef SVR4
static int ctok();
#endif SVR4
static int cpu_type;
static int openboot_prom=FALSE, nlvar=0;

#ifdef SVR4
static int get_fpu();
static long _fsr_temp;
#else SVR4
static long	fsr_temp;
static void get_scsi_names(), get_devices();
static void get_drivers();
#endif SVR4

/*********************************************************************
        This sun_probe routines can probe any device as specified by
        user, and return TRUE/FALSE to indicate device availability.
        This routine also provide for some information about the
        probed device, and error message if failed.
*********************************************************************/
int
sun_probe(dev_name, f_dev, makedevs)
char *dev_name;                 /* device to probe */
struct f_devs *f_dev;
int  makedevs;
{
    char *vmunix, *getenv();
    char *cpuname;
    int physmem, vmem;
    int fpu;
    kvm_t *mem;
    char error_msg[BUFSIZ];
 
    func_name = "sun_probe";
    TRACE_IN
    check_superuser();
 
    vmunix = getenv("KERNELNAME");
    if ((mem = kvm_open(vmunix, NULL, NULL, O_RDONLY, NULL)) == NULL) {
        send_message(1, FATAL, "kvm_open: %s, kvm_open failed", errmsg(errno)); 
    }  
#ifdef SVR4
    if ((km_fd = open("/dev/kmem", O_RDONLY)) < 0) {
	perror("open");
	exit(1);
    }
#endif SVR4
    if (kvm_nlist(mem, nl) == -1) {
        send_message(1, FATAL,"kvm_nlist: %s, kvm_nlist failed", errmsg(errno));
    }  

#ifndef SVR4
    if (sun_arch() != ARCH4)
      openboot_prom = TRUE;
#else SVR4
      openboot_prom = FALSE;
#endif SVR4

#ifdef SVR4
	load_drivers(mem);
	/* Create devinfo nodes dynamically before walk_devs() */
	get_c_devices(mem);
	get_dev_files();
	cpuname = get_cpuname(mem);
	if (strncmp(cpuname, "SUNW,", 5) == 0)
		cpuname += 5;
	physmem = get_physmem(mem);
	vmem = get_vmem(mem);
	fpu = get_fpu(mem);
#else SVR4
    if (!check_nlist()) {
        send_message(1, FATAL, "no namelist");
    }  
	cpuname = get_cpuname(mem);
	physmem = get_physmem(mem);
	vmem = get_vmem(mem);
	if (sun_arch() != ARCH4)
	  get_c_devices(mem);
	else {
	  get_scsi_names(mem);
	  get_devices(mem);
	  get_drivers(mem);
	}
	fpu = get_fpu(mem);
#endif SVR4
 
    (void)kvm_close(mem);
 
/* end of probe */
 
    f_dev->cputype = cpu_type;
    f_dev->cpuname = cpuname;
    save_mem(MEM, physmem);
    save_mem(KMEM, vmem);
    if (fpu) save_dev(FPUU, 0, fpu);
 
#ifndef SVR4
    check_dev_files(makedevs, dev_name);
#endif SVR4
    f_dev->num = devno;
    f_dev->found_dev = &found[0];
    TRACE_OUT
    return (devno);
}                   
 
 
#ifndef SVR4
static int
check_nlist(error_msg)
char *error_msg;
{                
  unsigned arch_code;

    func_name = "check_nlist";
    TRACE_IN
    arch_code = sun_arch();
    if(arch_code == ARCH4) {
        if (nl[NL_MBDINIT].n_type == 0 ) {
		TRACE_OUT
                return(0); /* FATAL */
        }
    }
    TRACE_OUT
    return(1);
}
#endif SVR4

/*
 * from autoconf.c:
 * We set the cpu type and associated variables.  Should there get to
 * be too many variables, they should be collected together in a
 * structure and indexed by cpu type.
 */
static char *
get_cpuname(mem)
kvm_t    *mem;
{
    static char *cpuname;

#ifdef SVR4
    struct mb_devinfo *mdc;
    mdc = mbdinfo;
#endif SVR4

    func_name = "get_cpuname";
    TRACE_IN
    if ((cpuname = malloc(MAXNAMLEN)) == NULL) {
        send_message(1, FATAL, "malloc cpuname: %s", errmsg(errno)); 
    }

    (void) strcpy(cpuname, "Unknown machine type");   /* default CPU type */

#ifndef SVR4
    switch (cpu_type = sun_cpu()) {
    case CPU_SUN4_890:
	(void) strcpy(cpuname, "Sun-4/890");
	break;
    case CPU_SUN4_460:
        (void) strcpy(cpuname, "Sun-4/470, 4/490");
        break;
    case CPU_SUN4_330:
        (void) strcpy(cpuname, "Sun-4/330, 4/370, 4/390");
        break;
    case CPU_SUN4_260:
        (void) strcpy(cpuname, "Sun-4/260, 4/280");
        break;
    case CPU_SUN4_110:
        (void) strcpy(cpuname, "Sun-4/110");
        break;
    case CPU_SUN4C_60:
	(void) strcpy(cpuname, "SPARCstation 1");
	break;
    case CPU_SUN4C_40:
	(void) strcpy(cpuname, "Sun-4/40");
	break;
    case CPU_SUN4C_65:
	(void) strcpy(cpuname, "SPARCstation 1+");
	break;
    case CPU_SUN4C_20:
	(void) strcpy(cpuname, "Sun-4/20");
	break;
    case CPU_SUN4C_75:
	(void) strcpy(cpuname, "Sun-4/75");
	break;
    case CPU_SUN4C_25:
	(void) strcpy(cpuname, "Sun-4/25");
	break;
    case CPU_SUN4C_50:
	(void) strcpy(cpuname, "Sun-4/50");
	break;
    case GALAXY:
        (void) strcpy(cpuname, "Sun-600MP");
        break;
    case C2:
	(void) strcpy(cpuname, "SPARCstation 10");
	break;
    case SUNERGY:
	(void) strcpy(cpuname, "Sun-4/30");
	break;
    default:
	switch (sun_arch())
	{
	  case ARCH4:
	    (void)strcpy(cpuname, "Sun-4, unknown type");
	    break;
	  case ARCH4M:
	    (void)strcpy(cpuname, "Sun-4m, unknown type");
	    break;
	  default:
            (void)strcpy(cpuname, "Sun-4c, unknown type");
	}
    } 
#else SVR4
    strcpy(cpuname, mdc->info.devi_name);
    cpu_type = sun_cpu();		/* in libonlines.a */
#endif SVR4

    send_message (0, VERBOSE, "cpuname = %s", cpuname);

    TRACE_OUT
    return(cpuname);
}

/*
 * from machdep.c:
 * memory size in pages, patch if you want less
 * If physmem is patched to be non-zero, use it instead of
 * the monitor value unless physmem is larger than the total
 * amount of memory on hand.
 * Adjust physmem down for the pages stolen by the monitor.
 * Comment: how can a user find out how many pages the monitor has?
 */
static int
get_physmem(mem)
kvm_t	*mem;
{
    int physmem = 0;

    func_name = "get_physmem";
    TRACE_IN
    nlvar = openboot_prom ? NL_ROMP : NL_PHYSMEM;
    if (openboot_prom) {
      if (kvm_read(mem, (u_long)nl[nlvar].n_value, (char *)&sunrom,
        sizeof(struct sunromvec *)) != sizeof(struct sunromvec *))
        send_message(1, FATAL, "sunromvec Failed: %s", errmsg(errno));
 
      if (kvm_read(mem, (u_long)sunrom, (char *)&romvec,
        sizeof(struct sunromvec)) != sizeof(struct sunromvec)) {
        send_message(1, FATAL, "romvec Failed: %s", errmsg(errno));
      }  
 
      if (romvec.v_romvec_version > 0) /* Calvin uses OpenBootProm V2.0 */
      {
        kvm_read(mem, (u_long)nl[NL_PHYSMEMORY].n_value, (char *)&pmlist,
          sizeof(struct memlist *));
      }
      else {
        pm = romvec.v_physmemory;
        kvm_read(mem, (u_long)pm, (char *)&pmlist, sizeof(struct memlist *));
      }  
 
      while (pmlist) {
        kvm_read(mem,(u_long)pmlist,(char *)&pmem, sizeof(struct memlist));
        physmem += pmem.size;
        pmlist = pmem.next;
      }
      physmem = physmem / 1024; /* size in KB */
      send_message (0, VERBOSE, "physmem = %dK", physmem);
 
    }
    else {
      kvm_read(mem, nl[NL_PHYSMEM].n_value, (char *)&physmem, sizeof(physmem));
      physmem = (getpagesize() * physmem) / 1024; /* size in KB */
      send_message (0, VERBOSE, "physmem = %dK", physmem);
    }
    TRACE_OUT
    return(physmem);
}

#ifdef SVR4
/*
 * Implement:
 * 	#define ctok(x) ((ctob(x))>>10)
 * in a machine independent way.  (Both assume a click > 1k)
 */
static int
ctok(clicks)
int	clicks;
{
    static int factor = -1;
    func_name = "ctok";
    TRACE_IN
    if (factor == -1)
      factor = sysconf(_SC_PAGESIZE) >> 10;
    return (clicks*factor);
}
#endif SVR4

static int
get_vmem(mem)
kvm_t	*mem;
{
    struct anoninfo ai;
    int vmem;

    func_name = "get_vmem";
    TRACE_IN
#ifdef SVR4
    if (swapctl(SC_AINFO, &ai) == -1) {
        send_message(1, FATAL, "swapctl Failed: %s", errmsg(errno));
    }
    vmem = ctok(ai.ani_max);

#else SVR4
    kvm_read(mem, nl[NL_ANONINFO].n_value, (char *)&ai,sizeof(struct anoninfo));
    vmem = (ai.ani_max*getpagesize()) >> 10;	/* in the unit of K bytes */
#endif SVR4
    send_message (0, VERBOSE, "vmem = %dK", vmem);
    TRACE_OUT
    return(vmem);
}

#ifndef SVR4
/*
 * from mark opperman's probe program:
 */
static void
get_scsi_names(mem)
kvm_t	*mem;
{
    char *devname;
    int i;

    func_name = "get_scsi_names";
    TRACE_IN
    if (nl[NL_SCSINTYPE].n_value) {
        kvm_read(mem, nl[NL_SCSINTYPE].n_value, (char *)&scsi_ntype, 
	    sizeof(scsi_ntype));
        scsi_unit_subr = (struct scsi_unit_subr *) 
	    calloc((unsigned) scsi_ntype, 
	    (unsigned) sizeof(struct scsi_unit_subr));
        if (scsi_unit_subr == NULL) {
            send_message(1, FATAL,"calloc scsi_unit_subr table: %s", 
		errmsg(errno)); 
        }
        kvm_read(mem, nl[NL_SCSIUNITSUBR].n_value, (char *)scsi_unit_subr,
            (u_int) (scsi_ntype * sizeof(struct scsi_unit_subr)));
	send_message (0, DEBUG, "scsi_ntype = %d", scsi_ntype);
        for (i=0; i < scsi_ntype; i++) {
            devname = malloc((unsigned)MAX_SCSI_DEV_NAME_LENGTH);
            if (devname == NULL) {
                send_message(1, FATAL, "malloc devname: %s", errmsg(errno)); 
	    }
            kvm_read(mem, (u_long) scsi_unit_subr[i].ss_devname, devname,
                MAX_SCSI_DEV_NAME_LENGTH);
            scsi_unit_subr[i].ss_devname = devname;
	    send_message (0, DEBUG, "scsi_unit_subr[%d].ss_devname = %s",
			i, devname);
        }
    }    
    TRACE_OUT
}

/*
 * from mark opperman's probe and Guy Harris's devs programs:
 */
static void
get_devices(mem)
kvm_t	*mem;
{
    struct mb_device mb_device;
    u_long dev_addr;
    int ndev;

    func_name = "get_devices";
    TRACE_IN
    for (dev_addr = nl[NL_MBDINIT].n_value, ndev=0; ;ndev++) {
        kvm_read(mem, dev_addr, (caddr_t) &mb_device, sizeof(struct mb_device));
        if (mb_device.md_driver == NULL)
            break;
        dev_addr += sizeof(struct mb_device);
    }
    mbdinit = (struct mb_device *) calloc((unsigned) ndev+1, 
	(unsigned) sizeof(struct mb_device));
    if (mbdinit == NULL) {
        send_message(1, FATAL, "calloc mbdinit table: %s", errmsg(errno)); 
    }
    kvm_read(mem, nl[NL_MBDINIT].n_value, (caddr_t) mbdinit,
        (u_int) (ndev * sizeof(struct mb_device)));
    mbdinit[ndev].md_driver = (struct mb_driver *) NULL;
    send_message (0, VERBOSE, "ndev = %d", ndev);
    TRACE_OUT
}
 
/*
 * from mark opperman's probe and Guy Harris's devs programs:
 */
static void
get_drivers(mem)
kvm_t	*mem;
{
    struct mb_device *md;
    struct mb_driver *mdr;
    u_long drv_addr;
    char name[16];
 
    func_name = "get_drivers";
    TRACE_IN
    for (md=mbdinit; md->md_driver != NULL; md++ ) {
        mdr = (struct mb_driver *) malloc((unsigned) sizeof(struct mb_driver));
	if (mdr == NULL) {
            send_message(1, FATAL, "malloc mdr: %s", errmsg(errno)); 
	}
        drv_addr = (unsigned long) md->md_driver;
        kvm_read(mem, drv_addr, (caddr_t) mdr, sizeof(struct mb_driver));
        md->md_driver = mdr;
        if (mdr->mdr_dname != NULL) {
            kvm_read(mem, (u_long) mdr->mdr_dname, (char *) name, sizeof(name));
            if (((strcmp(name, SD) == 0) || (strcmp(name, SF) == 0) ||
                (strcmp(name, ST) == 0) || (strcmp(name, CDROM) == 0))
		&& scsi_unit_subr)
                mdr->mdr_dname =
                    scsi_unit_subr[TYPE(md->md_flags)].ss_devname;
            else {
                mdr->mdr_dname = malloc((unsigned) strlen(name)+1);
		if (mdr->mdr_dname == NULL) {
            	    send_message(1,FATAL,"malloc mdr_dname: %s", errmsg(errno));
		}
                (void) strcpy(mdr->mdr_dname, name);
            }
        }
        if (mdr->mdr_cname != NULL) {
            kvm_read(mem, (u_long) mdr->mdr_cname, (char *) name, sizeof(name));
	    mdr->mdr_cname = malloc((unsigned) strlen(name)+1);
	    if (mdr->mdr_cname == NULL) {
            	send_message(1, FATAL, "malloc mdr_cname: %s", errmsg(errno));
	    }
            (void) strcpy(mdr->mdr_cname, name);
        }
    }
    TRACE_OUT
}
#endif SVR4
 
/*
 * from Locore.c: flag for fpu existence
 *
 * get_fpu() returns:	 0 if fpu does not exist.
 *			-1 if fpu is disabled.
 *			 1 if functioning fpu exists.
 *			 2 if functioning fpu2 exists.
 *		
 * Currently (4/89), the Sunray/Stingray use the Cypress IU; their fsr
 * identify the rev number of the fpc and not the type of fpu.  The Sunrise/
 * Cobra machines use either the fpu or fpu2, as identified in their fsr.
 */
static int
get_fpu(mem)
kvm_t	*mem;
{
    int			fpu_exists;
    int			fpu_type;	/* fpu or fpu2 */
    unsigned long	cputype;	/* Sunray/Stingray don't have fpu2 */
 
    func_name = "get_fpu";
    TRACE_IN
    kvm_read(mem, nl[FPUEXISTS].n_value, (char *)&fpu_exists,
						sizeof(fpu_exists));
    switch(fpu_exists) {
    case 1:
	cputype = sun_cpu();
	if ((cputype == CPU_SUN4_260) || (cputype == CPU_SUN4_110) ||
		(cputype == CPU_SUN4_890)) {
	    fpu_type = ((get_fsr() >> 17) & 0x3);  /* check for fpu or fpu2 */
	    if (fpu_type == FPU2_EXIST)
		fpu_exists = FPU2_EXIST;
	}
	break;
    case 0:
	break;
    case -1:
	send_message(0, INFO, "fpu disabled");
	break;
    }
    TRACE_OUT
    return(fpu_exists);
}

/*
 * get_fsr():  returns the contents of the fsr.
 */
get_fsr()
{
    asm("set	_fsr_temp, %l0"); /* set the address of the result holder */
    asm("st	%fsr, [%l0]");	  /* store the contents of FSR in fsr_temp */
#ifdef SVR4
    return(_fsr_temp);	  	  /* return the fsr to caller */
#else SVR4
    return(fsr_temp);	  	  /* return the fsr to caller */
#endif SVR4
}

/*
 * Function to get all other hardware devices exist on the system.
 * The dev_info structure in this routine is specific to Campus1 machine
 * only.
 */
void
get_c_devices(mem)
kvm_t	*mem;
{
	struct dev_info *top;

    	func_name = "get_c_devices";
	kvm_read(mem,nl[NL_TOPDEVINFO].n_value,(char *)&top,
					sizeof(struct dev_info *));
#ifdef SVR4
	numdev=0;
#endif SVR4
	if (top) walk_devs(top,0,mem);
}


/*
 * Function recursively gets all devices from the dev_info tree and
 * puts into the mbdinfo array.
 */
walk_devs(dp,parent,mem)
struct dev_info *dp, *parent;
kvm_t	*mem;
{

	func_name = "walk_devs";
	kvm_read(mem,(u_long)dp,(char *)&mbdinfo[numdev].info,
					sizeof(struct dev_info));
	mbdinfo[numdev].info.devi_parent = parent;
	dp = &mbdinfo[numdev].info;
	get_devname(mbdinfo[numdev].name,dp->devi_name,mem);
#ifdef SVR4
	if (dp->devi_addr)
		sprintf(mbdinfo[numdev].addr,"%s", local_addr(dp->devi_addr));
	dp->devi_addr = mbdinfo[numdev].addr;
#endif SVR4
	dp->devi_name = mbdinfo[numdev].name;
	numdev++;
	if (numdev >= MAXDEVS*3)			/* buffer overflown! */
	  send_message(1, FATAL, "mdbinfo[] overflown(> %d)!", numdev);
#ifdef SVR4
	if (dp->devi_child)			/* next child */
		walk_devs(dp->devi_child,dp,mem);
	if (dp->devi_sibling)			/* next sibling */
		walk_devs(dp->devi_sibling,parent,mem);
#else SVR4
        /* if xbox, find out whether xbox has some sbus cards in its slots */
        /* if anything in its slots, the default mode for xbtest is */
	/* "transparent". */
        if (strcmp(dp->devi_name, "SUNW,xbox") == 0 ) {
                if (dp->devi_slaves) {
                   mbdinfo[numdev-1].flag = 1;
                   send_message(0, DEBUG, "Xbox is not empty(slave).", 0);
                } else {
                   mbdinfo[numdev-1].flag = 0;
                   send_message(0, DEBUG, "Xbox is empty.", 0);
                }

        }
	if (dp->devi_slaves)			/* next slave */
		walk_devs(dp->devi_slaves,dp,mem);
	if (dp->devi_next)			/* next sibling */
		walk_devs(dp->devi_next,parent,mem);
#endif SVR4

}


/*
 * Function gets the device name and stores in string buf.
 */
get_devname(buf,dname,mem)
char *buf, *dname;
kvm_t	*mem;
{
	int k;

  	func_name = "get_devname";
	if (dname)
	{
		for (k = 0; k < NAMELEN; k++)
		{
			kvm_read(mem,(u_long)dname++,buf,1);
			if (!*buf) break;
			buf++;
		}
	}
	*buf = '\0';
}

/*
 * Walk the kernel devinfo tree and pick up
 * the device driver names and load them.
 * Caution: When adding new drivers, make
 * sure both this routine and get_dev_files()
 * are modified with the same driver name.
 */ 
#ifdef SVR4
static void load_drivers(mem)
kvm_t	*mem;
{
  int k;
  struct mb_devinfo *mdc;
  char	 *devicename;
  int stat=0;

    get_c_devices(mem); /* First pass, just to know the driver names */
    for (mdc = (struct mb_devinfo *)&mbdinfo[1], k = 0; k < numdev; k++, mdc++) {
	if ( mdc->info.devi_name != NULL ) {
	    devicename = mdc->info.devi_name;
	    if (strncmp(devicename, "SUNW,", 5) == 0)
	       devicename += 5;		/* skip the "SUNW," */

	    if (mdc->info.devi_addr && mdc->info.devi_ops == 0) {
		if (strcmp(devicename, SD) == 0 &&
                        check_logical("/dev/rdsk", devicename) == 0 );
		else if (strcmp(devicename, ID) == 0);
		else if (strcmp(devicename, XD) == 0);
		else if (strcmp(devicename, XY) == 0);
		else if (strcmp(devicename, ST) == 0 &&
                        check_logical("/dev/rmt", devicename) == 0 );
		else if (strcmp(devicename, XT) == 0);
		else if (strcmp(devicename, IE) == 0);
		else if (strcmp(devicename, LE) == 0);
		else if (strcmp(devicename, FDDI) == 0);
		else if (strcmp(devicename, FDDI_SBUS) == 0);
		else if (strcmp(devicename, HSI) == 0);
		else if (strcmp(devicename, FD) == 0);
		else if (strcmp(devicename, FDTWO) == 0);
		else if (strcmp(devicename, AUDIO) == 0);
		else if (strncmp(devicename, DBRI, 
					strlen(DBRI)) == 0);
                else if (strcmp(devicename, BWTWO) == 0);
		else if (strcmp(devicename, CGTWO) == 0);
		else if (strcmp(devicename, CGTHREE) == 0);
		else if (strncmp(devicename, CGFOUR, 
					strlen(CGFOUR)) == 0);
		else if (strcmp(devicename, CGSIX) == 0);
		else if (strncmp(devicename, CGEIGHT, 
					strlen(CGEIGHT)) == 0);
		else if (strcmp(devicename, CGTWELVE) == 0);
		else if (strcmp(devicename, GT) == 0);
		else if (strcmp(devicename, ZS) == 0);
		else if (strcmp(devicename, ZEBRA1) == 0);
		else if (strcmp(devicename, ZEBRA2) == 0);
		else if (strcmp(devicename, CBR) == 0);
		else
			continue;


		if ( (stat = load_drv(mdc->info.devi_name, MODULEDIR)) == -1 )
			stat = load_drv(mdc->info.devi_name, USRMODULEDIR);

		switch(stat) {
			case -1:
				send_message(0, INFO, "Load driver failed for %s device.", mdc->info.devi_name);
			break;
			case -2:
				if ( (strcmp(devicename, ST) != 0) && (strcmp(devicename, SD) != 0) )
                        		send_message(0, INFO, 
		"%s device not found.", mdc->info.devi_name);
			break;
		}

	   }
	}
    }
}

/*
 * Check if a logical
 * device is there
 */
 
check_logical(path, dn)
char *path;
char *dn;
{
        DIR *dirp;
        struct dirent *direntp;
        struct stat f_stat;
        char namebuf[256];

        dirp = opendir( path );
        while ( (direntp = readdir( dirp )) != NULL ) {
            if ( strcmp(direntp->d_name, ".") == 0 ||
                        strcmp(direntp->d_name, "..") == 0 )
                        continue;
         
            sprintf(namebuf, "%s/%s", path, direntp->d_name);
            if (lstat(namebuf, &f_stat) >= 0) {
                        (void)closedir( dirp );
                        return(0);      /* Device is/was present */
            }
        }
        (void)closedir( dirp );
        return (1);                     /* No device found */
}
 
/*
 * Load and attach the specified driver.
 */
static int load_drv(name, moduledir)
char *name;
char *moduledir;
{
	char buf[256];
	int stat=0;
	struct modconfig mc;

	/* Now that we have the module name, build the complete path */
	strcpy(buf, moduledir);

	strcpy(mc.drvname, get_alias(name));
	strcat(buf, mc.drvname);
	stat = modctl(MODLOAD, 0, buf);	/* Load the module */
	if (stat >= 0) { 	
		mc.major = -1;
		strcpy(mc.rootdir, OBPDIR);
		if (modctl(MODCONFIG, NULL, (caddr_t)&mc) < 0)
			return(-2);
	}
	else
		return(-1);	
	return(0);
}

/*
 * Get the major and minor numbers for
 * the specified device.
 */
int getmajmin(name,j,i, type)
char *name ;
int *j,*i,type ;
{
    int fd ;
    char tmpbuf[512];
    struct stat f_stat ;

    func_name = "getmajmin";
    TRACE_IN
    switch (type) {

        case DEVFS_DISK:        /* is this a DISK or CDROM device */

          sprintf(tmpbuf, "%s:c,raw", name);

          if (stat(tmpbuf,&f_stat) < 0) {
            strcat(tmpbuf, ",cd");      /* is this a CDROM? */
            if (stat(tmpbuf,&f_stat) < 0)
            {
              if ( errno != ENOENT )
              send_message(0, WARNING, "Cannot stat %s:%s\n",
                                name, errmsg(errno));
              TRACE_OUT
              return(-1);
            }
          }   
          break;
 
        case DEVFS_TAPE:        /* is this a TAPE? */
 
          sprintf(tmpbuf, "%s:m", name);
          if (stat(tmpbuf,&f_stat) < 0)
          {
            if ( errno != ENOENT )
            send_message(0, WARNING, "Cannot stat %s:%s\n",
                                      name, errmsg(errno));
            TRACE_OUT
            return(-1);
          } 
          break;

        case DEVFS_ISDN:        /* is this an ISDN device? */

          sprintf(tmpbuf, "%s:mgt,mgt", name);
          if (stat(tmpbuf,&f_stat) < 0)
          {
            if ( errno != ENOENT )
            send_message(0, WARNING, "Cannot stat %s:%s\n",
                                      name, errmsg(errno));
            TRACE_OUT
            return(-1);
          } 
          break;

        case DEVFS_SOUND:       /* is this an SOUND device? */

          sprintf(tmpbuf, "%s:sound,audio", name);
          if (stat(tmpbuf,&f_stat) < 0)
          {
            if ( errno != ENOENT )
            send_message(0, WARNING, "Cannot stat %s:%s\n",
                                      name, errmsg(errno));
            TRACE_OUT
            return(-1);
          }
          break;
 
        default :       /* logical name */
 
          if (stat(name,&f_stat) < 0)
          {
            if ( errno != ENOENT )
            send_message(0, WARNING, "Cannot stat %s:%s\n",
                                      name, errmsg(errno));
            TRACE_OUT
            return(-1);
          }
          break;
      }
 
      *j = major(f_stat.st_rdev);
      *i = minor(f_stat.st_rdev);
      TRACE_OUT
      return(0);
}

/*
 * Cycle through the mbdinfo structure building the device
 * OBP path names and find the matching logical name.
 * Caution: When adding new drivers, make
 * sure both this routine and load_drivers()
 * are modified with the same driver name.
 */ 
static void get_dev_files()
{
  int	 k, amt, cname, status;
  short  t_type;
  char	 *devicename;
  char   *l_devp, *l_dev='\0';
  int maj=0,min=0,processors_mask;
  struct mb_devinfo *mdc;

    processors_mask = get_processors_mask();
    if ((k=get_number_processors(processors_mask)) > 1)		/* MP's */
      save_dev(MP4, k, 0);

    for (mdc = (struct mb_devinfo *)&mbdinfo[1], k = 0; k < numdev; k++, mdc++)
    {
	if (mdc->info.devi_ops && (mdc->info.devi_name != NULL))
	{	 /* this is the same as alive */
		devicename = mdc->info.devi_name;
		if (strncmp(devicename, "SUNW,", 5) == 0)
		  devicename += 5;		/* skip the "SUNW," */
		if (strcmp(devicename, SD) == 0) {
		    if (getmajmin(get_devfsnmpath(mdc->info),&maj,&min, DEVFS_DISK) != 0)
			continue;
		    if ((l_dev = get_logical(maj, min, RAWDISKDIR)) != NULL) {
            	        if ((check_disk_dev(0, l_dev, mdc->info.devi_instance,
				&amt,&cname))
								== DISKOK)
			   if (cname == 1) 	/* CDROM controller type */
                        	save_disk_dev(CDROM, l_dev, mdc->info.devi_instance, amt, DISKOK,
				mdc->info.devi_parent->devi_name, 
				mdc->info.devi_parent->devi_instance, cname);
			   else
                        	save_disk_dev(SD, l_dev, mdc->info.devi_instance, amt, DISKOK,
				mdc->info.devi_parent->devi_name, 
				mdc->info.devi_parent->devi_instance, cname);
		    }
		    continue;
		}
		if (strcmp(devicename, ID) == 0) {
		    if (getmajmin(get_devfsnmpath(mdc->info),&maj,&min, DEVFS_DISK) != 0)
			continue;
		    if ((l_dev = get_logical(maj, min, RAWDISKDIR)) != NULL) {
            	        if ((check_disk_dev(0, l_dev, mdc->info.devi_instance,
				&amt,&cname))
								== DISKOK)
			   if (cname == 1) 	/* CDROM controller type */
                        	save_disk_dev(CDROM, l_dev, mdc->info.devi_instance, amt, DISKOK,
				mdc->info.devi_parent->devi_name, 
				mdc->info.devi_parent->devi_instance, cname);
			   else
                        	save_disk_dev(ID, l_dev, mdc->info.devi_instance, amt, DISKOK,
				mdc->info.devi_parent->devi_name, 
				mdc->info.devi_parent->devi_instance, cname);
		    }
		    continue;
		}

                if (strcmp(devicename, XD) == 0) {
                    if (getmajmin(get_devfsnmpath(mdc->info),&maj,&min, DEVFS_DISK) != 0)
			continue;
                    if ((l_dev = get_logical(maj, min, RAWDISKDIR)) != NULL) {
                        if ((check_disk_dev(0, l_dev, mdc->info.devi_instance,
                                  &amt,&cname))
                                                                  == DISKOK)
                           if (cname == 1)      /* CDROM controller type */
                                save_disk_dev(CDROM, l_dev, mdc->info.devi_instance, amt, DISKOK,
                                mdc->info.devi_parent->devi_name, 
                                mdc->info.devi_parent->devi_instance, cname);
                           else
                                save_disk_dev(XD, l_dev, mdc->info.devi_instance, amt, DISKOK,
                                mdc->info.devi_parent->devi_name, 
                                mdc->info.devi_parent->devi_instance, cname);
                    }
                    continue;
                }

                if (strcmp(devicename, XY) == 0) {
                    if (getmajmin(get_devfsnmpath(mdc->info),&maj,&min, DEVFS_DISK) != 0)
			continue;
                    if ((l_dev = get_logical(maj, min, RAWDISKDIR)) != NULL) {
                        if ((check_disk_dev(0, l_dev, mdc->info.devi_instance,
                                  &amt,&cname))
                                                                  == DISKOK)
                           if (cname == 1)      /* CDROM controller type */
                                save_disk_dev(CDROM, l_dev, mdc->info.devi_instance, amt, DISKOK,
                                mdc->info.devi_parent->devi_name, 
                                mdc->info.devi_parent->devi_instance, cname);
                           else
                                save_disk_dev(XY, l_dev, mdc->info.devi_instance, amt, DISKOK,
                                mdc->info.devi_parent->devi_name,
                                mdc->info.devi_parent->devi_instance, cname);
                    }
                    continue;
                }

		if (strcmp(devicename, ST) == 0) {
		    if (getmajmin(get_devfsnmpath(mdc->info),&maj,&min, DEVFS_TAPE) != 0)
			continue;
		    if ((l_dev=get_logical(maj, min, RAWTAPEDIR)) == NULL)
			continue;
		    mdc->info.devi_instance = atoi(l_dev);
            	    if ((status = check_st_dev(0, mdc->info.devi_instance, &t_type)))
                    		save_tape_dev(ST, mdc->info.devi_instance, status,
				mdc->info.devi_parent->devi_name,
				mdc->info.devi_parent->devi_instance, t_type);
		    continue;
		}

		/* check for XT device and build device structure */

                if (strcmp(devicename, XT) == 0) {
                    if (getmajmin(get_devfsnmpath(mdc->info),&maj,&min, DEVFS_TAPE) != 0)
			continue;
                    if ((l_dev=get_logical(maj, min, RAWTAPEDIR)) == NULL)
                        continue;
                    mdc->info.devi_instance = atoi(l_dev);
                    if ((status = check_st_dev(0, mdc->info.devi_instance, &t_type)))
                                save_tape_dev(XT, mdc->info.devi_instance, status,
                                mdc->info.devi_parent->devi_name,
                                mdc->info.devi_parent->devi_instance, t_type);
                    continue;
                }

		if (strcmp(devicename, IE) == 0) {
		    save_dev(IE, mdc->info.devi_instance, 0);
		    continue;
		}
		if (strcmp(devicename, LE) == 0) {
		    save_dev(LE, mdc->info.devi_instance, 0);
		    continue;
		}
		if (strcmp(devicename, FDDI) == 0) {
		    save_dev(FDDI, mdc->info.devi_instance, 0);
		    continue;
		}
		if (strcmp(devicename, FDDI_SBUS) == 0) {
		    save_dev(FDDI_SBUS, mdc->info.devi_instance, 0);
		    continue;
		}
		if (strcmp(devicename, HSI) == 0) {
		    save_dev(HSI, mdc->info.devi_instance, 0);
		    continue;
		}
		if (strcmp(devicename, FD) == 0) {
            	     if ((check_disk_dev(0, "diskette", mdc->info.devi_instance, &amt,&cname))
								== DISKOK)
                       	save_disk_dev(FD, "diskette", mdc->info.devi_instance, amt, DISKOK,
					"None", -1, cname);
		    continue;
		}
		if (strcmp(devicename, FDTWO) == 0) {
		      if ((check_disk_dev(0, "diskette", mdc->info.devi_instance, &amt,&cname))
                                                                == DISKOK)
			save_disk_dev(FD, "diskette", mdc->info.devi_instance,
amt, DISKOK,
                                        "None", -1, cname);
		    continue;
		}
		if (strcmp(devicename, AUDIO) == 0) {
		    if (getmajmin(get_devfsnmpath(mdc->info),&maj,&min, DEVFS_SOUND) != 0)
                        continue;
                    if ((l_dev=get_logical(maj, min, SOUNDDIR)) == NULL)
                        continue;
                    mdc->info.devi_instance = atoi(l_dev);
		    if (check_audio_dev(0, mdc->info.devi_instance, &t_type))
			save_dev(AUDIO, mdc->info.devi_instance, t_type);
		    continue;
		}
		if (strncmp(devicename, DBRI, strlen(DBRI)) == 0) {
		    if (getmajmin(get_devfsnmpath(mdc->info),&maj,&min, DEVFS_SOUND) != 0)
                        continue;
                    if ((l_dev=get_logical(maj, min, SOUNDDIR)) == NULL)
                        continue;
                    mdc->info.devi_instance = atoi(l_dev);
		    if (check_audbri_dev(0, mdc->info.devi_instance, &t_type))
			save_dev(DBRI, mdc->info.devi_instance, t_type);
		    if (getmajmin(get_devfsnmpath(mdc->info),&maj,&min, DEVFS_ISDN) != 0)
                        continue;
                    if ((l_dev=get_special_logical(maj, min, ISDNDIR)) == NULL)
                        continue;
                    mdc->info.devi_instance = atoi(l_dev);
		    save_dev(ISDN, mdc->info.devi_instance, 0);
		    continue;
		}
                if (strcmp(devicename, BWTWO) == 0) {
		    save_dev(BWTWO, mdc->info.devi_instance, 0);
		    continue;
		}
		if (strcmp(devicename, CGTWO) == 0) {
                    save_dev(CGTWO, mdc->info.devi_instance, 0);
                    continue;
                }
		if (strcmp(devicename, CGTHREE) == 0) {
		    save_dev(CGTHREE, mdc->info.devi_instance, 0);
		    continue;
		}
		if (strncmp(devicename, CGFOUR, 
				strlen(CGFOUR)) == 0) {
                    save_dev(CGFOUR, mdc->info.devi_instance, 0);
                    continue;
                }
		if (strcmp(devicename, CGSIX) == 0) {
		    save_dev(CGSIX, mdc->info.devi_instance, 0);
		    continue;
		}
		if (strncmp(devicename, CGEIGHT, 
				strlen(CGEIGHT)) == 0) {
		    save_dev(CGEIGHT, mdc->info.devi_instance, 0);
		    continue;
		}
		if (strcmp(devicename, CGTWELVE) == 0) {
		    save_dev(CGTWELVE, mdc->info.devi_instance, 0);
		    continue;
		}
		if (strcmp(devicename, GT) == 0) {
                    save_dev(GT, mdc->info.devi_instance, 0);
                    continue;
                }
		if (strcmp(devicename, ZS) == 0) {
		    save_dev(ZS, mdc->info.devi_instance, 0);
		    continue;
		}
		if (strcmp(devicename, ZEBRA1) == 0) {
		    save_dev(ZEBRA1, mdc->info.devi_instance, 0);
		    continue;
		}
		if (strcmp(devicename, ZEBRA2) == 0) {
		    save_dev(ZEBRA2, mdc->info.devi_instance, 0);
		    continue;
		}
		if (strcmp(devicename, CBR) == 0) {
                    save_dev(CBR, mdc->info.devi_instance, 0);
                    continue;
                }
	}
    }
}

/*
 * Working backwards from the current position
 * in the devinfo tree, build   the   complete
 * OBP pathname. Return the complete OBP path
 * name on success, NULL on failure.
 */ 
static char *
get_devfsnmpath(mdi)
struct dev_info *mdi;
{
	char *fp;
	static char fullpath[256];
	struct dev_info *tp;

    func_name = "get_devfsnmpath";
    TRACE_IN
	fp = &fullpath[256];
	for (*fp = '\0',tp = mdi; tp->devi_parent != NULL; tp = tp->devi_parent ) {
		if (tp->devi_addr == NULL)
			return(NULL);
		else if ( *tp->devi_addr != 0 ) {
			fp = bcpy(fp, tp->devi_addr);
			fp = bcpy(fp, "@");
		}
		if (tp->devi_name == NULL)
			return(NULL);
		else if ( *tp->devi_name != 0 ) {
			fp = bcpy(fp, tp->devi_name);
			fp = bcpy(fp, "/");
		}
	}
	fp = bcpy(fp, OBPDIR);
    TRACE_OUT
	return(fp);
}

/*
 * Copy the string 'from' to 'to'
 * backwards. Do not NULL terminate
 * the result. Returns the pointer
 * to 'to'.
 */
static char *
bcpy(to, from)
char *to, *from;
{
   register len = 0;
   func_name = "bcpy";
   TRACE_IN
   if(from) len = strlen(from);
   while(len--) {
     to--;
     *to = from[len];
   }
   TRACE_OUT
   return(to);
}

/*
 * From devfswalk.c in the libdevfs.a library used by devlinks, disks etc.
 *
 * local_addr -- mmap kmem address into local address space
 *
 * We don't know ahead of time how big a chunk we need to mmap since we are
 * typically passed a pointer to a string say, and we don't know the len
 * of the string.  So we have to mmap 2 pages so that if the string crosses
 * a page boundary we can access the whole string.  Note that currently we
 * don't unmap anything and in some cases we may map things more than once.
 * There is much less bookkeeping we have to do that way.  Since this is a
 * very transient application that won't get run very often I think we can
 * optimize for simplicity rather than completeness.
 *
 * Depends on /dev/kmem having been successfully opened on file descriptor
 * mem.
 */
static const char *
local_addr(caddr_t addr)
{
	caddr_t pa;
	int i;

	static int pagesize, pageoffset, pagemask;

	static struct {
	    caddr_t va;
	    caddr_t pa;
	} cache[CACHESIZE];		/* Initial primitive cache */

	static int cp;

	if (pagesize == 0) {
		pagesize = sysconf(_SC_PAGESIZE);
		pageoffset = pagesize - 1;
		pagemask = ~(pageoffset);
	}

	if (addr == NULL)
		return (NULL);

	/*
	 * check cache -- just last entry for now
	 */
	for (i=0; i<CACHESIZE; i++)
	    if (cache[i].va != NULL &&
		(caddr_t)((int)addr & pagemask) == cache[i].va) {
		hitcnt++;
		return (const caddr_t)(cache[i].pa + ((int)addr & pageoffset));
	}

	if ((pa = mmap(0, 2*pagesize, PROT_READ, MAP_SHARED, km_fd,
		       (int)(addr) & pagemask)) == (caddr_t)-1) {
	    if ((pa = mmap(0, pagesize, PROT_READ, MAP_SHARED, km_fd,
			   (int)(addr) & pagemask)) == (caddr_t)-1) {
		perror("mmap");
		exit(1);
	    }
	}

	cache[cp].va = (caddr_t)((int)addr & pagemask);
	cache[cp].pa = pa;
	cp = (cp + 1) % CACHESIZE;
	misscnt++;

	return (const caddr_t)(pa + ((int)addr & pageoffset));
}


/*
 * Convert integer to ascii string.
 */
char *
itoa(n, base)
long    n;                      /* abs k16 */
int     base;
{
        register char   *p;
        register int    minus;
        static char     buf[36];

        p = &buf[36];
        *--p = '\0';
        if (n < 0) {
                minus = 1;
                n = -n;
        }
        else
                minus = 0;
        if (n == 0)
                *--p = '0';
        else
                while (n > 0) {
                        *--p = "0123456789abcdef"[n % base];
                        n /= base;
                }
        if (minus)
                *--p = '-';
        return p;
}

/*
 * This is to handle special cases in getting
 * logical device names for certain devfs entries.
 * Look under the specified directory and try to find
 * the logical device name that matches the major
 * and minor device numbers.
 * Returns the found device string if successful
 * NULL on failure.
 */
static char *
get_special_logical(mj, mi, dname)
int mj, mi;
char *dname;
{
    int i;
    char *ldev, *anum, buf[126];
 
    func_name = "get_special_logical";
    TRACE_IN
    for ( i=0; i < 10; i++ ) {
        anum = itoa(i, 10);
        sprintf(buf, "%s/%s", dname, anum);
        if ( (ldev = get_logical(mj, mi, buf)) != NULL )
                return(anum);
    }
    TRACE_OUT
    return((char *)NULL);
}


/*
 * Look under the specified directory and try to find
 * the logical device name that matches the major
 * and minor device numbers.
 * Returns the found device string if successful
 * NULL on failure.
 */
static char *
get_logical(mj, mi, dname)
int mj, mi;
char *dname;
{
    DIR *dp;
    int maj=0,min=0;
    int rc;
    struct dirent *entp;
    struct stat sb;
    char *ldevp, ldev[258], *tmp1;
 
    func_name = "get_logical";
    TRACE_IN
    /*
     * Search a directory for special names
     */
    dp = opendir(dname);
 
    if (dp == NULL) {
        return((char *)0);
    }   
 
    while ((entp = readdir(dp)) != NULL) {
        if (strcmp(entp->d_name, ".") == 0 || strcmp(entp->d_name, "..") == 0)
            continue;

        sprintf(ldev, "%s/%s", dname, entp->d_name);
 
        if ((rc = lstat(ldev, &sb)) < 0) {
            send_message(0, WARNING,"Cannot stat %s\n", ldev);
            continue;
        }
	if (getmajmin(ldev,&maj,&min,0) != 0)
	  continue;
	if (maj != mj || min != mi)
	  continue;

	tmp1 = (char *)malloc(strlen(entp->d_name)+1);
	if (*entp->d_name == 'c')
	{
	  /* Assume this is of form cNtNdNsN */
	  /* No longer true for Dragon, it can be cNNtNdNsN (Hai) */
	  strncpy(tmp1, entp->d_name, strlen(entp->d_name)-2);
	  *(tmp1+strlen(entp->d_name)-2) = '\0';
	  /* strncpy does not null-terminate */
	}
	else
	  strcpy(tmp1, entp->d_name);

	closedir(dp);
	TRACE_OUT
	return(tmp1);
    }
    closedir(dp);
    TRACE_OUT
    return((char *)NULL);
}

static char *
get_alias(name)
char *name;
{
   FILE    *fp;
   char buf[256];
   char *lbuf; 
   char *driver;

	if (access (DRV_ALIASES, R_OK) == -1) {
            fp = (FILE *) 0;
	    return(name);
        }
        else
            fp = fopen (DRV_ALIASES, "r");
   	while ((lbuf = fgets (buf, 255, fp)) != (char *) 0)
	{                        
     	    if (getnexttoken(lbuf, &lbuf, &driver) == 0)
		if ( strncmp(name, lbuf, strlen(name)) == 0 )
		{
			if (fp != (FILE *) 0)
                		(void) fclose (fp);
			return(driver);
		}
        }
	if (fp != (FILE *) 0)
                (void) fclose (fp); 
	return(name);
}

/*
 * Tokens are separated by ' ', '\t', ':',
 *  '=', '&', '|', ';', '\n', or '\0'
 *
 * Returns 0 if token found, 1 otherwise.
 */
static int
getnexttoken(next, nextp, tokenpp)
        char *next;
        char **nextp;
        char **tokenpp;
{
        register char *cp;
        register char *cp1;
        char *tokenp;

        cp = next;
        while (*cp == ' ' || *cp == '\t')
                cp++;                   /* skip leading spaces */
        tokenp = cp;                    /* start of token */
        while (*cp != '\0' && *cp != '\n' && *cp != ' ' && *cp != '\t' &&
            *cp != ':' && *cp != '=' && *cp != '&' && *cp != '|' && *cp != ';')
                cp++;                   /* point to next character */
        /*
         * If terminating character is a space or tab, look ahead to 
         * see if there's another terminator that's not a space or tab.
         * (This code handles trailing spaces.)
         */
        if (*cp == ' ' || *cp == '\t') {
                cp1 = cp;
                while (*++cp1 == ' ' || *cp1 == '\t')
                        ;
                if (*cp1 == '=' || *cp1 == ':' || *cp1 == '&' || *cp1 == '|' ||
                    *cp1 == ';' || *cp1 == '\n' || *cp1 == '\0') {
                        *cp = NULL;     /* terminate token */
                        cp = cp1;
                }
        }
        *cp++ = '\0';                   /* terminate token, point to next */
        *nextp = cp;                    /* set pointer to next character */
        if (cp - tokenp - 1 == 0)
                return (1);
	*tokenpp = tokenp;
        return (0);
}

#endif SVR4
