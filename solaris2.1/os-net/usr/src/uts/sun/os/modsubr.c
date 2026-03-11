/*
 * Copyright (c) 1988-1992, by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)modsubr.c	1.23	92/09/07	SMI"

#include <sys/param.h>
#include <sys/modctl.h>
#include <sys/open.h>
#include <sys/conf.h>
#include <sys/errno.h>
#include <sys/sysmacros.h>
#include <sys/kmem.h>
#include <sys/cmn_err.h>
#include <sys/stat.h>
#include <sys/mode.h>
#include <sys/vnode.h>
#include <sys/ddi_impldefs.h>
#include <sys/esunddi.h>
#include <sys/sunddi.h>
#include <sys/hwconf.h>
#include <sys/file.h>
#include <sys/varargs.h>
#include <sys/thread.h>
#include <sys/cred.h>
#include <sys/autoconf.h>
#include <sys/kobj.h>

#include <sys/debug.h>

extern struct dev_ops nodev_ops;
extern struct dev_ops mod_nodev_ops;
extern char **syscallnames;

extern unsigned int modgetsymvalue(char *, int);
extern char *modgetsymname(unsigned int, unsigned int *);
extern int impl_proto_to_cf2(dev_info_t *);
extern int impl_check_cpu(dev_info_t *);
extern int make_devname(char *, int);
extern int make_syscallname(char *, int);

extern int servicing_interrupt(void);

void modprintf(char *, ...);	/* in need of a header file */

int instubs;
extern int cn_conf;
int in_modprintf = 0;

extern kmutex_t instub_lock;

#define	dprintf if (drvconfig_debug) printf

int drvconfig_debug;

struct mod_noload {
	struct mod_noload *mn_next;
	char *mn_name;
};

static void init_stubs(struct modctl *, struct mod_modinfo *);
static int makedirs(char *);
static int make_node(dev_info_t *, struct modconfig *);
static void append(struct hwc_spec *, struct par_list *);
static void add_spec(struct hwc_spec *, struct par_list **);
static void impl_free_hwc(struct hwc_spec *);
static void impl_free_parlist(struct par_list *);
static int match_parent(dev_info_t *, char *);
static int make_children(dev_info_t *, struct par_list *, int *);
static int nm_hash(char *);

struct dev_ops *
mod_hold_dev_by_major(major_t major)
{
	register struct dev_ops **devopspp, *ops;
	int loaded;
	register char *drvname;

	ASSERT (major >= 0 && major < devcnt);
	LOCK_DEV_OPS(&(devnamesp[major].dn_lock));
	devopspp = &devopsp[major];
	loaded = 1;
	while (loaded && !CB_DRV_INSTALLED(*devopspp)) {
		UNLOCK_DEV_OPS(&(devnamesp[major].dn_lock));
		drvname = ddi_major_to_name(major);
		if (drvname == NULL)
			return (NULL);
		loaded = (modload("drv", drvname) != -1);
		LOCK_DEV_OPS(&(devnamesp[major].dn_lock));
	}
	if (loaded) {
		INCR_DEV_OPS_REF(*devopspp);
		ops = *devopspp;
	} else {
		ops = NULL;
	}
	UNLOCK_DEV_OPS(&(devnamesp[major].dn_lock));
	return (ops);
}

/* #define	DEBUG_RELE 1 */
#ifdef	DEBUG_RELE
static int mod_rele_pause = DEBUG_RELE;
#endif	DEBUG_RELE

void
mod_rele_dev_by_major(major_t major)
{
	register struct dev_ops *dp;
	register kmutex_t *lp;

	ASSERT(major >= 0 && major < devcnt);
	dp = devopsp[major];
	lp = &(devnamesp[major].dn_lock);
	ASSERT(CB_DRV_INSTALLED(dp));

#ifdef	DEBUG_RELE
	LOCK_DEV_OPS(lp);
	if (!DEV_OPS_HELD(dp))  {
		char *s;
		static char *msg =
		    "mod_rele_dev_by_major: "
		    "unheld driver!";

		printf("mod_rele_dev_by_major: Major dev <%d>, name <%s>\n",
		    major, (s = ddi_major_to_name(major)) ? s : "unknown");
		if (mod_rele_pause)
			debug_enter(msg);
		else
			printf("%s\n", msg);
		UNLOCK_DEV_OPS(lp);
		return;			/* XXX: Note changed behaviour */
	}
	UNLOCK_DEV_OPS(lp);
#endif	DEBUG_RELE

	if (!DEV_OPS_HELD(dp))  {
		cmn_err(CE_PANIC,
		    "mod_rele_dev_by_major: Unheld driver: major number <%d>",
		    major);
	}
	LOCK_DEV_OPS(lp);
	DECR_DEV_OPS_REF(dp);
	UNLOCK_DEV_OPS(lp);
	return;
}

