/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ifndef _system_impl_h
#define _system_impl_h

#pragma ident	"@(#)system_impl.h 1.30 92/02/28 SMI"

#define SYS_NS_UFS_BIT		1
#define SYS_NS_NIS_BIT		2
#define SYS_NS_NIS_PLUS_BIT	4
#define SYS_NS_ALL_BITS		(SYS_NS_UFS_BIT | SYS_NS_NIS_BIT | SYS_NS_NIS_PLUS_BIT)
#define SYS_NS_WRITABLE		(SYS_NS_UFS_BIT | SYS_NS_NIS_PLUS_BIT)
#define SYS_NS_HASDOMAIN	(SYS_NS_NIS_BIT | SYS_NS_NIS_PLUS_BIT)
#define SYS_NS_HASHOST		(SYS_NS_UFS_BIT)

#define SYS_TE_NOW_BIT		1
#define SYS_TE_BOOT_BIT		2
#define SYS_TE_NOWANDBOOT_BITS	(SYS_TE_NOW_BIT | SYS_TE_BOOT_BIT)

#define SYS_INX_CLIENTTYPE_DISKLESS	1
#define SYS_INX_CLIENTTYPE_DATALESS	2
#define SYS_INX_CLIENTTYPE_DISKFULL	3

#define SYS_INX_ADDFLAG_ADDONLY		1
#define SYS_INX_ADDFLAG_ADD_OVERWRITE	2
#define SYS_INX_ADDFLAG_OVERWRITEONLY	3
#define SYS_INX_ADDFLAG_REUSE		4

#define SYS_INX_SERVICETYPE_RUN		1
#define SYS_INX_SERVICETYPE_INSTALL	2

#define SYS_INX_CLIENTDBDEL_REMOVE	1
#define SYS_INX_CLIENTDBDEL_PRESERVE	2

#define SYS_INX_DUMP_USE_SWAP		1
#define SYS_INX_DUMP_USE_DUMP		2

#define SYS_RARP			"in.rarpd"
#define SYS_RARP_FULLPATH		"/usr/sbin/"SYS_RARP
#define SYS_RARP_FULLPATH_MINUS		SYS_RARP_FULLPATH"-"
#define SYS_BOOTPARAM			"rpc.bootparamd"
#define SYS_BOOTPARAM_FULLPATH		"/usr/sbin/"SYS_BOOTPARAM
#define SYS_BOOTPARAM_FULLPATH_MINUS	SYS_BOOTPARAM_FULLPATH"-"
#define SYS_TFTP			"in.tftpd"
#define SYS_TFTP_FULLPATH		"/usr/sbin/"SYS_TFTP
#define SYS_TFTP_FULLPATH_MINUS		SYS_TFTP_FULLPATH"-"
#define SYS_MATCH_TFTP_LINE		SYS_TFTP
#define SYS_INETD			"inetd"
#define SYS_INETD_FULLPATH		"/usr/sbin/"SYS_INETD
#define SYS_INETD_CONF			"inetd.conf"
#define SYS_INETD_CONF_FULLPATH		"/etc/"SYS_INETD_CONF
#define SYS_TFTPBOOT			"tftpboot"
#define SYS_TFTPBOOT_FULLPATH		"/"SYS_TFTPBOOT
#define SYS_MOUNTD			"mountd"
#define SYS_MOUNTD_FULLPATH		"/usr/lib/nfs/"SYS_MOUNTD
#define SYS_MOUNTD_FULLPATH_MINUS	SYS_MOUNTD_FULLPATH"-"
#define SYS_NFSD			"nfsd"
#define SYS_NFSD_ARG			"-a 8"
#define SYS_NFSD_FULLPATH		"/usr/lib/nfs/"SYS_NFSD
#define SYS_NFSD_FULLPATH_MINUS		SYS_NFSD_FULLPATH"-"

#define	SYS_BOOTPROG4X			"boot"			/* Multi-os */

#define	SYS_4XDOMAINFILE		"/etc/defaultdomain"	/* Multi-os */
#define SYS_TTYTABFILE			"/etc/ttytab"		/* Multi-os */
#define SYS_DEF_SHAREPATH		"/export/share"		/* Multi-os */
#define	SYS_DEVFILE			"/dev"			/* Multi-os */
#define SYS_REFIGDEVFILE		"/reconfigure"

