/*
 *	  @(#)nfsstat.c 1.22 89/05/30 SMI
 *
 * Copyright (c) 1984 by Sun Microsystems, Inc.
 */

/*
 * nfsstat: Network File System statistics
 *
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <errno.h>
#include <nlist.h>
#include <fcntl.h>
#include <kvm.h>
#include <kstat.h>
#include <sys/param.h>
#include <sys/types.h>
#include <sys/t_lock.h>
#include <sys/tiuser.h>
#include <sys/statvfs.h>
#include <sys/mntent.h>
#include <sys/mnttab.h>
#include <rpc/types.h>
#include <rpc/xdr.h>
#include <rpc/auth.h>
#include <rpc/clnt.h>
#include <nfs/nfs.h>
#include <nfs/nfs_clnt.h>

struct nlist nl[] = {
#define	X_ROOTVFS	0
			{ "rootvfs" },
#define	X_NFS_VFSOPS	1
			{ "nfs_vfsops" },
#define	X_END		2
			{ "" },
};

kvm_t *kd;			/* kernel id from kvm_open */
char *vmunix = NULL;		/* name for /vmunix */
char *core   = NULL;		/* name for /dev/kmem */

kstat_ctl_t *kc = NULL;		/* libkstat cookie */
kstat_t	*rpc_client_kstat, *rpc_server_kstat;
kstat_t *nfs_client_kstat, *nfs_server_kstat;

static	void	kio(int, int, char *, int);
static	void	getstats(void);
static	void	putstats(void);
static	void	setup(int);
static	void	cr_print(int);
static	void	sr_print(int);
static	void	cn_print(int);
static	void	sn_print(int);
static	void	req_print(kstat_t *, int);

static	void    fail(int, char *, ...);
static	kid_t	safe_kstat_read(kstat_ctl_t *, kstat_t *, void *);
static	kid_t	safe_kstat_write(kstat_ctl_t *, kstat_t *, void *);

main(argc, argv)
	int argc;
	char *argv[];
{
	int c;
	int	cflag = 0;		/* client stats */
	int	sflag = 0;		/* server stats */
	int	nflag = 0;		/* nfs stats */
	int	rflag = 0;		/* rpc stats */
	int	zflag = 0;		/* zero stats after printing */
	int	mflag = 0;		/* mount table stats */

	while ((c = getopt(argc, argv, "cnrsmz")) != EOF) {
		switch (c) {
		case 'c':
			cflag++;
			break;
		case 'n':
			nflag++;
			break;
		case 'm':
			mflag++;
			break;
		case 'r':
			rflag++;
			break;
		case 's':
			sflag++;
			break;
		case 'z':
			if (getuid()) {
				fprintf(stderr,
					"Must be root for z flag\n");
				exit(1);
			}
			zflag++;
			break;
		case '?':
		default:
			usage();
		}
	}

	if (argc - optind >= 1) {
		vmunix = argv[optind];
		if (argc - optind >= 2)
			core = argv[optind + 1];
	}

	setup(zflag);
	if (mflag) {
		mi_print();
		exit(0);
	}

	getstats();
	if (sflag && (!rpc_server_kstat || !nfs_server_kstat)) {
		fprintf(stderr,
			"nfsstat: kernel is not configured with "
			"the server nfs and rpc code.\n");
	}
	if ((sflag || (!sflag && !cflag))) {
		if ((rflag || (!rflag && !nflag)) && rpc_server_kstat) {
			sr_print(zflag);
		}
		if ((nflag || (!rflag && !nflag)) && nfs_server_kstat) {
			sn_print(zflag);
		}
	}
	if (cflag && (!rpc_client_kstat || !nfs_client_kstat)) {
		fprintf(stderr,
			"nfsstat: kernel is not configured with "
			"the client nfs and rpc code.\n");
	}
	if ((cflag || (!sflag && !cflag)) && rpc_client_kstat) {
		if ((rflag || (!rflag && !nflag)) && rpc_client_kstat) {
			cr_print(zflag);
		}
		if ((nflag || (!rflag && !nflag)) && nfs_client_kstat) {
			cn_print(zflag);
		}
	}
	if (zflag) {
		putstats();
	}
	exit(0);
	/* NOTREACHED */
}

static void
kio(int rdwr, int id, char *buf, int len)
{
	if (nl[id].n_type == 0) {
		fprintf(stderr, "nfsstat: '%s' not in namelist\n",
			nl[id].n_name);
		memset(buf, 0, len);
		return;
	}
	if (rdwr == 0) {
		if (kvm_read(kd, nl[id].n_value, buf, len) != len) {
			fprintf(stderr, "nfsstat: kernel read error\n");
			exit(1);
		}
	} else {
		if (kvm_write(kd, nl[id].n_value, buf, len) != len) {
			fprintf(stderr, "nfsstat: kernel write error\n");
			exit(1);
		}
	}
}