struct dev_ops *
mod_hold_dev_by_devi(dev_info_t *devi)
{
	register major_t major;
	register char *name;

	name = ddi_get_name(devi);
	if ((major = ddi_name_to_major(name)) == -1)
		return (NULL);
	return (mod_hold_dev_by_major(major));
}

void
mod_rele_dev_by_devi(dev_info_t devi)
{
	register major_t major;
	register char *name;

	name = ddi_get_name(devi);
	if ((major = ddi_name_to_major(name)) == -1)
		return;
	mod_rele_dev_by_major(major);
}

int
nomod_zero()
{
	return (0);
}

int
nomod_minus_one()
{
	return (-1);
}

int
nomod_einval()
{
	return (EINVAL);
}

unsigned int
install_stub(struct mod_stub_info *stub)
{
	if (!servicing_interrupt()) {
		/*
		 * XXX - If stubs are meant to load drivers, we should call
		 * ddi_install_driver here.
		 */
		if (modload(NULL, stub->mods_modinfo->modm_module_name) != -1) {
			return (stub->mods_func_adr);
		}
	}

	if (stub->mods_errfcn == NULL) {
		modprintf("install_stub couldn't modload %s\n",
			stub->mods_modinfo->modm_module_name);
		panic("install_stub");
		/*NOTREACHED*/
	} else {
		return ((unsigned int)stub->mods_errfcn);
	}
}

/*
 * Install all the stubs for a module.
 */
void
install_stubs_by_name(struct modctl *modp, char *name)
{
	register char *namebufp;
	register char *filenamep;

	char namebuf[MODMAXNAMELEN + 12];
	struct mod_modinfo *mp;
	char *p;

	p = name;
	filenamep = name;

	while (*p) {
		if (*p++ == '/')
			filenamep = p;
	}

	/*
	 * concatenate "name" with "_modname" then look up this symbol
	 * in the kernel.  If not found, we're done.
	 * If found, then find the "mod" info structure and call init_stubs().
	 */
	namebufp = namebuf;

	while (*filenamep && *filenamep != '.')
		*namebufp++ = *filenamep++;

	strcpy(namebufp, "_modinfo");

	if ((mp = (struct mod_modinfo *)modgetsymvalue(namebuf, 1)) != 0)
		init_stubs(modp, mp);
}

static void
init_stubs(struct modctl *modp, struct mod_modinfo *mp)
{
	register struct mod_stub_info *sp;
	register int i;

	u_int offset;
	unsigned int funcadr;
	char *funcname;

	modp->mod_modinfo = mp;

	/*
	 * fill in all stubs for this module.  we can't be lazy, since
	 * some calls could come in from interrupt level, and we
	 * can't modlookup then (symbols may be paged out)
	 */
	sp = mp->modm_stubs;
	for (i = 0; sp->mods_func_adr; i++, sp++) {
		funcname = modgetsymname(sp->mods_stub_adr, &offset);
		if (funcname == NULL) {
		    modprintf("init_stubs: couldn't find symbol in module %s\n",
			mp->modm_module_name);
			panic("init_stubs");
			/*NOTREACHED*/
		}
		funcadr = (u_long)kobj_lookup(modp->mod_mp, funcname);

		if (kobj_addrcheck(modp->mod_mp, (caddr_t)funcadr)) {
			modprintf ("%s:%s() not defined properly\n",
				mp->modm_module_name, funcname);
			panic("init_stubs 1");
		}
		sp->mods_func_adr = funcadr;
	}
	mp->mp = modp;
}

void
reset_stubs(register struct modctl *modp)
{
	register struct mod_stub_info *stub;

	if (modp->mod_modinfo) {
		for (stub = modp->mod_modinfo->modm_stubs;
		    stub->mods_func_adr; stub++) {
			if (stub->mods_weak)
				stub->mods_func_adr =
				    (unsigned int)stub->mods_errfcn;
			else
				stub->mods_func_adr =
				    (unsigned int)stub_install_common;
		}
		modp->mod_modinfo->mp = NULL;
	}
}

