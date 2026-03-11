/*
 * Copyright (c) 1991, by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)swapgeneric.c	5.75	92/08/06 SMI"

/*
 * Configure root, swap and dump devices.
 */

#include <sys/types.h>
#include <sys/param.h>
#include <sys/sysmacros.h>
#include <sys/signal.h>
#include <sys/cred.h>
#include <sys/proc.h>
#include <sys/user.h>
#include <sys/conf.h>
#include <sys/buf.h>
#include <sys/systm.h>
#include <sys/vm.h>
#include <sys/reboot.h>
#include <sys/file.h>
#include <sys/vfs.h>
#include <sys/vnode.h>
#include <sys/errno.h>
#include <sys/kmem.h>
#include <sys/uio.h>
#include <sys/open.h>
#include <sys/mount.h>
#include <sys/bootconf.h>
#include <sys/sysconf.h>
#include <sys/modctl.h>
#include <sys/autoconf.h>

#include <sys/mkdev.h>
#include <sys/dkio.h>
#include <sys/cmn_err.h>

#include <sys/conf.h>
#include <sys/ddi.h>
#include <sys/sunddi.h>
#include <sys/promif.h>
#include <sys/hwconf.h>

/*
 * Routines exported to the rest of the kernel
 */
extern int rootconf(void);
extern void swapconf(void);
extern void dumpinit(struct vnode *vp, char *name);
extern dev_t getrootdev(void);
extern dev_t getswapdev(char *name);
extern void getfsname(char *askfor, char *name);
extern int loadrootmodules(void);

/*
 * External references
 */
extern struct modctl *mod_find_by_filename(char *subdir, char *filename);
extern char *strcpy(char *, char *);
extern char *strrchr(char *, char);
extern struct vfssw *vfs_getvfsswbyname(char *);

extern struct vnode *rootvp;
extern dev_t rootdev;
extern int netboot;

extern char *get_impl_module(int first);
extern int strplumb_get_driver_list(int first, char **type, char **name);
extern struct bootops *bootops;

/*
 * XXX - Entry points (to be moved to a header)
 */
char *getlastfrompath(char *physdevpath);

/*
 * Local routines
 */
static struct vfssw *getfstype(char *, char *);
static int loadrootdrv_hierarchy(char *drvname);
static int getphysdev(char *askfor, char *passedname);

#define	DEBUG_SWAPGENERIC	1
#ifdef DEBUG_SWAPGENERIC
static int debug_sg = 0;
#define	DPRINTF(x)	if (debug_sg) printf x;
#else
#define	DPRINTF(x)	/* thin air */
#endif /* DEBUG_SWAPGENERIC */

extern struct mod_ops mod_miscops;

/*
 * Module linkage information for the kernel.
 */
static struct modlmisc modlmisc = {
	&mod_miscops, "root and swap configuration"
};

static struct modlinkage modlinkage = {
	MODREV_1, (void *)&modlmisc, NULL
};

static int
_init(void)
{
	return (mod_install(&modlinkage));
}

static int
_fini(void)
{
	return (mod_remove(&modlinkage));
}

static int
_info(struct modinfo *modinfop)
{
	return (mod_info(&modlinkage, modinfop));
}

/*
 * Configure root file system.
 */
int
rootconf(void)
{
	register int error;
	register struct vfssw *vsw;
	struct modctl   *modc_p;

	DPRINTF(("rootconf: rootfs.bo_type %s\n", rootfs.bo_fstype));

	/*
	 * Ick.  The first time we called vfs_getvfssw() that
	 * will have used LOCK_VFS() on the vfssw_lock mutex.
	 * However, by the time we get here, vfs_mountroot() will
	 * have init'ed the mutex, and hence the following assertion.
	 */
	ASSERT(!VFSSW_LOCKED());

	/*
	 * Run _init on the root filesystem (we already loaded it
	 * but we've been waiting until now to _init it) which will
	 * have the side-effect of running vsw_init() on this vfs.
	 */
	if (modload("fs", rootfs.bo_fstype) == -1) {
		RLOCK_VFSSW();
		cmn_err(CE_CONT, "Cannot initialize %s filesystem\n",
		    rootfs.bo_fstype);
		return (ENXIO);
	}
	RLOCK_VFSSW();
	vsw = vfs_getvfsswbyname(rootfs.bo_fstype);
	VFS_INIT(rootvfs, vsw->vsw_vfsops, (caddr_t)0);

	if (netboot)
		strplumb();

	/*
	 * ufs_mountroot() ends up calling getrootdev()
	 * (below) which actually triggers the _init, identify,
	 * probe and attach of the drivers that make up root device
	 * bush; these are also quietly waiting in memory.
	 */
	error = VFS_MOUNTROOT(rootvfs, ROOT_INIT);
	RUNLOCK_VFSSW();

	if (error)
		cmn_err(CE_CONT, "Cannot mount root on %s fstype %s\n",
		    rootfs.bo_name, rootfs.bo_fstype);
	else
		cmn_err(CE_CONT, "?root on %s fstype %s\n",
		    rootfs.bo_name, rootfs.bo_fstype);
	return (error);
}

