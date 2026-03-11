/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ifndef lint
#ident "@(#)software.h 1.8 92/08/24"
#endif

/*
 * the software clustering mechanism can handle clusters of clusters
 * (essentially this is what a meta-cluster is), but pretend that there is
 * only a 3 level hierarchy: metaclusters contain clusters which contain
 * packages.  (meta-clusters can contain packages also...)
 * 
 * packages, clusters and metaclusters are all `modules'  the module structure
 * keeps track of the relationships between modules, peers are those at the
 * same level in the hierarchy; they're pointed to by the `next' field in the
 * module structure.  Children associated with a module are pointed to by the
 * 'sub' field.  Metaclusters must know which clusters and packages are it's
 * children (still pointed to by `sub') but also what the full cluster
 * hierarchy looks like (for changing the meta-cluster's contents
 * interactively), the entire cluster hierarchy is pointed to by `all'.
 * 
 * cluster file details: require that clusters are constructed bottom up, this
 * means subclusters have to be described before their parents:
 * 
 * assuming package file has entries like: PKG=SUNWbsdu NAME=Berekeley
 * Networking (usr) ... PKG=SUNWbsdr NAME=Berkeley Networking (root)
 * 
 * then the cluster file has entries like: CLUSTER=SUNWCbsd NAME=Berkeley
 * Networking support SUNWbsdr SUNWbsdu ... END ... METACLUSTER=SUNWCall
 * NAME=Full Solaris 2.0 configuration SUNWCbsd SUNWCacc ... END ...
 */

#include "hash.h"
#include "structs.h"

/*
 * for package modules, this is their class
 * 
 * for now the only class fo interest is REQUIRED
 */
typedef enum modclass
{
    OPTIONAL = 0,
    RECOMMENDED = 1,
    REQUIRED = 2
} ModClass;

/*
 * for package modules: this is their status
 */
typedef enum modstatus
{
    UNSELECTED = 0,
    SELECTED = 1,
    PARTIAL = 2,
    LOADED = 3
} ModStatus;

/*
 * for all modules, this is their type
 */
typedef enum modtype
{
    PACKAGE = 0,
    CLUSTER = 1,
    PCLUSTER = 2,
    METACLUSTER = 3,
    PRODUCT = 4
} ModType;

/*
 * for package modules: sunw_ptype is one of these:
 */
#define		PTYPE_ROOT	'R'
#define		PTYPE_USR	'U'
#define		PTYPE_KVM	'K'
#define		PTYPE_APP	'A'
#define		PTYPE_OW	'O'

/*
 * Machine type indicators for ife/ibe
 */
#define		IFF_SERVER_FLAG		'S'
#define		IFF_STANDALONE_FLAG	's'
#define		IFF_DATALESS_FLAG	'd'

/*
 * the module structure collects modules (packages, clusters, meta- clusters)
 * into a 2D hierarchy.  (see description in software.c)
 */

typedef struct module
{
    int             type;	/* { PACKAGE | CLUSTER | METACLUSTER }   */
    struct modinfo *info;	/* actual module information             */
    struct module  *next;	/* pointer to next module at this level  */
    struct module  *sub;	/* pointer to node's first sub-module    */
    struct module  *all;	/* pointer to first cluster in hierarchy */
    /* only meta-clusters should need this   */
}               Module;

#define		ARCH_SEPARATOR	'.'	/* separator: sparc.sun4c      */
#define 	ARCH_DELIMITER ','	/* arch token delimiter        */

typedef struct arch
{
    char           *arch;	/* a unique architecture...    */
    int             selected;	/* load support for this arch? */
    struct arch    *next;
}               Arch;

#define		TERRITORY_SEPARATOR  '_'	/* Territory separator: de_CH */
typedef struct locale
{
    char           *locale;	/* the locale string                   */
    char           *language;	/* the language of the locale          */
    int             selected;	/* selected for installation ?         */
    struct locale  *next;
}               Locale;


typedef struct l10n
{
    struct modinfo *l10n_package;	/* ptr to package that localizes us */
    struct l10n    *next;
}               L10N;

typedef struct depend
{
    char *pkgid;                /* what package?          */
    char *version;              /* which package version? */
    char *arch;                 /* which architecture?    */
    struct depend *next;
    struct depend *prev;
}		Depend;

/*
 * the modinfo structure contains per cluster or per package information
 */