struct modctl *
mod_find_by_id(int id)
{
	struct modctl *modp;
	extern kmutex_t mod_lock;

	mutex_enter(&mod_lock);
	for (modp = modules.mod_next; modp != &modules; modp = modp->mod_next) {
		if (modp->mod_id == id)
			break;
	}
	mutex_exit(&mod_lock);
	if (modp == &modules)
		return (0);
	return (modp);
}


static int
makedirs(char *line)
{
	register char *p;
	register char *ip;
	char c;
	struct vattr vattr;
	struct vnode *vp;
	register int error;

	ip = p = line;
	while (*ip == '/')		/* strip leading slashes */
		ip++;
	while ((ip = strchr(ip, '/')) != NULL) {;
		c = *ip;
		*ip = '\0';
		vattr.va_type = VDIR;
		vattr.va_mode = 0755 & PERMMASK;
		vattr.va_mask = AT_TYPE|AT_MODE;
		error = vn_create(p, UIO_SYSSPACE, &vattr,
		    EXCL, 0, &vp, CRMKDIR);
		switch (error) {
		case 0:
			ASSERT(vp);
			VN_RELE(vp);
			break;

		case EEXIST:
			error = 0;
			break;

		default:
			return (error);
			/*NOTREACHED*/
		}
		*ip++ = c;
	}
	return (0);
}

static int
make_node(dev_info_t *dev_info, struct modconfig *mc)
{
	char node[256];
	struct ddi_minor_data *dmdp;
	char *p;
	char *name;
	struct vattr vattr, vattr1;
	mode_t fmode;
	struct vnode *vp;
	int error;

	ASSERT(DDI_CF2(dev_info));
	sprintf(node, "%s", mc->rootdir);
	p = node + strlen(node);
	if (DEVI(dev_info)->devi_minor != NULL) {
		(void) ddi_pathname(dev_info, p);
		if ((error = makedirs(node)) != 0)
			return (error);
	} else
		return (0);
	p = node + strlen(node);
	for (dmdp = (struct ddi_minor_data *)
	    DEVI(dev_info)->devi_minor;
	    dmdp != NULL;
	    dmdp = (struct ddi_minor_data *)dmdp->next) {
		if (dmdp->type != DDM_MINOR)
			continue;
		bzero ((caddr_t)&vattr, sizeof (struct vattr));
		bzero ((caddr_t)&vattr1, sizeof (struct vattr));
		name = dmdp->ddm_name;
		dprintf("minor data: %s, %s, %x, %x, %x, %x\n",
		    DEVI(dev_info)->devi_name, name,
		    getmajor(dmdp->ddm_dev),
		    getminor(dmdp->ddm_dev),
		    dmdp->ddm_spec_type, dmdp->ddm_node_type);
		sprintf(p, ":%s", name);
		fmode = (mode_t)(dmdp->ddm_spec_type | 0600);
		vattr.va_type = IFTOVT(fmode);
		vattr.va_mode = (fmode & MODEMASK);
		vattr.va_mask = AT_TYPE|AT_MODE|AT_RDEV;
		vattr.va_rdev = dmdp->ddm_dev;
		if ((error = vn_create(node, UIO_SYSSPACE, &vattr,
		    EXCL, 0, &vp, CRMKNOD)) == EEXIST) {
			if ((error = lookupname(node, UIO_SYSSPACE, FOLLOW,
			    NULLVPP, &vp)) != NULL) {
				printf("Can't lookup %s to get mode\n", node);
				return (error);
			}
			VOP_GETATTR(vp, &vattr1, 0, CRED());
			VN_RELE(vp);
			if ((vattr1.va_type != VCHR &&
			    vattr1.va_type != VBLK) ||
			    vattr1.va_type != vattr.va_type ||
			    vattr1.va_rdev != vattr.va_rdev) {
				vn_remove(node, UIO_SYSSPACE, RMFILE);
				if ((error = vn_create(node, UIO_SYSSPACE,
				    &vattr, EXCL, 0, &vp, CRMKNOD)) != 0 &&
				    error != EEXIST)
					dprintf("vncreate error %d\n", error);
				if (error == 0)
					VN_RELE(vp);
			}
		} else if (error) {
			dprintf("vncreate error %d\n", error);
		} else
			VN_RELE(vp);
	}
	return (0);
}

