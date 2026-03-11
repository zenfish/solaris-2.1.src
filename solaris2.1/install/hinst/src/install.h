/* @(#)install.h 1.5 92/04/30	 */

/* misc data */
#define BUFSIZE		256
#define SCREENWID	80

/* programs to run */
#define TAR_CMD		"/usr/sbin/tar"
#define XDRTOC_CMD	"/usr/sbin/xdrtoc4x"
#define CP_CMD		"/usr/bin/cp"
#define RM_CMD		"/usr/bin/rm"
#define MV_CMD		"/usr/bin/mv"
#define RMDIR_CMD	"/usr/bin/rmdir"
#define FIND_CMD	"/usr/bin/find"
#define CPIO_CMD	"/usr/bin/cpio"
#define CD_CMD		"cd"

/* misc directories */
#define DEF_MPOINT	"/cdrom"
#define ARCHFILE	"avail_arches"
#define TOCFILE		"xdrtoc"
#define TFTPBOOT	"/tftpboot"
#define SOFTINFO_DIR	"/var/sadm/softinfo"
#define CD_EXPORT_DIR	"/export"

/* dirs relative to /export */
#define ROOT_DIR	"exec"
#define SHARE_DIR	"share"
#define USR_DIR		"exec"
#define KVM_DIR		"exec/kvm"

/* locations of modules */
#define ROOT		0
#define USR		1
#define SHARE		2
#define KVM		3

/* flags for modules */
#define EXISTING	0x1
#define AVAILABLE	0x2
#define INSTALLME	0x4

/* priority of modules */
#define REQUIRED	0
#define DESIRABLE	1
#define COMMON		2
#define OPTIONAL	3
#define ALL		4

/* node types */
#define PTYPE		1
#define ATYPE		2

struct node {
    int         type;		       /* node type ATYPE or PTYPE */
    char       *name;		       /* the key for searches (arch or
				        * module name) */
    union {
	struct mod_node *d_ptype;      /* pointer to module node */
	struct {
	    int         arch_avail;    /* 3 -> root, usr, kvm installed */
	    int         installed;     /* # of modules previously installed */
	    char       *os_name;       /* os name (e.g., sunos.4.1.1) */
	    char       *usr_arch;      /* the user level arch (e.g., sun4) */
	    char       *kvm_arch;      /* the kernel arch (e.g., sun4m) */
	    char       *u_os_name;     /* same as above with _ instead of . */
	    char       *u_usr_arch;
	    char       *u_kvm_arch;
	    struct node *toc;	       /* the toc for this arch */
	}           d_atype;
    }           data;
    struct node *next;
};

#define atype data.d_atype
#define ptype data.d_ptype

struct mod_node {
    char       *name;		       /* name of module */
    char       *pname;		       /* the name (with pretty upper case) */
    char       *usr_arch;	       /* usr level arch for this module */
    int         size;		       /* size of the package in bytes */
    int         priority;	       /* priority (required, opt, etc) */
    int         flags;		       /* already installed - installme */
    char       *marker;		       /* relative path to marker file */
    char       *location;	       /* where this package lives */
    struct mod_node *next;	       /* for chaining */
};

struct default_val {
    char       *name;		       /* name of the package */
    char       *marker;		       /* marker file for the package */
    int         priority;	       /* priority (required, opt, etc) */
    int         location;	       /* location (root/usr/share/kvm) */
};

extern int  num_selected;
extern char *progname;
extern char *export_dir;
extern struct default_val defaults[];

extern char *prompt(char *str, char *def);
extern int  get_diskspace(char *dir);
extern int  isfile(char *path);
extern int  isdir(char *path);
extern char *dot_to_underscore(char *str);
extern void die(char *format,...);
extern void cleanup(int doexit);
extern char confirm(char *message);
extern int  zgetch(void);
extern void setup(void);
extern struct node *addnode(struct node ** listp, char *name, int type);
extern void load_modules(struct node * archlist);
extern void do_menu(struct node * archlist);