/*
 * Configure swap space and related parameters.
 * Return a pointer to the vnode of the first swap object.
 */
void
swapconf(void)
{
#ifndef SAS
	register struct bootobj *swp;
	register int nblks;
	struct vattr vattr;
	struct vfs *vfsp;
	struct vfssw *vsw;
	int error;
#ifdef notyet
	extern u_int swapwarn;		/* from param.c	*/
#endif
	int is_a_device;
	minor_t dummy;

	swp = &swapfile;
	error = ENODEV;		/* in case we have no file system types */
	vfsp = NULL;
	/*
	 * No filesystem type specified, try to get default
	 *
	 * XXX	This test is a bit broken.  Not clear how to fix
	 * 	this, since the device namespace and the filesystem
	 *	namespace seem to overlap .. sigh.
	 */
	is_a_device = (ddi_pathname_to_dev_t(swp->bo_name) != NODEV);

	if (*(swp->bo_fstype) == '\0' || is_a_device) {
		if (*(swp->bo_fstype) == '\0' && !is_a_device)
			strcpy(swp->bo_fstype, "swapfs");
		if (vsw = getfstype("swap", swp->bo_fstype)) {
			(void) strcpy(swp->bo_fstype, vsw->vsw_name);
			vfsp = (struct vfs *)kmem_alloc(sizeof (*vfsp),
			    KM_NOSLEEP);
			VFS_INIT(vfsp, vsw->vsw_vfsops, 0);
			error = VFS_SWAPVP(vfsp, &swp->bo_vp,
			    swp->bo_name);
			RUNLOCK_VFSSW();
		} else {
			error = ENODEV;
		}
	} else if (!is_a_device && *swp->bo_name == '/') {
		/*
		 * file name begins with a slash, try to look it up
		 * as a pathname starting at the root.
		 */
		error = lookupname(swp->bo_name, UIO_SYSSPACE,
		    FOLLOW, NULLVPP, &swp->bo_vp);
		printf("swapconf: looked up %s, got error %d\n",
		    swp->bo_name, error);
		if (error == 0)
			(void) strcpy(swp->bo_fstype, rootfs.bo_fstype);
	}
	if (error || swp->bo_vp == NULL) {
		if (error == ENODEV) {
			printf("swap device '%s' : Not Present\n",
			    swp->bo_name);
		} else {
			printf("bad swap device '%s' error %d\n",
			    swp->bo_name, error);
		}
		if (swp->bo_vp) {
			VN_RELE(swp->bo_vp);
			swp->bo_vp = NULL;
		}
		if (vfsp)
			kmem_free((char *)vfsp, sizeof (*vfsp));
		if (error)
			return;
	} else {
		error = VOP_GETATTR(swp->bo_vp, &vattr, 0, kcred);
		if (error)
			printf("error %d getting size of swap\n", error);
		nblks = btodb(vattr.va_size);
		if (swp->bo_size == 0 || swp->bo_size > nblks)
			swp->bo_size = nblks;
		if (*swp->bo_fstype == '\0')
			(void) strcpy(swp->bo_fstype, vsw->vsw_name);
#ifdef VFSSTATS
		if (vfs_add(swp->bo_vp, vfsp, 0) == 0 &&
		    vfsp->vfs_stats == 0) {
			struct vfsstats *vs;

			vs = (struct vfsstats *)
			    kmem_zalloc(sizeof (struct vfsstats), KMEM_SLEEP);
			vs->vs_time = hrestime.tv_sec;
			vfsp->vfs_stats = (caddr_t)vs;
		}
#endif
		cmn_err(CE_CONT, "?swap on %s fstype %s size %dK\n",
		    swp->bo_name, swp->bo_fstype, dbtob(swp->bo_size) / 1024);
#ifdef notyet
		if (nblks < swapwarn)
			printf("WARNING: swap space probably too small\n");
#endif
		swp->bo_flags |= BO_VALID;
	}
#else /* SAS */
	/*
	 * XXX taken verbatim from 4.1--probably needs looking at
	 */
	register struct bootobj *swp;

	swp = &swapfile;
	if (strcmp(swp->bo_name, "sim0") != 0)
		panic("bad swap device");
	swp->bo_vp = bdevvp(makedev(1, 1));

	if (VOP_OPEN(&swp->bo_vp, FREAD+FWRITE, kcred))
		panic("cannot open swap device");
	swp->bo_size = SIMD_SSIZE;
	if (*swp->bo_fstype == '\0')
		(void) strcpy(swp->bo_fstype, "specfs");
	cmn_err(CE_CONT, "?swap on %s fstype %s size %dK\n", swp->bo_name,
	    swp->bo_fstype, dbtob(swp->bo_size) / 1024);
	swp->bo_flags |= BO_VALID;
#endif /* SAS */
}