struct modctl *
mod_getctl(struct modlinkage *modlp)
{
	struct modctl *modp;

	mutex_enter(&mod_lock);
	for (modp = modules.mod_next; modp != &modules;
	    modp = modp->mod_next) {
		if (modp->mod_linkage == modlp) {
			ASSERT(modp->mod_busy);
			break;
		}
	}
	mutex_exit(&mod_lock);
	if (modp == &modules)
		modp = NULL;
	return (modp);
}

static void
append(struct hwc_spec *spec, struct par_list *par)
{
	struct hwc_spec *hwc, *last;

	ASSERT(par->par_specs);
	for (hwc = par->par_specs; hwc; hwc = hwc->hwc_next) {
		last = hwc;
	}
	last->hwc_next = spec;
}

/*
 * Chain together specs whose parent's module name is the same.
 */

static void
add_spec(struct hwc_spec *spec, struct par_list **par)
{
	register struct par_list *lpl;
	register major_t major;

	register char *ch;
	char *last_at, *last_slash;

	ch = spec->hwc_parent_name;
	last_at = last_slash = NULL;
	while (*ch != '\0') {
		if (*ch == '@')
			last_at = ch;
		if (*ch == '/')
			last_slash = ch;
		ch++;
	}
	if (last_at)
		*last_at = '\0';
	if (last_slash)
		ch = last_slash+1;
	else
		ch = spec->hwc_parent_name;

	if ((major = ddi_name_to_major(ch)) == -1) {
		cmn_err(CE_WARN, "add_spec: No major number for %s", ch);
		impl_free_hwc(spec);
		return;
	}
	if (last_at)
		*last_at = '@';

	/*
	 * Scan the list looking for a matching parent module.
	 */
	for (lpl = *par; lpl; lpl = lpl->par_next) {
		if (major == lpl->par_major) {
			append(spec, lpl);
			return;
		}
	}
	/*
	 * Didn't find a match on the list.  Make a new parent list.
	 */
	lpl = (struct par_list *)kmem_zalloc(sizeof (*lpl), KM_SLEEP);
	lpl->par_major = major;
	lpl->par_next = *par;
	*par = lpl;
	lpl->par_specs = spec;
	return;
}

/*
 * Sort a list of hardware conf specifications by parent module name.
 */

struct par_list *
sort_hwc(struct hwc_spec *hwc)
{
	struct hwc_spec *spec, *list = hwc;
	struct par_list *pl = NULL;

	while (list) {
		spec = list;
		list = list->hwc_next;
		spec->hwc_next = NULL;
		add_spec(spec, &pl);
	}
	return (pl);
}

#ifdef HWC_DEBUG
static void
print_hwc(struct hwc_spec *hwc)
{
	struct hwc_spec *spec;

	modprintf("parent %s\n", hwc->hwc_parent_name);
	while (hwc) {
		modprintf("\tchild %s\n", ddi_get_name(hwc->hwc_proto));
		hwc = hwc->hwc_next;
	}
}

static void
print_par(struct par_list *par)
{
	while (par) {
		print_hwc(par->par_specs);
		par = par->par_next;
	}
}
#endif /* HWC_DEBUG */

static void
impl_free_hwc(struct hwc_spec *hwc)
{
	kmem_free(hwc->hwc_parent_name, strlen(hwc->hwc_parent_name) + 1);
	/*
	 * Free the prototype properties.
	 */
	ddi_prop_remove_all(hwc->hwc_proto);
	e_ddi_prop_remove_all(hwc->hwc_proto);
	/*
	 * Free the prototype name.
	 */
	kmem_free(DEVI(hwc->hwc_proto)->devi_name,
	    strlen(DEVI(hwc->hwc_proto)->devi_name) + 1);
	/*
	 * Free the prototype.
	 */
	kmem_free(hwc->hwc_proto, sizeof (*DEVI(hwc->hwc_proto)));
	/*
	 * Free the hwconf structure.
	 */
	kmem_free(hwc, sizeof (*hwc));
}

/*
 * Assumes major is valid.
 */