#define	kread(id, buf, len)  kio(0, id, (char *)(buf), len)
#define	kwrite(id, buf, len) kio(1, id, (char *)(buf), len)

static void
getstats(void)
{
	if (rpc_client_kstat)
		safe_kstat_read(kc, rpc_client_kstat, NULL);
	if (nfs_client_kstat)
		safe_kstat_read(kc, nfs_client_kstat, NULL);
	if (rpc_server_kstat)
		safe_kstat_read(kc, rpc_server_kstat, NULL);
	if (nfs_server_kstat)
		safe_kstat_read(kc, nfs_server_kstat, NULL);
}

static void
putstats(void)
{
	if (rpc_client_kstat)
		safe_kstat_write(kc, rpc_client_kstat, NULL);
	if (nfs_client_kstat)
		safe_kstat_write(kc, nfs_client_kstat, NULL);
	if (rpc_server_kstat)
		safe_kstat_write(kc, rpc_server_kstat, NULL);
	if (nfs_server_kstat)
		safe_kstat_write(kc, nfs_server_kstat, NULL);
}

static void
setup(int zflag)
{
	kd = kvm_open(vmunix, core, NULL, zflag ? O_RDWR : O_RDONLY, "nfsstat");
	if (kd == NULL)
		exit(1);

	if (kvm_nlist(kd, nl) < 0) {
		fprintf(stderr, "nfsstat: bad namelist\n");
		exit(1);
	}

	if ((kc = kstat_open()) == NULL)
		fail(1, "kstat_open(): can't open /dev/kstat");

	rpc_client_kstat = kstat_lookup(kc, "unix", 0, "rpc_client");
	rpc_server_kstat = kstat_lookup(kc, "unix", 0, "rpc_server");
	nfs_client_kstat = kstat_lookup(kc, "nfs", 0, "nfs_client");
	nfs_server_kstat = kstat_lookup(kc, "nfs", 0, "nfs_server");
}

#define	KVALUE(kp,name)	\
	((kstat_named_t *) kstat_data_lookup(kp, name))->value.ul

static void
cr_print(int zflag)
{
	printf("\nClient rpc:\n");
	fprintf(stdout,
		"calls    badcalls retrans  badxid   "
		"timeout  wait     newcred  timers\n");
	fprintf(stdout, "%-9d%-9d%-9d%-9d%-9d%-9d%-9d%-9d\n",
		KVALUE(rpc_client_kstat, "calls"),
		KVALUE(rpc_client_kstat, "badcalls"),
		KVALUE(rpc_client_kstat, "retrans"),
		KVALUE(rpc_client_kstat, "badxids"),
		KVALUE(rpc_client_kstat, "timeouts"),
		KVALUE(rpc_client_kstat, "waits"),
		KVALUE(rpc_client_kstat, "newcreds"),
		KVALUE(rpc_client_kstat, "timers"));
	if (zflag) {
		int i;
		for (i = 0; i < rpc_client_kstat->ks_ndata; i++)
			KSTAT_NAMED_PTR(rpc_client_kstat)[i].value.ul = 0;
	}
}

static void
sr_print(int zflag)
{
	printf("\nServer rpc:\n");
	fprintf(stdout,
	    "calls      badcalls   nullrecv   badlen     xdrcall\n");
	printf("%-11d%-11d%-11d%-11d%-11d\n",
		KVALUE(rpc_server_kstat, "calls"),
		KVALUE(rpc_server_kstat, "badcalls"),
		KVALUE(rpc_server_kstat, "nullrecv"),
		KVALUE(rpc_server_kstat, "badlen"),
		KVALUE(rpc_server_kstat, "xdrcall"));
	if (zflag) {
		int i;
		for (i = 0; i < rpc_server_kstat->ks_ndata; i++)
			KSTAT_NAMED_PTR(rpc_server_kstat)[i].value.ul = 0;
	}
}

static void
cn_print(int zflag)
{
	printf("\nClient nfs:\n");
	fprintf(stdout,
	    "calls      badcalls   nclget     nclcreate\n");
	fprintf(stdout, "%-11d%-11d%-11d%-11d\n",
		KVALUE(nfs_client_kstat, "calls"),
		KVALUE(nfs_client_kstat, "badcalls"),
		KVALUE(nfs_client_kstat, "clgets"),
		KVALUE(nfs_client_kstat, "cltoomany"));
	req_print(nfs_client_kstat, KVALUE(nfs_client_kstat, "calls"));
	if (zflag) {
		int i;
		for (i = 0; i < nfs_client_kstat->ks_ndata; i++)
			KSTAT_NAMED_PTR(nfs_client_kstat)[i].value.ul = 0;
	}
}