/*
 * Initialize the dump vnode.
 */
void
dumpinit(struct vnode *vp, char *name)
{
	extern long dump_max;
	extern void dumphdr_init(void);
	register int nblks;
	struct vattr vattr;
	int error;
	extern struct dev_ops *mod_hold_dev_by_major(major_t);

	ASSERT(dumpvp == NULL);
	/*
	 * set up dump file
	 * XXX this should be done somewhere else
	 */
	if (dumpfile.bo_vp == NULL) {
		/*
		 * Dump to the end of swap file passed in (by the swap layer).
		 * zzz We need to honor what's in dumpfile if it's not null.
		 * non-null means use what's there.  This way we can
		 * change rootfs with /etc/system AND with tunetool.
		 */
		dumpfile.bo_vp = vp;
		strncpy(dumpfile.bo_name, name, BO_MAXOBJNAME);
	}
	dumpvp = dumpfile.bo_vp;
	if (error = VOP_GETATTR(dumpvp, &vattr, 0, kcred))
		return;
	nblks = btodb(vattr.va_size);
	if (dumpfile.bo_size == 0 || dumpfile.bo_size > nblks)
		dumpfile.bo_size = nblks;
	if ((vattr.va_type == VBLK) || (vattr.va_type == VCHR))
		(void) mod_hold_dev_by_major(getmajor(vattr.va_rdev));
	VN_HOLD(dumpvp);
	dumphdr_init();
	cmn_err(CE_CONT, "?dump on %s size %dK\n", dumpfile.bo_name,
	    (dump_max * PAGESIZE)/1024);
}

/*
 * Under the assumption that our root file system is on a
 * disk partition, get the dev_t of the partition in question.
 *
 * By now, boot has faithfully loaded all our modules into memory, and
 * we've taken over resource management.  Before we go any further, we
 * have to fire up the device drivers and stuff we need to mount the
 * root filesystem.  That's what we do here.  Fingers crossed.
 */
dev_t
getrootdev(void)
{
	dev_t	d;

	if ((d = ddi_pathname_to_dev_t(rootfs.bo_name)) == NODEV)
		cmn_err(CE_CONT, "Cannot assemble drivers for %s\n",
		    rootfs.bo_name);
	return (d);
}

/*
 * Under the assumption that we're swapping to a disk partition, get the
 * major/minor of the partition in question.
 */
dev_t
getswapdev(char *name)
{
	struct vnodeops *spec_getvnodeops(void);
	dev_t dev;
	static char cannot_assemble[] =
	    "Cannot assemble drivers for %s\n";

	if (*name == '\0') {
		/*
		 * No swap name specified, use root dev partition "b"
		 * if it is a block device, otherwise fail.
		 */
		if (rootvp->v_op == spec_getvnodeops() &&
		    (boothowto & RB_ASKNAME) == 0) {
			(void) strcpy(name, rootfs.bo_name);
			name[strlen(name) - 1] = 'b';
			if ((dev = ddi_pathname_to_dev_t(name)) == NODEV) {
				cmn_err(CE_CONT, cannot_assemble, name);
				return (NODEV);
			}
		} else {
retry:
			if (getphysdev("swap", name) != 0 ||
			    ((dev = ddi_pathname_to_dev_t(name)) == NODEV)) {
				cmn_err(CE_CONT, cannot_assemble, name);
				return (NODEV);
			}

			/*
			 * Check for swap on root device
			 */
			if (rootvp->v_op == spec_getvnodeops() &&
			    dev == rootvp->v_rdev) {
				char resp[128];

				printf("Swapping on root device, ok? ");
				gets(resp);
				if (*resp != 'y' && *resp != 'Y')
					goto retry;
			}
		}
	} else {
		if (getphysdev("swap", name) != 0 ||
		    ((dev = ddi_pathname_to_dev_t(name)) == NODEV)) {
			cmn_err(CE_CONT, cannot_assemble, name);
			return (NODEV);
		}
	}

	DPRINTF(("swapping on (%d, %d)\n", getmajor(dev), getminor(dev)));

	return (dev);
}