struct par_list *
impl_make_parlist(major_t major)
{
	register struct hwc_spec *hp;
	register struct par_list *pl;
	char confname[MAXNAMELEN];

	if ((pl = devnamesp[major].dn_pl) != NULL)
		return (pl);

	sprintf(confname, "drv/%s.conf", ddi_major_to_name(major));
	hp = hwc_parse(confname);
	if (hp != NULL) {
		/*
		 * Sort the specs by parent.
		 */
		pl = sort_hwc(hp);
	}
	return (pl);
}

/*
 * Free up the memory from the lists.
 */

static void
impl_free_parlist(struct par_list *pl)
{
	register struct par_list *saved_pl;
	register struct hwc_spec *hp, *hp1;

	while (pl) {
		/*
		 * Free the parent spec list.
		 */
		hp = pl->par_specs;
		while (hp) {
			hp1 = hp;
			hp = hp->hwc_next;
			impl_free_hwc(hp1);
		}
		saved_pl = pl;
		pl = pl->par_next;
		/*
		 * Free the parent list structure.
		 */
		kmem_free(saved_pl, sizeof (*saved_pl));
	}
}

/*
 * Make dev_info nodes for the named driver.
 * This is an internal function only called from ddi_hold_installed_driver.
 * This is effectively part of ddi_hold_installed_driver.  Do not call
 * this directly, call ddi_hold_installed_driver instead.
 */

int
impl_make_devinfos(major_t major)
{
	register struct par_list *pl, *saved_pl;
	register struct devnames *dnp;
	register int circular;
	int unit = 0;

	ASSERT (major >= 0 && major < devcnt);
	dnp = &devnamesp[major];
	circular = dnp->dn_circular;

	/*
	 * Read the .conf file, if it has not already been done.
	 * Stuff the data away for reuse.
	 * Note that impl_make_parlist will only make the list once.
	 */
	saved_pl = impl_make_parlist(major);
	if (saved_pl != NULL)  {
		LOCK_DEV_OPS(&(dnp->dn_lock));
		dnp->dn_pl = saved_pl;
		UNLOCK_DEV_OPS(&(dnp->dn_lock));
	}

	/*
	 * Walk the tree making children wherever they belong, and
	 * probe/attach them.  (That's the only way to tell they're real)
	 */
	for (pl = saved_pl; pl != NULL; pl = pl->par_next)  {
		/*
		 * For each parent, make sure it exists, and if it does,
		 * make children devinfos for it.
		 */
		if (ddi_hold_installed_driver(pl->par_major) != NULL) {
			register dev_info_t *pdevi;

			for (pdevi = devnamesp[pl->par_major].dn_head;
			    pdevi != NULL; pdevi = ddi_get_next(pdevi))  {
				if (DDI_CF2(pdevi))
					make_children(pdevi, pl, &unit);
			}
			ddi_rele_driver(pl->par_major);
		}
	}

	if ((saved_pl) && (!circular))  {
		impl_free_parlist(saved_pl);
		LOCK_DEV_OPS(&(dnp->dn_lock));
		dnp->dn_flags |= DN_DEVI_MADE;
		dnp->dn_pl = NULL;
		UNLOCK_DEV_OPS(&(dnp->dn_lock));
	}
	return (DDI_SUCCESS);
}

int
copy_prop(ddi_prop_t *propp, ddi_prop_t **cpropp)
{
	ddi_prop_t *dpp, *cdpp, *cdpp_prev, *pp, *ppprev;

	cdpp_prev = NULL;
	for (dpp = propp; dpp != NULL; dpp = dpp->prop_next) {
		if ((cdpp = (ddi_prop_t *)kmem_zalloc(sizeof (struct ddi_prop),
		    KM_SLEEP)) == NULL)
			return (-1);
		if (cdpp_prev != NULL)
			cdpp_prev->prop_next = cdpp;
		else {
			if (*cpropp == NULL)
				*cpropp = cdpp;
			else {
				pp = *cpropp;
				while (pp != NULL) {
					ppprev = pp;
					pp = pp->prop_next;
				}
				ppprev->prop_next = cdpp;
			}
		}
		cdpp->prop_dev = dpp->prop_dev;
		cdpp->prop_undef = dpp->prop_undef;
		if (dpp->prop_name != NULL) {
			if ((cdpp->prop_name =
			    kmem_zalloc(strlen(dpp->prop_name) + 1,
			    KM_SLEEP)) == NULL)
				return (-1);
			strcpy(cdpp->prop_name, dpp->prop_name);
		}
		if ((cdpp->prop_len = dpp->prop_len) != 0) {
			if ((cdpp->prop_val =
			    kmem_zalloc(dpp->prop_len, KM_SLEEP)) == NULL)
				return (-1);
			bcopy(dpp->prop_val, cdpp->prop_val, dpp->prop_len);
		}
		cdpp_prev = cdpp;
	}
	return (0);
}