#define SYS_STD_DEVICES			"std pty0 pty1 pty2 win0 win1 win2"

#define MINUS				"-"
#define DOT				"."
#define DOTDOT				".."
#define LOCAL				"LOCAL"
#define	UNKNOWN				"Unknown"
#define	NONE				""
/* note: various includers ASSUME strlen(NONE) == 0 */
#define	DO_DEFAULT			""
/* note: not yet used consistently in input processing */
#define NOT_DETERMINED			"NotDetermined"

#define SYS_VAL_NETIF_LOOPBACK		"lo0"

/*
 * Compatibility with other style of symbol
 * that doesn't include an explicit mention
 * of the class in the symbol's name
 */
#ifndef NS_UFS_BIT
#define NS_UFS_BIT		SYS_NS_UFS_BIT
#define NS_NIS_BIT		SYS_NS_NIS_BIT
#define NS_NIS_PLUS_BIT		SYS_NS_NIS_PLUS_BIT
#define NS_ALL_BITS		SYS_NS_ALL_BITS
#define NS_WRITABLE		SYS_NS_WRITABLE
#define NS_HASDOMAIN		SYS_NS_HASDOMAIN
#endif NS_UFS_BIT

#ifndef TE_NOW_BIT
#define TE_NOW_BIT		SYS_TE_NOW_BIT
#define TE_BOOT_BIT		SYS_TE_BOOT_BIT
#define TE_NOWANDBOOT_BITS	SYS_TE_NOWANDBOOT_BITS
#endif TE_NOW_BIT
/* end of compatibility symbols */

#define	UFS_DEFAULT_COLUMN_SEP	"\t "
#define	UFS_DEFAULT_COMMENT_SEP	"#"

#define	UFS_LB_NTOA_NAME_COL	0
#define	UFS_LB_NTOA_ADDR_COL	1

#define	UFS_VFSTAB_RESOURCE_COL	0
#define	UFS_VFSTAB_FSCKDEV_COL	1
#define	UFS_VFSTAB_MOUNTPT_COL	2
#define	UFS_VFSTAB_FSTYPE_COL	3
#define	UFS_VFSTAB_FSCKPASS_COL	4
#define	UFS_VFSTAB_AUTOMNT_COL	5
#define	UFS_VFSTAB_OPTIONS_COL	6
/* total number of columns in this fixed-column table, including column 0 */
#define UFS_VFSTAB_COLUMNS	7

/*
 * For Multi-os project:
 * The format of the fstab is
 * different from the format of
 * the vfstab(svr4)
 */
#define UFS_FSTAB_RESOURCE_COL  0
#define UFS_FSTAB_MOUNTPT_COL   1
#define UFS_FSTAB_FSTYPE_COL    2
#define UFS_FSTAB_OPTIONS_COL   3
#define UFS_FSTAB_FSCKPASS1_COL 4
#define UFS_FSTAB_FSCKPASS2_COL 5
/* total number of columns in this fixed-column table, including column 0 */
#define UFS_FSTAB_COLUMNS       6

/*
 * Miscellaneous class-wide convenience values
 */
#define SYS_MAXLINELEN			1024
#define SYS_MINSTR			64

/*
 * Utility routines that are available inside this class
 */
int check_daemon(char *daemon, int *pid);
int start_daemon(char *daemon, char *arg);
int check_rarpd(char *netif);
int get_arch_strings(char **instr_set, char **implem,
     char **os_prod, char **os_ver);
void get_db_strings(char *method_name, char **namingserv,
    int *namingserv_inx, char **domainname, char **db_hostname);
char *arch_xlate(int arch_err);
void default_run_paths(char *method_name, char *hostname,
     char *instrset, char *imparch, char *osname, char *osversion,
     char **bootnamep, char **rootpathp, char **swappathp, char **dumppathp);
void default_install_paths(char *method_name, char *install_servername,
     char *instrset, char *imparch, char *osname, char *osversion,
     char **hierarchyp, char **bootnamep, char **rootpathp);