/*
 * If booted with ASKNAME, prompt on the console for a filesystem
 * name and return it.
 */
void
getfsname(char *askfor, char *name)
{
	if (boothowto & RB_ASKNAME) {
		printf("%s name: ", askfor);
		gets(name);
	}
}


/*ARGSUSED*/
static int
preload_module(struct sysparam *sysp, void *p)
{
	static char *wmesg = "forceload of %s failed";
	register char *name;

	name = sysp->sys_ptr;
	if (strncmp(sysp->sys_ptr, "drv", 3) == 0) {
		if (loaddrv_hierarchy(name+4) == DDI_FAILURE)
			cmn_err(CE_WARN, wmesg, name);
		return (0);
	}

	if (modloadonly(NULL, name) < 0)
		cmn_err(CE_WARN, wmesg, name);
	return (0);
}


/*
 * We want to load all the modules needed to mount the root filesystem,
 * so that when we start the ball rolling in 'getrootdev', every module
 * should already be in memory, just waiting to be init-ed.
 */
int
loadrootmodules(void)
{
	struct vfssw	*vsw;
	register char	*this;
	register int	err;

	/*
	 * zzz We need to honor what's in rootfs if it's not null.
	 * non-null means use what's there.  This way we can
	 * change rootfs with /etc/system AND with tunetool.
	 */
	if ((rootfs.bo_flags & BO_VALID) == 0) {
		/*
		 * Get the root fstype and root device path from boot.
		 */
		rootfs.bo_fstype[0] = '\0';
		rootfs.bo_name[0] = '\0';
	}

	/*
	 * This lookup will result in modloadonly-ing the root
	 * filesystem module - it gets _init-ed in rootconf()
	 */
	if ((vsw = getfstype("root", rootfs.bo_fstype)) == NULL) {
		return (ENXIO);	/* in case we have no file system types */
	}
	(void) strcpy(rootfs.bo_fstype, vsw->vsw_name);

	/*
	 * Load the favoured drivers of the implementation.
	 * e.g. 'vme' and 'sbus' and possibly 'zs' (even).
	 *
	 * Called whilst boot is still loaded (because boot does
	 * the i/o for us), and DDI services are unavailable.
	 */
	for (this = get_impl_module(1);
	    this != (char *)0;
	    this = get_impl_module(0))
		if ((err = loaddrv_hierarchy(this)) != 0) {
			cmn_err(CE_WARN, "Cannot load drv/%s", this);
			return (err);
			/* NOTREACHED */
		}

loop:
	(void) getphysdev("root", rootfs.bo_name);

	DPRINTF(("trying root on %s fstype %s ..\n", rootfs.bo_name,
	    rootfs.bo_fstype));

	/*
	 * Given a physical pathname, load the correct set of driver
	 * modules into memory, including all possible parents.
	 *
	 * Note that getlastfrompath() goes from leaf to root; this isn't
	 * merely idle whim, it's to cope with (a) the scsibus pseudo-nexus
	 * and (b) combined leaf and lightweight nexus drivers like 'xd'
	 *
	 * XXX	The need to "go backwards" should be reassessed!
	 */

	if ((this = getlastfrompath(rootfs.bo_name)) == (char *)0)
		err = ENXIO;
	else if ((err = loaddrv_hierarchy(this)) == 0) {
		/*
		 * By now the single call of the recursive
		 * 'loaddrv' will have loaded all possible
		 * parent drivers of the named leaf device
		 * if the .conf file descriptions are correct.
		 *
		 * For h/w devinfo nodes, there need not be .conf
		 * files thus we must do this on the entire pathname.
		 */
		for (this = getlastfrompath(NULL);
		    this != NULL && err == 0;
		    this = getlastfrompath(NULL))
			err = loaddrv_hierarchy(this);
	}

	if (err != 0) {
		cmn_err(CE_CONT, "Cannot load drivers for %s\n",
		    rootfs.bo_name);
		goto out;
		/* NOTREACHED */
	}

	/*
	 * Preload (load-only, no init) all modules which
	 * were added to the /etc/system file with the
	 * FORCELOAD keyword.  This enables having root on
	 * layered/pseudo devices.
	 */
	(void) mod_sysctl_type(MOD_FORCELOAD, preload_module, NULL);

	/*
	 * If we booted otw then load in the plumbing
	 * routine now while we still can. If we didn't
	 * boot otw then we will load strplumb in main().
	 *
	 * XXX: A better test for this is to see if device_type
	 * XXX: from the PROM is "network". (but what about sunmon?)
	 */

	if (strcmp(rootfs.bo_fstype, "nfs") == 0) {	/* XXX test is wrong */
		register int more;
		char *dir, *mod;

		++netboot;
		if ((err = modload("misc", "strplumb")) < 0)  {
			cmn_err(CE_CONT, "Cannot load misc/strplumb\n");
			goto out;
			/* NOTREACHED */
		}
		more = strplumb_get_driver_list(1, &dir, &mod);
		while (more)  {
			if (strcmp(dir, "drv") == 0)
				err = loaddrv_hierarchy(mod);
			else
				err = modloadonly(dir, mod);
			if (err < 0)  {
				cmn_err(CE_CONT, "Cannot load %s/%s\n",
				    dir, mod);
				goto out;
				/* NOTREACHED */
			}
			more = strplumb_get_driver_list(0, &dir, &mod);
		}
		err = 0;
	}
out:
	if (err != 0 && (boothowto & RB_ASKNAME))
		goto loop;

	return (err);
}