/*
 * match_parent: ONLY called from impl_make_devinfos/make_children.
 *		 We assert that the parent must be properly held
 *		 so it is safe to search this branch of the tree.
 *
 * See if the parent name matches the dev_info node.
 *
 * The parent name can be NULL -> rootnexus,
 * a full OBP pathname ( eg. /sbus@x,y/foo@a,b/...),
 * a dev_info node name (eg. foo@a,b),
 * or a simple name (eg. foo).
 */

static int
match_parent(dev_info_t *devi, char *par_name)
{
	char pn[MAXNAMELEN], *ch;

	ASSERT(ddi_get_driver(devi));
	ASSERT(DEV_OPS_HELD(ddi_get_driver(devi)));

	/*
	 * If the parent name starts with '/',
	 * the entire pathname must match.
	 */
	if (*par_name == '/')
		return (strcmp(par_name, ddi_pathname(devi, pn)) == 0);
	/*
	 * If the parent name contains an '@',
	 * the devinfo name must match.
	 */
	for (ch = par_name; *ch != '\0'; ch++) {
		if (*ch == '@')
			return (strcmp(par_name, ddi_deviname(devi, pn)) == 0);
	}
	/*
	 * Otherwise, it's a match if it matches the devi_name field.
	 */
	return (strcmp(par_name, ddi_get_name(devi)) == 0);
}

/*
 * Scan the list of parents looking for a match with this dev_info node.
 * If there's a match, then for every spec on the parent list, make a
 * child of this node based on the spec.
 */

static int
make_children(dev_info_t *devi, struct par_list *pl, int *unitp)
{
	struct hwc_spec *hp;
	dev_info_t *cdip;

	/*
	 * make a child for every spec whose parent name matches
	 */
	for (hp = pl->par_specs; hp != NULL; hp = hp->hwc_next) {
		if (match_parent(devi, hp->hwc_parent_name)) {
			register dev_info_t *proto;
			proto = hp->hwc_proto;
			cdip = ddi_add_child(devi, ddi_get_name(proto),
				DEVI_PSEUDO_NODEID, (*unitp)++);
			(void) copy_prop(DEVI(proto)->devi_drv_prop_ptr,
			    &(DEVI(cdip)->devi_drv_prop_ptr));
			(void) copy_prop(DEVI(proto)->devi_sys_prop_ptr,
			    &(DEVI(cdip)->devi_sys_prop_ptr));
			if (impl_check_cpu(cdip) != DDI_SUCCESS) {
				ddi_remove_child(cdip, 0);
				(*unitp)--;	/* rescind hint */
				continue;
				/*NOTREACHED*/
			}

			/*
			 * Probe/attach the new child, if non-existant,
			 * get rid of it.
			 */
			if (impl_proto_to_cf2(cdip) == DDI_SUCCESS)
				mod_rele_dev_by_devi(cdip);
		}
	}
	return (0);
}

/*
 * Probe/attach all (hw) devinfo nodes belonging to this driver.
 */

void
attach_driver_to_hw_nodes(major_t major, register struct dev_ops *ops)
{
	register dev_info_t *devi, *ndevi;
	register struct devnames *dnp = &(devnamesp[major]);

#ifdef lint
	ndevi = NULL;	/* See 1094364 */
#endif

	/* Assure the dev_ops has been prevented from being unloaded */
	ASSERT (major >= 0 && major < devcnt);
	ops = devopsp[major];
	ASSERT(DEV_OPS_HELD(ops));

	for (devi = dnp->dn_head; devi != NULL; devi = ndevi) {
		ndevi = ddi_get_next(devi);
		if ((DEVI(devi)->devi_ops == NULL) || DDI_DRV_UNLOADED(devi)) {
			if (impl_proto_to_cf2(devi) == DDI_SUCCESS)
				mod_rele_dev_by_devi(devi);
		}
	}
}

void
impl_unattach_driver(major_t major)
{
	register dev_info_t *devi;

	for (devi = devnamesp[major].dn_head; devi != NULL;
	    devi = ddi_get_next(devi))
		ddi_set_driver(devi, NULL);
}