static void
sn_print(int zflag)
{
	printf("\nServer nfs:\n");
	printf("calls      badcalls\n");
	printf("%-11d%-11d\n",
		KVALUE(nfs_server_kstat, "calls"),
		KVALUE(nfs_server_kstat, "badcalls"));
	req_print(nfs_server_kstat, KVALUE(nfs_server_kstat, "calls"));
	if (zflag) {
		int i;
		for (i = 0; i < nfs_server_kstat->ks_ndata; i++)
			KSTAT_NAMED_PTR(nfs_server_kstat)[i].value.ul = 0;
	}
}

#define	MIN(a,b)	((a) < (b) ? (a) : (b))

static void
req_print(kstat_t *req, int tot)
{
	int	i, j, nreq;
	char	fixlen[128];
	kstat_named_t *knp;

	knp = kstat_data_lookup(req, "null");
	nreq = req->ks_ndata - (knp - KSTAT_NAMED_PTR(req));

	for (i = 0; i <= nreq / 7; i++) {
		for (j = i * 7; j < MIN(i * 7 + 7, nreq); j++) {
			printf("%-11s", knp[j].name);
		}
		printf("\n");
		for (j = i * 7; j < MIN(i * 7 + 7, nreq); j++) {
			if (tot) {
				sprintf(fixlen, "%d %2.0f%% ", knp[j].value.ul,
					knp[j].value.ul * 100.0 / tot);
			} else {
				sprintf(fixlen, "%d 0%% ", knp[j].value.ul);
			}
			printf("%-11s", fixlen);
		}
		printf("\n");
	}
}

/*
 * Print the mount table info
 */
struct vfs vfsrec;
struct mntinfo mi;

struct myrec {
	u_long		my_fsid;
	char		my_dir[256];
	char		my_path[256];
	struct myrec	*next;
};


mi_print()
{
	struct vfs *vfs;	/* "current" VFS pointer */
	u_long nfs_vfsops; 	/* to determine if this VFS is NFS or not */
	FILE *mt;
	struct mnttab m;
	struct myrec *list, *mrp;
	struct statvfs buf;

	mt = fopen(MNTTAB, "r");
	if (mt == NULL) {
		perror(MNTTAB);
		exit(0);
	}
	list = NULL;
	while (getmntent(mt, &m) == 0) {
		/* ignore non "nfs" or "ignore" entries */
		if (strcmp(m.mnt_fstype, MNTTYPE_NFS) != 0 ||
		    ignore(m.mnt_mntopts))
			continue;

		mrp = (struct myrec *) malloc(sizeof (struct myrec));
		mrp->my_fsid = get_fsid(m.mnt_mntopts);
		(void) strcpy(mrp->my_dir,  m.mnt_mountp);
		(void) strcpy(mrp->my_path,  m.mnt_special);
		mrp->next = list;
		list = mrp;
	}
	(void) fclose(mt);

	nfs_vfsops = nl[X_NFS_VFSOPS].n_value;
	kread(X_ROOTVFS, &vfs, sizeof (vfs));

	for (; vfs != 0; vfs = vfsrec.vfs_next) {
		if (kvm_read(kd, (u_long) vfs, (char *)&vfsrec, sizeof (vfsrec))
			!= sizeof (vfsrec)) {
			fprintf(stderr, "nfsstat: kernel read error\n");
			exit(1);
		}
		if (vfsrec.vfs_data == 0)
			continue;
		if (vfsrec.vfs_op != (struct vfsops *) nfs_vfsops) {
			continue;
		}
		if (kvm_read(kd, (u_long) vfsrec.vfs_data, (char *)&mi,
				sizeof (mi)) != sizeof (mi)) {
			fprintf(stderr, "nfsstat: kernel read error\n");
			exit(1);
		}
		for (mrp = list; mrp; mrp = mrp->next) {
			if (mrp->my_fsid == vfsrec.vfs_fsid.val[0]) {
				printf("%s from %s\n", mrp->my_dir,
					mrp->my_path);
				break;
			}
		}
		if (mrp == 0)
			continue;

		printf(" Flags:   %s", mi.mi_hard ? "hard":"soft");
		printf(mi.mi_int ? ",intr" : ",nointr");
		if (mi.mi_printed)
			printf(",print");
		if (mi.mi_down)
			printf(",down");
		if (mi.mi_noac)
			printf(",noac");
		if (mi.mi_nocto)
			printf(",nocto");
		if (mi.mi_dynamic)
			printf(",dynamic");
		printf(" read size=%d, write size=%d, ",
			mi.mi_curread, mi.mi_curwrite);
		printf(" retrans = %d\n", mi.mi_retrans);


# define srtt_to_ms(x) x, (x * 2 + x/2)
# define  dev_to_ms(x) x, (x * 5)

		if (mi.mi_timers[0].rt_srtt || mi.mi_timers[0].rt_rtxcur)
		printf(" Lookups: srtt=%d (%dms), dev=%d (%dms), cur=%d (%dms)\n",
			srtt_to_ms(mi.mi_timers[0].rt_srtt),
			dev_to_ms(mi.mi_timers[0].rt_deviate),
			mi.mi_timers[0].rt_rtxcur,
			mi.mi_timers[0].rt_rtxcur*20);

		if (mi.mi_timers[1].rt_srtt || mi.mi_timers[1].rt_rtxcur)
		printf(" Reads:   srtt=%d (%dms), dev=%d (%dms), cur=%d (%dms)\n",
			srtt_to_ms(mi.mi_timers[1].rt_srtt),
			dev_to_ms(mi.mi_timers[1].rt_deviate),
			mi.mi_timers[1].rt_rtxcur,
			mi.mi_timers[1].rt_rtxcur*20);

		if (mi.mi_timers[2].rt_srtt || mi.mi_timers[2].rt_rtxcur)
		printf(" Writes:  srtt=%d (%dms), dev=%d (%dms), cur=%d (%dms)\n",
			srtt_to_ms(mi.mi_timers[2].rt_srtt),
			dev_to_ms(mi.mi_timers[2].rt_deviate),
			mi.mi_timers[2].rt_rtxcur,
			mi.mi_timers[2].rt_rtxcur*20);

		printf(" All:     srtt=%d (%dms), dev=%d (%dms), cur=%d (%dms)\n",
			srtt_to_ms(mi.mi_timers[3].rt_srtt),
			dev_to_ms(mi.mi_timers[3].rt_deviate),
			mi.mi_timers[3].rt_rtxcur,
			mi.mi_timers[3].rt_rtxcur*20);
		printf("\n");
	}
}