/*
 * Get the name of the root or swap filesystem type, and return
 * the corresponding entry in the vfs switch.
 *
 * If we're not asking the user, and we're trying to find the
 * root filesystem type, we ask boot for the filesystem
 * type that it came from and use that.  Similarly, if we're
 * trying to find the swap filesystem, we try and derive it from
 * the root filesystem type.
 *
 * If the filesystem isn't already loaded, vfs_getvfssw() will load
 * it for us, but if (at the time we call it) modrootloaded is
 * still not set, it won't run the filesystems _init routine (and
 * implicitly it won't run the filesystems vsw_init() entry either).
 * We do that explicitly in rootconf().
 */
static struct vfssw *
getfstype(char *askfor, char *fsname)
{
	struct vfssw *vsw;
	extern struct vfssw *vfs_getvfssw(char *);
	static char defaultfs[BO_MAXFSNAME];

	if (strcmp(askfor, "root") == 0)
		(void) BOP_GETPROP(bootops, "fstype", defaultfs);
	else
		(void) strcpy(defaultfs, "swapfs");

	if (boothowto & RB_ASKNAME) {
		for (*fsname = '\0'; *fsname == '\0'; *fsname = '\0') {
			printf("%s filesystem type [%s]: ", askfor, defaultfs);
			gets(fsname);
			if (*fsname == '\0')
				(void) strcpy(fsname, defaultfs);
			if ((vsw = vfs_getvfssw(fsname)) != NULL)
				return (vsw);
			printf("Unknown filesystem type '%s'\n", fsname);
		}
	} else if (*fsname == '\0') {
		fsname = defaultfs;
	}

	return (vfs_getvfssw(fsname));
}

/*
 * This is sort of like strtok(3) - given a full physical device
 * pathname as an argument, we return the component name
 * after the last '/'; given a null argument, we return the
 * next to last component name (and so on).
 */
char *
getlastfrompath(char *physdevpath)
{
	static char	pathcopy[BO_MAXOBJNAME];
	static char	*p;
	register char	c, *cp;

	if (physdevpath != NULL) {
		(void) strcpy(p = pathcopy, physdevpath);
		if (*p != '/')
			return (NULL);
		/*
		 * Move to the end, then walk backwards
		 * to find the char after the last '/'
		 */
		while (*p++ != '\0')
			;
		while (*--p != '/')
			;
		p++;
	}

	/*
	 * If p points to nil, we're done, otherwise p points at
	 * the next component to be returned.
	 */
	if (p == (char *)0 || *p == '\0')
		return (NULL);

	cp = p;

	/*
	 * Walk forwards until we find the tail of this component
	 */
	for (c = *p; c != '\0' && c != '@' && c != '/' && c != ':'; c = *p)
		p++;
	*p = '\0';

	/*
	 * Find the beginning of the next component name, if any.
	 */
	if ((p = cp - 1) != pathcopy) {
		for (c = *--p; c != '\0' && c != '/'; c = *p)
			p--;
		p++;
	} else
		p = 0;

	DPRINTF(("getlastfrompath: returning component '%s'\n", cp));

	return (cp);
}