char *install_bootprog_location(char *method_name, char *install_servername,
     char *hierarchy,
     char *instrset, char *imparch, char *osname, char *osversion);
int mklink(char *path, char *link_path);
int mkdir_path(char *name);
/*
 * following 3 subroutines were originally available only
 * as methods - the method interface is still available -
 * the subroutine interface is preferred if it's possible
 * to use it (it almost always is)
 */
int mountfs(char *resourcename, char *fsckdev,
    char *mountpt, char *fstype, char *fsckpass,
    char *automnt, char *options,
    char *takeeffect, char *vfstabname,
    const char * const method_id);
int sharefs(char *dfstype, char *options,
    char *description, char *pathname, 
    char *takeeffect, const char * const method_id);
int unsharefs(char *dfstype, char *pathname, char *hostname, 
    char *takeeffect, const char * const method_id);

/*
 * this value represents the number of 512
 * byte blocks that we want to add to the
 * size of the root package for total space
 * to reserve for a client's root partition.
 * This should convert to 4M's
 */
#define SYS_EXTRA_ROOT_SPACE		8000

#define SYS_RET_DAEMONFOUND		1
#define SYS_RET_NODAEMON		2
#define	SYS_RET_PROC_DIROPEN_FAIL	3
#define SYS_RET_DAEMONFOUND_BUT_ZOMBIE	4

#define SYS_RET_DIRECTORY_EXISTS	-3

#define SYS_RET_NO_SERVERNAME_FOUND	1
#define SYS_RET_SERVERNAME_FOUND	2

#define SYS_RET_NO_CLIENT_MATCH		1
#define SYS_RET_CLIENT_MATCH		2

#define SYS_RET_NO_INSTRUCTION_SET	1
#define SYS_RET_NO_IMPLEMENTATION_ARCH	2
#define SYS_RET_NO_OS_NAME		3
#define SYS_RET_NO_OS_VERSION		4



/*
 **************************************************************************
 *
 *           	  ******  HOW BIG IS A MEGABYTE? ******
 *
 * 		ALL SUNINSTALL ENGINEERS MUST READ THIS.
 * 
 **************************************************************************
 *	
 *	Disk Manufacturers, in order to make their disks appear bigger than
 *	they really are, chose the convention of assuming that a Megabyte
 *	meant 1,000,000 (0xF4240) bytes, instead of its true meaning of
 *	1,048,576 (0x100000) bytes.
 *
 *	Anyway, because of this definition, all the hard disks are
 *	advertized as having XXX 1,000,000 bytes (disk industry megabytes),
 *	hence inflating the true space on the disk.  When customers used the
 *	suninstall disk form, they saw the "true megabyte" space on the disk
 *	and, being a smaller number, thought they were cheated and called
 *	the Sun US Answer Center.
 *
 *	Now, wishing to reduce calls in the Sun U.S. Answer Center, we (the
 *	suninstall engineers) have been instructed to use the Disk
 *	Manufacturer convention, using the megabyte of 1,000,000 bytes and
 *	not the true 1,048,576 bytes. So, we did.....
 *
 * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *
 *	
 *	Now, a word about implentation.
 *
 *	We have introduced what the Macro DI_MEGABYTE, which is the Disk
 *	Industry Megabyte.
 *	
 *	All other disk size measurements, such as a kilobyte (1024 bytes) a
 *	block (512 bytes) and the like, are untouched.  Only the value of a
 *	MEGABYTE is changing.  AND this is only in the user interface, not
 *	the real workings.  It can't apply to the real workings like disk
 *	labeling, because a computers really work on power of 2's (which is
 *	the basis of the real MEGABYTE of 0x100000 (2^20) bytes).
 *
 *	add_client will still continue to use the MEGABYTE and not the
 *	DI_MEGABYTE, as was done in 4.0.3 for swap sizes.
 *
 *	In order to revert back to the true MEGABYTE for the user interface,
 *	all one must do is comment out the macro #define DI_MEGABYTE.
 *
 * 	WARNING  : to all future suninstall engineers.. DO NOT comment out
 * 		   the DI_MEGABYTE macro, UNTIL you have explicit
 *		   permission from superiors on the OS engineering team.
 *	
 * Implementation date : Tue Nov 14 1989
 *
 ****************************************************************************
 */ 		   