char *mntopts[] = { MNTOPT_IGNORE, MNTOPT_DEV, NULL };
#define	IGNORE  0
#define	DEV	1

/*
 * Return 1 if "ignore" appears in the options string
 */
int
ignore(opts)
	char *opts;
{
	char *value;
	char *s = (char *) strdup(opts);

	if (s == NULL)
		return (0);
	opts = s;

	while (*opts != '\0') {
		if (getsubopt(&opts, mntopts, &value) == IGNORE) {
			free(s);
			return (1);
		}
	}

	free(s);
	return (0);
}

/*
 * Get the fsid from the "dev=" option
 * actually, the device minor field of the devid.
 */
int
get_fsid(opts)
	char *opts;
{
	char *devid;
	char *s = (char *) strdup(opts);
	int dev;

	if (s == NULL)
		return (0);
	opts = s;

	while (*opts != '\0') {
		if (getsubopt(&opts, mntopts, &devid) == DEV)
			goto found;
	}

	free (s);
	return (0);

found:
	dev = strtol(devid, (char **) NULL, 16);
	free (s);
	return (dev & 0xffff);
}

usage()
{
	fprintf(stderr, "Usage: nfsstat [-cnrsmz] [unix] [core]\n");
	exit(1);
}

static void
fail(int do_perror, char *message, ...)
{
	va_list args;

	va_start(args, message);
	fprintf(stderr, "nfsstat: ");
	vfprintf(stderr, message, args);
	va_end(args);
	if (do_perror)
		fprintf(stderr, ": %s", strerror(errno));
	fprintf(stderr, "\n");
	exit(2);
}

kid_t
safe_kstat_read(kstat_ctl_t *kc, kstat_t *ksp, void *data)
{
	kid_t kstat_chain_id = kstat_read(kc, ksp, data);

	if (kstat_chain_id == -1)
		fail(1, "kstat_read(%x, '%s') failed", kc, ksp->ks_name);
	return (kstat_chain_id);
}

kid_t
safe_kstat_write(kstat_ctl_t *kc, kstat_t *ksp, void *data)
{
	kid_t kstat_chain_id = kstat_write(kc, ksp, data);

	if (kstat_chain_id == -1)
		fail(1, "kstat_write(%x, '%s') failed", kc, ksp->ks_name);
	return (kstat_chain_id);
}