/*
 * Device drivers are handled specially c.f. other modules, in that we
 * carefully examine the parent-child dependency information in the hwconf
 * files to get all the drivers we may need.
 *
 * This will be needed until instance numbers are gleaned from stable
 * storage (1075240) rather than inferred from the order of attach.
 */
static int
loaddrv_hierarchy(char *drvname)
{
	struct par_list *pl;
	major_t major;

	if (drvname == (char *)0 || *drvname == '\0') {
		/*
		 * XXX	This is wrong.  The root is called 'rootnex'.
		 *
		 * A null driver name corresponds to the root nexus.
		 * However, there's no need to load it, because it's
		 * part and parcel of the implementation modules that
		 * get loaded anyway.
		 */
		return (0);
	}

	if ((major = ddi_name_to_major(drvname)) == (major_t)-1)
		return (-1);
	drvname = ddi_major_to_name(major);	/* resolve aliases */

	DPRINTF(("loaddrv_hierarchy: %s\n", drvname));

	/*
	 * Can we load it now?
	 */
	if (ddi_load_driver(drvname) == DDI_FAILURE)
		return (-1);

	/*
	 * Check its parent-child dependencies (if any), invoking
	 * ourselves recursively where needed.  If any of the parent
	 * modules are missing, we continue on regardless, relying
	 * on the parse of the full physical pathname to ensure that
	 * we have a fully connected devinfo bush of drivers.
	 */

	pl = devnamesp[major].dn_pl;
	while (pl) {
		/*
		 * Prevent exploding recursion for 'xy' and 'xyc'
		 */
		if (pl->par_major != major)
			loaddrv_hierarchy(ddi_major_to_name(pl->par_major));
		pl = pl->par_next;
	}
	return (0);
}


/*
 * Get a physical device name, and maybe load and attach
 * the driver.
 *
 * XXX	Need better checking of whether or not a device
 *	actually exists if the user typed in a pathname.
 *
 * XXX	Are we sure we want to expose users to this sort
 *	of physical namespace gobbledygook (now there's
 *	a word to conjure with..)
 *
 * XXX	Note that on an OBP machine, we can easily ask the
 *	prom and pretty-print some plausible set of bootable
 *	devices.  We can also user the prom to verify any
 *	such device.  Later tim.. later.
 */
int
getphysdev(char *askfor, char *name)
{
	static char fmt[] = "Enter physical name of %s device\n[%s]: ";
	char *drvname;
	minor_t trash;
	static char defaultpath[BO_MAXOBJNAME], *cp;

	/*
	 * Establish 'default' values - we get the root device from
	 * boot, and we infer the swap device is the same but with
	 * a 'b' on the end instead of an 'a'.  A first stab at
	 * ease-of-use ..
	 */
	if (strcmp(askfor, "root") == 0) {
		if (BOP_GETPROP(bootops, "boot-path", defaultpath) == -1)
			boothowto |= RB_ASKNAME | RB_VERBOSE;
	} else {
		(void) strcpy(defaultpath, rootfs.bo_name);
		defaultpath[strlen(defaultpath) - 1] = 'b';
	}

retry:
	if (boothowto & RB_ASKNAME) {
		printf(fmt, askfor, defaultpath);
		gets(name);
	}
	if (*name == '\0')
		(void) strcpy(name, defaultpath);

	if ((strcmp(askfor, "root") != 0) &&
	    (ddi_pathname_to_dev_t(name) == NODEV)) {
		printf("Not a supported device for %s.\n",
		    askfor);
		boothowto |= RB_ASKNAME | RB_VERBOSE;
		goto retry;
	}

	if (*name != '\0' && strcmp(askfor, "swap") == 0) {

		/*
		 * Get the name of the leaf driver from the
		 * physical device path
		 */
		if ((drvname = getlastfrompath(name)) == NULL)
			goto broken;

		/*
		 * Ensure that we're not trying to swap on the floppy.
		 */
		if (strncmp(drvname, "fd", 2) == 0) {
			printf("Too dangerous to swap on the floppy\n");
			goto broken;
		}

		/*
		 * Ensure the named driver is loaded and attached,
		 * together with all it's parent drivers.
		 */
		if (mod_find_by_filename("drv", drvname) == NULL &&
		    modload("drv", drvname) == -1)
			goto broken;
	}

	return (0);

broken:
	if (boothowto & RB_ASKNAME)
		goto retry;
	else
		return (-1);
}