typedef struct modinfo
{
    int         order;		/* Package installation order...         */
    int         status;		/* { SELECTED | UNSELECTED | PARTIAL }   */
    int         mclass;		/* { REQUIRED | OPTIONAL | RECOMMENDED } */
    int         refcnt;		/* number of times selected              */
    int         arch_specific;	/* is this package arch. specific?       */
    int         sunw_ptype;	/* { PTYPE_* (for interface file) }      */
    char       *pkgid;		/* short name of package/cluster         */
    char       *pkg_dir;	/* package dir, for interface file       */
    char       *name;		/* full name of package/cluster          */
    char       *vendor;		/* Vendor for package                    */
    char       *version;	/* Version of package                    */
    char       *prodname;	/* Product name (for clusters?)          */
    char       *prodvers;	/* Product version (for clusters?)       */
    char       *arch;		/* Architecture supported by package     */
    char       *desc;		/* description of package                */
    char       *basedir;	/* BASEDIR for package                   */
    char       *category;	/* category of package                   */
    char       *locale;		/* locale this package localizes for     */
    char       *l10n_pkglist;	/* list of packages localized by this
				 * one (string)                  */
    L10N       *l10n;		/* pointer to list of available L10Ns for */
    				/* this package (linked list)	         */
    Node       *instances;	/* list of package instances, probably   */
    				/* architecture specific instances       */
    Depend     *pdepends;	/* pre-requisite dependencies */
    Depend     *idepends;       /* incompatible packages */
    Depend     *rdepends;       /* reverse dependencies */

    int         reqd_in_root;	/* Kb of space required in /             */
    int         reqd_in_usr;    /* Kb of space required in /usr          */
    int         reqd_in_opt;    /* Kb of space required in /opt          */
    int         reqd_in_var;    /* Kb of space required in /var          */
    int         reqd_in_export;	/* Kb of space required in /export       */
    int         reqd_in_usrown;	/* Kb of space required in
					 * /usr/openwin  */
}           Modinfo;

/*
 * A product is the top level software distribution entity. It consists of
 * one or more packages. The packages may be levelled into a hierarchy.
 * 
 * All packages for the product are contained on the list 'packages' The package
 * for the product is described by 'modules' Nodes in the hierarchy are
 * contained in 'clusters'
 * 
 * Architecture specific packages are recognized by duplicate package id strings
 * within a product.  Assume that this is the only reason for duplicate
 * names.  These duplicates are stored in a linked list pointed to by
 * 'head_asp'  the last a.s.p. is pointed to by 'last_asp'.
 */

/*
 * what to do when a package has no hierarchy (no .clustertoc?) turn off all
 * the software levelling logic?  What about quickinstall?
 */
typedef struct product
{
    char           *name;
    char           *version;
    char           *pkgdir;
    Module         *modules;	/* used to be global sw_modules */
    Arch           *arches;	/* used to be global all_arches */
    List           *packages;	/* used to be global packages */
    List           *clusters;	/* used to be global clusters */
    Locale         *locale;
    Package_def	   *pkgs;	/* Linked list of packages */
    int		   status;	/* result: [INSTALLED|PARTIAL] */
    struct product *next;
}               Product;

#define	ENDUSER_METACLUSTER   "SUNWCuser"
#define	ALL_METACLUSTER	      "SUNWCall"
#define	REQD_METACLUSTER      "SUNWCreq"

/*
 * return codes from software_ok()
 */
typedef enum swstatus
{
    SW_CONFIG_OK = 0,
    NO_SW_CONFIG = 1
} SWStatus;

/*
 * sw_ui.c
 */
extern void     do_software(void);

/*
 * sw_fileio.c
 */
extern int      dump_metaclst_defs(char *ifn);
extern void     load_modules(void);
extern void     load_products(char *dir);
extern void    *xcalloc(int size);
extern char    *xstrdup(char *str);
extern char    *get_clustertoc_path(void);
extern char    *get_packagetoc_path(void);
extern char    *get_orderfile_path(void);

/*
 * sw_util.c
 */
extern Module  *get_mod_hier(void);
extern Module  *sort_modules(Module * list);
extern Module  *get_default_metaclst(void);
extern Module  *get_current_metaclst(void);
extern Module  *set_current_metaclst(Module * meta);
extern void     mark_required(Module * modp);
extern int      toggle_module(Module * mod);
extern int      mark_metacluster(char *name, ModStatus status);
extern int      software_ok(void);
extern int      cluster_status(Module * mod);

extern int      calc_space(Node * np);
extern void     free_modinfo(Node * np);
extern void     update_space(void);
extern void     free_sw_mem(void);

extern Product *get_product(char *name, char *version);
extern Product *get_head_product(void);
extern Product *get_current_product(void);
extern void     set_current_product(Product * product);
extern void     set_head_product(Product * product);

extern Arch    *get_all_arches(void);
extern void     add_arch(Product * prod, char *archstr);
extern int      supports_arch(char *archstr, char *arch);

extern void     sort_packages(Product * prod, char *ofn);
extern void     add_package(Product * prod, Modinfo * info);
extern void     promote_packages(List * packages, Module * curclst);
extern int      package_selected(Node * np);
extern void     localize_packages(Product * prod);
extern int      selectable_package(Module * mod);

extern void     add_locale(Product * prod, char *locale);
extern Locale  *get_all_locales(void);
extern int      l10n_status_from_locale_status(Node * np);
extern void     update_l10n_package_status(void);
extern void     sort_locales(Product *prod);

/*
 * sw_depends.c
 */
extern int      check_sw_depends(void);
extern Depend  *add_depend_pkg(Depend *dpnd_pkgs, char *pkgid);
extern Depend  *get_depend_pkgs(void);
extern void     set_depend_pkgs(Depend *dpnd_pkgs);
extern void     parse_instance_spec(Depend *dpnd, char *cp);