int
impl_unattach_devs(major_t major)
{
	struct devnames *dnp = &(devnamesp[major]);
	register dev_info_t *dip, *ndip;

#ifdef lint
	ndip = NULL;	/* See 1094364 */
#endif

	/*
	 * The per-driver lock is held and all instances of this
	 * driver are already detached.  Here we restore the state
	 * of an unloaded, unattached driver by destroying pseudo
	 * devinfo nodes and unaming prom devinfo nodes, so they are
	 * back in prototype form.
	 */
	for (dip = dnp->dn_head; dip != NULL; dip = ndip)  {
		ndip = ddi_get_next(dip);
		/*
		 * Undo ddi_initchild...
		 */
		(void) ddi_uninitchild(dip);
		/*
		 * Remove pseudo nodeids, letting ddi_remove_child
		 * `know' that we already hold the per-driver lock.
		 */
		if (ddi_get_nodeid(dip) == DEVI_PSEUDO_NODEID)
			ddi_remove_child(dip, 1);
	}
	dnp->dn_flags &= ~DN_DEVI_MADE;
	return (0);
}

#define	HASHTABSIZE 64
#define	HASHMASK (HASHTABSIZE-1)

struct bind *mb_hashtab[HASHTABSIZE];
struct bind *sb_hashtab[HASHTABSIZE];

static int mb_hashcnt[HASHTABSIZE];

static int
nm_hash(char *name)
{
	register char c;
	register int hash = 0;

	for (c = *name++; c; c = *name++) {
		hash ^= c;
	}
	return (hash & HASHMASK);
}

int
make_mbind(char *name, int major, struct bind **hashtab)
{
	register struct bind *bp1;
	register int namelen, hashndx;

	bp1 = (struct bind *)kmem_zalloc(sizeof (struct bind), KM_NOSLEEP);
	if (bp1 == NULL) {
		cmn_err(CE_PANIC, "Not enough memory for binding file");
		/*NOTREACHED*/
	}
	namelen = strlen(name);
	if ((bp1->b_name = kmem_zalloc(namelen + 1, KM_NOSLEEP)) == NULL) {
		cmn_err(CE_PANIC, "Not enough memory for binding file");
		/*NOTREACHED*/
	}
	strcpy(bp1->b_name, name);
	bp1->b_num = major;
	hashndx = nm_hash(name);
	bp1->b_next = hashtab[hashndx];
	hashtab[hashndx] = bp1;
	if (hashtab == mb_hashtab)
		mb_hashcnt[hashndx]++;
	return (0);
}

major_t
mod_name_to_major(char *name)
{
	register int hashndx;
	register struct bind *mbind;
	register major_t major = (major_t)-1;

	hashndx = nm_hash(name);

	for (mbind = mb_hashtab[hashndx]; mbind; mbind = mbind->b_next) {
		if (strcmp(name, mbind->b_name) == 0) {
			major = mbind->b_num;
			break;
		}
	}
	return (major);
}

int
init_devnamesp(int size)
{
	register int hshndx;
	register struct bind *bp;
	register struct devnames *dp;
	register int i;
	char buffer[16];

	devnamesp = (struct devnames *)
			kobj_zalloc(size*sizeof (struct devnames), KM_NOSLEEP);
	if (devnamesp == NULL) {
		cmn_err(CE_PANIC, "Not enough memory for devnamesp array");
		/*NOTREACHED*/
	}

	for (i = 0, dp = devnamesp; i < size; ++i, ++dp)  {
		(void) sprintf(buffer, "dn %d", i);
		mutex_init(&(dp->dn_lock), buffer, MUTEX_DEFAULT,
		    NULL);
		cv_init(&(dp->dn_wait), buffer, CV_DEFAULT, NULL);
	}
	for (hshndx = 0; hshndx < HASHTABSIZE; hshndx++) {
		for (bp = mb_hashtab[hshndx]; bp; bp = bp->b_next) {
			make_devname(bp->b_name, bp->b_num);
		}
	}
	return (0);
}