#define	MEGABYTE		0x100000L	/* one megabyte */

#define KILOBYTE		0x0400L		/* one kilobyte */

#define	DI_MEGABYTE		0xF4240L	/* Disk Industry Megabyte */

/*
 *	In keeping with integer division and multiplication, we always want
 *	to round up here to in conversions because rounding down will create
 *	unwanted zeroing in the lower meg numbers. An additional 1 meg in
 *	higher meg #'s is not big deal, except if we hit a 0.
 */

#ifdef DI_MEGABYTE
#	define DI_to_Real_Meg(a)   \
			(((a) == 0) ? 0 : (((a) * DI_MEGABYTE)/MEGABYTE) + 1)

#	define Real_to_DI_Meg(a)	((((a) * MEGABYTE)/DI_MEGABYTE))
#else
#	define DI_to_Real_Meg(a)	(a)
#	define Real_to_DI_Meg(a)	(a)
#endif

/*
 * To get "timestamp"s from top-level method printed on stdout:
 *
 * 1) Be sure this header file is included in your code.  
 * 2) Define TIMESTAMP _before_ the first #include, 
 *    either by adding -DTIMESTAMP to the CFLAGS environment variable
 *    or by putting an explicit #define TIMESTAMP at the top of the source file.  
 * 3) Sprinkle calls like this throughout:
 *     timestamp("Kilroy was here in", cityname, TS_NOELAPSED);
 * 4) To get total elapsed time in the routine, make the last call
 *     timestamp("Kilroy is leaving", cityname, TS_ELAPSED);
 */
#ifdef TIMESTAMP

#include <sys/time.h>

static struct timeval ts_start, ts_now, ts_elapsed, ts_previous = { 0 };

enum { TS_NOELAPSED, TS_ELAPSED };

#define timestamp(message,variable,totalflag) {				\
		gettimeofday(&ts_now, "");				\
		if (ts_previous.tv_sec == 0) {				\
			/* first time */				\
			ts_start = ts_now;				\
			ts_elapsed = ts_now;				\
		} else {						\
			ts_elapsed.tv_sec =				\
			    (ts_now.tv_sec - ts_previous.tv_sec);	\
			ts_elapsed.tv_usec =				\
			    (ts_now.tv_usec - ts_previous.tv_usec);	\
		}							\
		if (ts_elapsed.tv_usec < 0) {				\
			ts_elapsed.tv_sec -= 1;				\
			ts_elapsed.tv_usec += 1000000L;			\
		} else if (ts_elapsed.tv_usec > 999999L) {		\
			ts_elapsed.tv_sec += 1;				\
			ts_elapsed.tv_usec -= 1000000L;			\
		}							\
		printf("%9.1d.%03d %.80s %.80s\n", ts_elapsed.tv_sec,	\
		    (ts_elapsed.tv_usec/1000L),				\
		    message ? message : "(null)", variable);		\
		if ((totalflag) == TS_ELAPSED) {			\
			ts_previous = ts_start;				\
			ts_elapsed.tv_sec =				\
			    (ts_now.tv_sec - ts_previous.tv_sec);	\
			ts_elapsed.tv_usec =				\
			    (ts_now.tv_usec - ts_previous.tv_usec);	\
			if (ts_elapsed.tv_usec < 0) {			\
				ts_elapsed.tv_sec -= 1;			\
				ts_elapsed.tv_usec += 1000000L;		\
			} else if (ts_elapsed.tv_usec > 999999L) {	\
				ts_elapsed.tv_sec += 1;			\
				ts_elapsed.tv_usec -= 1000000L;		\
			}						\
			printf("%9.1d.%03d Total Elapsed Time\n",	\
			    ts_elapsed.tv_sec,				\
			    (ts_elapsed.tv_usec/1000L));		\
		}							\
		ts_previous = ts_now;					\
		fflush(stdout);						\
	}
#else
#define timestamp(message,variable,totalflag)
#endif

#endif /* !_system_impl_h */