int
init_syscallnames(int size)
{
	register int hshndx;
	register struct bind *bp;

	syscallnames = (char **)
			kobj_zalloc(size*sizeof (char *), KM_NOSLEEP);

	if (syscallnames == NULL) {
		cmn_err(CE_PANIC, "Not enough memory for syscallnames array");
		/*NOTREACHED*/
	}
	for (hshndx = 0; hshndx < HASHTABSIZE; hshndx++) {
		for (bp = sb_hashtab[hshndx]; bp; bp = bp->b_next) {
			make_syscallname(bp->b_name, bp->b_num);
		}
	}
	return (0);
}

/*
 * Given a system call name, get its number.
 */
int
mod_getsysnum(name)
	char *name;
{
	register int hashndx;
	register struct bind *bind;
	register int sysnum = -1;

	hashndx = nm_hash(name);

	for (bind = sb_hashtab[hashndx]; bind; bind = bind->b_next) {
		if (strcmp(name, bind->b_name) == 0) {
			sysnum = bind->b_num;
			break;
		}
	}
	return (sysnum);
}

/*
 * Given a system call number, get the system call name.
 */
char *
mod_getsysname(sysnum)
{
	extern char **syscallnames;

	return (syscallnames[sysnum]);
}

void
make_all_nodes(struct modconfig *mc)
{
	register char *name;
	register int i;
	register dev_info_t *inst;
	static char *load_allp;

	load_allp = (char *)kmem_zalloc(devcnt * sizeof (char), KM_SLEEP);
	for (i = 0; i < devcnt; i++) {
		if ((name = devnamesp[i].dn_name) == NULL || *name == '\0')
			continue;

		if (ddi_hold_installed_driver(i) != NULL)
			load_allp[i] = 1;
	}
	for (i = 0; i < devcnt; i++) {
		if (load_allp[i]) {
			(void) e_ddi_deferred_attach((major_t)i, NODEV);
			for (inst = devnamesp[i].dn_head; inst != NULL;
			    inst = (dev_info_t *)DEVI(inst)->devi_next) {
				if (DDI_CF2(inst))
					(void) make_node(inst, mc);
			}
			ddi_rele_driver(i);
		}
	}
	kmem_free(load_allp, devcnt * sizeof (char));
}

int
make_one_node(major_t major, struct modconfig *mc)
{
	register dev_info_t *inst;

	if (ddi_hold_installed_driver(major) != NULL) {
		(void) e_ddi_deferred_attach(major, NODEV);
		for (inst = devnamesp[major].dn_head; inst != NULL;
		    inst = (dev_info_t *)DEVI(inst)->devi_next)  {
			if (DDI_CF2(inst))
				(void) make_node(inst, mc);
		}
		ddi_rele_driver(major);
	} else
		return (ENXIO);

	/*
	 * Urp.. After installing the driver we have to tickle
	 * the clone driver so that it makes all the nodes that this
	 * driver may have attached under it's dev_info node.
	 */
	major = ddi_name_to_major("clone");
	if (major == (major_t)-1)
		cmn_err(CE_PANIC, "Clone device not found");
	if (ddi_hold_installed_driver(major) != NULL) {
		for (inst = devnamesp[major].dn_head; inst != NULL;
		    inst = (dev_info_t *)DEVI(inst)->devi_next) {
			(void) make_node(inst, mc);
		}
		ddi_rele_driver(major);
	} else
		return (EINVAL);
	return (0);
}

void
modprintf(char *fmt, ...)
{
	va_list adx;
	static int doing_modprintf;

	va_start(adx, fmt);

	mutex_enter(&instub_lock);
	if (!doing_modprintf && !instubs && cn_conf == 0) {
		doing_modprintf++;
		mutex_exit(&instub_lock);
		vprintf(fmt, adx);
	} else {
		/*
		 * Why this crock?  Well stubs is a broken interface that
		 * we need to eliminate in the future.  However, if you
		 * have moddebugging on and you hit a stub for a console
		 * device you get into a infinite recursion trying to
		 * print messages and  you keep hitting the stub for
		 * the iwscons driver and you watchdog reset.  So we set
		 * panicstr so that writekmsg in cmn_err.c goes right to the
		 * console.
		 */
		doing_modprintf++;
		in_modprintf++;
		mutex_exit(&instub_lock);
		vprintf(fmt, adx);
		mutex_enter(&instub_lock);
		in_modprintf--;
		mutex_exit(&instub_lock);
	}
	va_end(adx);
	mutex_enter(&instub_lock);
	doing_modprintf--;
	mutex_exit(&instub_lock);
}
