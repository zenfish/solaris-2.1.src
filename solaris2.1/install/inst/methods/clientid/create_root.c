/*      Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved.
        Sun considers its source code as an unpublished, proprietary
        trade secret, and it is available only under strict license
        provisions.  This copyright notice is placed here only to protect
        Sun in the event the source is deemed a published work.  Dissassembly,
        decompilation, or other means of reducing the object code to human
        readable form is prohibited by the license agreement under which
        this code is provided to the user or company in possession of this
        copy.

        RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the 
        Government is subject to restrictions as set forth in subparagraph 
        (c)(1)(ii) of the Rights in Technical Data and Computer Software 
        clause at DFARS 52.227-7013 and in similar clauses in the FAR and 
        NASA FAR Supplement.
 */

#ident   "@(#)create_root.c 1.21 92/10/16 SMI"

/*
 * This is the main module for the create_root installation method.
 * This method is intended to be used during diskless client setup. This
 * is the program that actually creates the root directories and creates
 * files in the root directory tree.
 *
 * Input to the method are the following parameters:
 *
 *	client_root_path	{ Location at which to create root filesystem }
 *	inst_set_arch		{ SPARC }
 *	imp_arch		{ sun4, sun4c, sun4m, ... }
 *	os_prod			{ sunos, ... }
 *	os_version		{ 5.0, 5.1, ... }
 *
 * The method returns either success or failure to the framework
 */

#include	<limits.h>		/* For PATH_MAX */
#include	<stdio.h>
#include	<errno.h>
#include	<unistd.h>
#include	<stdlib.h>
#include	<signal.h>
#include	<sys/types.h>
#include	<sys/stat.h>
#include	<sys/wait.h>
#include	<fcntl.h>
#include 	<locale.h>

#include	<admin/adm_fw.h>
#include	"cl_install_parms.h"
#include	"field_parse.h"
#include	"fw_interface.h"
#include	"store_string.h"
#include	"infofile.h"
#include	"path_type.h"
#include	"softinfo_scan.h"


#ifndef		TRUE
#define		TRUE	1
#define		FALSE	0
#endif

#ifdef DEBUG
#define DEBUGFILE               "/tmp/instb_debug"
FILE	*Outfile;
#endif DEBUG

#define ROOT_UID 0
#define SYS_GID 3


#define	METHOD_NAME	INST_CREATE_ROOT_MTHD	/* "create_root" */
#define	METHOD_CLASS	INST_CLASS		/* "install" */

char	*clustertoc = "/var/sadm/install_data/.clustertoc";
char	*CLUSTER = "/var/sadm/install_data/CLUSTER";
char	*INST_RELEASE = "/var/sadm/softinfo/INST_RELEASE";

/*
 * Prototypes for locally defined functions
 */
static char	*get_rootpath(char *);
static void	do_installation(char *);
static void     do_4_1_installation(char *, char *, char *, int);
static void	dump_stderr(char *);

/*
 * Lookup table for softinfo file
 */
static struct field_looktb	softinfo_tbl[] = {
	INFO_OS_STR,		INFO_OS_ID,		/* "OS=" */
	INFO_VERSION_STR,	INFO_VERSION_ID,	/* "VERSION=" */
	INFO_ROOT_STR,		INFO_ROOT_ID,		/* "ROOT=" */
	INFO_SPOOLED_ROOT_STR,	INFO_SPOOLED_ROOT_ID,	/* "SPOOLED_ROOT=" */
	NULL,			-1
};

static char	*client_root_path; /* Path to destination directory */
static int	g_dirty = FALSE;
static char	g_method[] = METHOD_NAME;
static int rootfd;
static FILE	*adminfile;
static char	admin_file_name[30];
static char	pkgadd_tmpfile[30];
static int	is_pkgformat;

void undo_and_quit();

/*
 * Steps involved:
 *	1.  Pick up path to client root from framework
 *	2.  Pick up architecture/product/version from framework
 *	3.  Construct name of softinfo file, open it
 *	4.  Read each entry, watching for SPOOLED_ROOT. When found, use it
 *	    to do actual installation.
 *	    Determine whether we are working from a 4.x or 5.x 
 *	    environment on the first SPOOLED_ROOT.  If it's in
 *	    package format, set up the environment for the pkgadds
 *	    to work and then use that environment for all subsequent
 *	    spooled roots.  Otherwise, do cpio's for all spooled
 *	    root directories.
 *
 * The previous version of this method used cpio to copy the packages to
 * the client-root directory.  The main problem with this method is that
 * there was no opportunity to run the package's postinstall scripts.
 * Now we use pkgadd to install 5.x packages.  We still use cpio to
 * create 4.x client root directories.
 */

main(int argc, char *argv[])
{
	/* Input parameters */
	char		*inst_set_arch;	/* sparc, for now */
	char		*imp_arch;	/* Implementation, sun4c, sun4m etc. */
	char		*os_prod;	/* OS Product name (sunos) */
	char		*os_version;	/* OS version (5.0, 5.1 etc.) */

	char		softinfo_path[PATH_MAX];	/* Softinfo file */
	FILE		*si_fp;			/* Softinfo file stream */

	char		*field_stringp[INFO_NFIELDS];/* For parsing X=Y lines */

	char		*rootp;		/* Pointer to root spec */

	char		keyword[PATH_MAX];
	char		value[PATH_MAX];
	int		nentries, entry_type;
	int		status;
	int		format_check_done = FALSE;
	char		cmd[PATH_MAX];

#ifdef DEBUG
        if ((Outfile = fopen(DEBUGFILE, "a")) == NULL) {
                perror("fopen of debug file");
                exit(1);
        }
        setbuf(Outfile, 0);
        fprintf(Outfile, "****************New Run**************\n");
#endif /*  DEBUG  */


	setlocale(LC_ALL, "");
	textdomain("install_msgs");

	fw_init(argc, argv);		/* Pass command line to fw_interface */

	/*
	 * Step 1. Pick up path to client root from framework
	 *
	 * Fetch the parameter. If the parameter does not indicate a directory,
	 * or if we cannot write into that directory, the routine fails, and
	 * exits the program
	 */
	client_root_path = get_rootpath(g_method);

	signal(SIGHUP, undo_and_quit);
	signal(SIGINT, undo_and_quit);
	signal(SIGQUIT, undo_and_quit);
	signal(SIGTERM, undo_and_quit);

	/*
	 * Step 2. Pick up the 4 parameters that indicate the
	 * architecture/product/version from the framework. The architecture
	 * strings are translated to lower case before used.
	 */
	inst_set_arch =
		store_lc_string(fw_req_arg(g_method, INST_INST_SET_ARCH_PAR));
	imp_arch = store_lc_string(fw_req_arg(g_method, INST_IMP_ARCH_PAR));
	os_prod = store_string(fw_req_arg(g_method, INST_OS_PROD_PAR));
	os_version = store_string(fw_req_arg(g_method, INST_OS_VERSION_PAR));

	/*
	 * Step 3.  Construct name of softinfo file, open it
	 */
	SOFTINFO_PATH(softinfo_path, inst_set_arch, imp_arch,
		os_prod, os_version, (char *)NULL);

	si_fp = fopen(softinfo_path, "r");
	if (si_fp == NULL) {
		fw_badfile_fail(g_method, SOFTINFO_DATABASE,
			softinfo_path);		/* Never returns */
	}


	/*
	 *	4.  Read each entry, watching for SPOOLED_ROOT. When found,
	 *	    use it to do actual installation.
	 */
	g_dirty = FALSE;
	for (;;) {
		/*
		 * field_input breaks input line into substrings. Should
		 * always get 2 substrings
		 */
		nentries = field_input(si_fp, INFO_DELIMITER, INFO_NFIELDS,
			field_stringp);
		if (nentries != INFO_NFIELDS) {
			if (nentries == 0)	/* EOF? */
				break;
			else
				continue;	/* Ignore errors for now */
		}

		/*
		 * Save copies of strings because field_input uses a static
		 * area
		 */
		strcpy(value, field_stringp[INFO_FLD_VALUE]);
		strcpy(keyword,  field_stringp[INFO_FLD_KEYWORD]);

		entry_type =
			field_lookup(softinfo_tbl, keyword,
				TRUE /* ignore case */);
		if (entry_type == INFO_SPOOLED_ROOT_ID) {
			rootp = softinfo_match(value, inst_set_arch,
				imp_arch, TRUE);
			if (rootp != NULL) {
				/*
				 * The root directory specification must
				 * be absolute or cpio won't work
				 */
				if (*rootp != '/') {
					undo();
					fw_absdir_fail(g_method,rootp, g_dirty);
					/*NOTREACHED*/
				}
				if (! path_is_directory(rootp)) { 
					undo();
					fw_baddir_fail(g_method,
						INFO_SPOOLED_ROOT_STR, rootp,
						g_dirty);
					/*NOTREACHED*/
				}

				if (!format_check_done) {
					is_pkgformat = is_pkg(rootp); 
					format_check_done = TRUE;
					/*
	 				 * If solaris installation, set up
					 * environment of mounts and chroot.
					 * Create temp file name for
					 * pkgadd output.
					 */
					if (is_pkgformat) {
						setup_environment();
						sprintf(pkgadd_tmpfile,
						     "/tmp/pkgadd.XXXXXX");
						(void)mktemp(pkgadd_tmpfile);
					}
				}
	
				if (is_pkgformat)
					do_installation(rootp);
				else
					do_4_1_installation(g_method,
						client_root_path,
						rootp, g_dirty);
				g_dirty = TRUE;
			}
		}
	}
	if (is_pkgformat) {
	/*
	 * Since there may be multiple services supported on this
	 * server, don't assume that the .clustertoc, CLUSTER,
	 * and INST_RELEASE files are in /var/sadm.  They will be
	 * in /export/<os_prod>_<os_version>/var/sadm.
	 */
		sprintf(cmd,
		   "/bin/cp /export/%s_%s%s %s%s >> /dev/null 2>&1",
		   os_prod, os_version, clustertoc, client_root_path,
		   clustertoc);
		if ((status = system(cmd)) != 0) {
			undo();
			fw_cp_fail(g_method, client_root_path, clustertoc,
			    status);
			/*NOTREACHED*/
		}
		sprintf(cmd,
		   "/bin/cp /export/%s_%s%s %s%s >> /dev/null 2>&1",
		   os_prod, os_version, CLUSTER, client_root_path,
		   CLUSTER);
		if ((status = system(cmd)) != 0) {
			undo();
			fw_cp_fail(g_method, client_root_path, CLUSTER,
			    status);
			/*NOTREACHED*/
		}
		sprintf(cmd,
		   "/bin/cp /export/%s_%s%s %s%s >> /dev/null 2>&1",
		   os_prod, os_version, INST_RELEASE, client_root_path,
		   INST_RELEASE);
		if ((status = system(cmd)) != 0) {
			undo();
			fw_cp_fail(g_method, client_root_path, INST_RELEASE,
			    status);
			/*NOTREACHED*/
		}
	}

	fclose(si_fp);

	undo();

	if (! g_dirty) {
		fw_reqarch_fail(g_method, inst_set_arch, imp_arch,
			os_prod, os_version);
		/*NOTREACHED*/
	}

	if (is_pkgformat)
		unlink(pkgadd_tmpfile);    /* remove pkgadd output file */
	return (ADM_SUCCESS);
}


/*
 * This routine picks up the "client_root_path" parameter from the framework,
 * and verifies that it exists. Any errors, we exit without a trace.
 */
static char *
get_rootpath(char *method_name)
{
	char		*rootpath;
	char		tempname[PATH_MAX];
	int		tfd;

	/*
	 * fw_req_arg never returns if the argument was missing
	 */
	rootpath = fw_req_arg(method_name, INST_CLIENT_ROOT_PATH_PAR);

	/*
	 * rootpath must name a valid directory
	 */
	if (! path_is_directory(rootpath))
		fw_badval_fail(method_name, INST_CLIENT_ROOT_PATH_PAR,
			rootpath);	/* Never returns */
	
	/*
	 * We must be able to write into the directory
	 */
	sprintf(tempname, "%s/.tmp.XXXXXX", rootpath);
	(void)mktemp(tempname);
	if ((tfd = creat(tempname, 0666)) < 0) {
		fw_cantwrite_fail(method_name, INST_CLIENT_ROOT_PATH_PAR,
			rootpath);	/* Never returns */
	} else {
		(void)close(tfd);
		(void)unlink(tempname);
	}
	return (rootpath);
}

/*
 * See whether a pkginfo command issued against the spooled root
 * directory succeeds.  It if does, the directory is in package
 * format.
 *
 * return TRUE if it's in package format
 * else, return FALSE
 */

int
is_pkg(
	char		*spooled_root)	/* Location of spooled root */
{
	int		i;
	int		status;
	char		pkginfo_cmd[PATH_MAX];

	sprintf(pkginfo_cmd, "/usr/bin/pkginfo  -d %s >> /dev/null 2>&1",
		spooled_root);
	if ((status = system(pkginfo_cmd)) == 0)
		return (TRUE);
	else
		return (FALSE);
}

/*
 * Well, this is what we came to the party for: to actually install something.
 * This routine is given the directory into which to install the files and the
 * location of where the files are spooled. This routine returns TRUE if the
 * installation occurred error free; FALSE if anything went wrong.
 *
 * This version assumes that the spooled_root directory contains a package.
 * The pkgadd utility is used to install the package.  Because of 
 *
 */

void
do_installation(
	char		*spooled_root)	/* Location of spooled root */
{
	int		i;
	int		status;
	char		pkgadd_cmd[PATH_MAX];

	/*
	 * The permissions to write in the client_root_path were previously
	 * verified. We must first make sure that the directory we've been
	 * pointed at really exists. Note it also must be an absolute path.
	 * We assume these checks were performed earlier, so no diagnostics.
	 * However, check again anyway to avoid catastrophe.
	 */
	if ((*spooled_root != '/') || (! path_is_directory(spooled_root))) { 
		fprintf(stderr, gettext("Assert - spooled_root (%s) not a directory\n"),
			spooled_root);	/* Should never happen */
	}

	sprintf(pkgadd_cmd,
	  "/usr/sbin/pkgadd -n -R %s -a %s -d %s all >> %s 2>&1",
		client_root_path, admin_file_name, spooled_root,
		pkgadd_tmpfile);
#ifdef DEBUG
	fprintf(Outfile, "pkgadd cmd = %s\n", pkgadd_cmd);
#endif
	if ((status = system(pkgadd_cmd)) != 0) {
#ifdef DEBUG
	fprintf(Outfile, "pkgadd failed status = %d\n", status);
#endif
		undo();
		fw_pkgadd_fail(g_method, spooled_root, status);
		/*NOTREACHED*/
	}
}

#define DID_START			0
#define DID_CREATE_ADMINFILE		1

int		howfar = DID_START;

char *admin_contents[] = {
	"mail=\n",
	"instance=unique\n",
	"partial=nocheck\n",
	"runlevel=nocheck\n",
	"idepend=nocheck\n",
	"rdepend=nocheck\n",
	"space=quit\n",
	"setuid=nocheck\n",
	"conflict=nocheck\n",
	"action=nocheck\n",
	"basedir=/\n",
	""
};

char g_errstring[PATH_MAX];
char *return_error_string();

int
setup_environment()
{
	int		i, n;
	int		status;
	char		tmpstr[PATH_MAX];
	char		*strptr;

   	/*
 	 * 1.  mkdir /<client_root_directory>/var
	 */
	if ((status = mkdir_chown(client_root_path,"/var",
			0775, ROOT_UID, SYS_GID)) != 0) {
		fw_syscall_fail(g_method, g_errstring, g_dirty);
		/*NOTREACHED*/
	}

   	/*
 	 * 2.  mkdir /<client_root_directory>/var/sadm
	 */
	if ((status = mkdir_chown(client_root_path,"/var/sadm",
			0775, ROOT_UID, SYS_GID)) != 0) {
		sprintf(tmpstr, "%s%s", client_root_path, "/var");
		rmdir(tmpstr);
		fw_syscall_fail(g_method, g_errstring, g_dirty);
		/*NOTREACHED*/
	}

   	/*
 	 * 2a.  mkdir /<client_root_directory>/var/sadm/softinfo
	 */
	if ((status = mkdir_chown(client_root_path,"/var/sadm/softinfo",
			0775, ROOT_UID, SYS_GID)) != 0) {
		sprintf(tmpstr, "%s%s", client_root_path, "/var/sadm");
		rmdir(tmpstr);
		sprintf(tmpstr, "%s%s", client_root_path, "/var");
		rmdir(tmpstr);
		fw_syscall_fail(g_method, g_errstring, g_dirty);
		/*NOTREACHED*/
	}

   	/*
 	 * 2b.  mkdir /<client_root_directory>/var/sadm/install_data
	 */
	if ((status = mkdir_chown(client_root_path,"/var/sadm/install_data",
			0775, ROOT_UID, SYS_GID)) != 0) {
		sprintf(tmpstr, "%s%s", client_root_path, "/var/sadm/softinfo");
		rmdir(tmpstr);
		sprintf(tmpstr, "%s%s", client_root_path, "/var/sadm");
		rmdir(tmpstr);
		sprintf(tmpstr, "%s%s", client_root_path, "/var");
		rmdir(tmpstr);
		fw_syscall_fail(g_method, g_errstring, g_dirty);
		/*NOTREACHED*/
	}

   	/*
 	 * 2c.  mkdir /<client_root_directory>/usr
	 */
	if ((status = mkdir_chown(client_root_path,"/usr",
			0775, ROOT_UID, SYS_GID)) != 0) {
		sprintf(tmpstr, "%s%s", client_root_path,
		    "/var/sadm/install_data");
		rmdir(tmpstr);
		sprintf(tmpstr, "%s%s", client_root_path, "/var/sadm/softinfo");
		rmdir(tmpstr);
		sprintf(tmpstr, "%s%s", client_root_path, "/var/sadm");
		rmdir(tmpstr);
		sprintf(tmpstr, "%s%s", client_root_path, "/var");
		rmdir(tmpstr);
		fw_syscall_fail(g_method, g_errstring, g_dirty);
		/*NOTREACHED*/
	}

	/*
	 * 3. create admin file.  Open the file and copy the
	 *    strings from admin_contents into the file.
	 */
	sprintf(admin_file_name, "/tmp/admin.XXXXXX");
	(void)mktemp(admin_file_name);
        if ((adminfile = fopen(admin_file_name, "w")) == NULL) {
		sprintf(g_errstring, gettext("Cannot create file %s; %s"),
				admin_file_name, return_error_string()); 
		fw_syscall_fail(g_method, g_errstring, g_dirty);
		/*NOTREACHED*/
	}
	howfar = DID_CREATE_ADMINFILE;
	strptr = admin_contents[0];
	n = 0;
	while (*strptr != '\0') {
		if ((status = fputs(strptr, adminfile)) < 1) {
			fclose(adminfile);
			undo();
			sprintf(g_errstring, gettext("Cannot write to file %s; %s"),
					admin_file_name, return_error_string());
			fw_syscall_fail(g_method, g_errstring, g_dirty);
			/*NOTREACHED*/
		}
		n++;
		strptr = admin_contents[n];
	}
	fclose(adminfile);

	return(0);
}


void undo_and_quit()
{
	signal(SIGHUP, SIG_IGN);
	signal(SIGINT, SIG_IGN);
	signal(SIGQUIT, SIG_IGN);
	signal(SIGTERM, SIG_IGN);
	undo();
	fw_killed(g_method, g_dirty);
	/*NOTREACHED*/
}
	
undo()
{
	int status;
	char		mount_cmd[PATH_MAX];
	char		tmpstr[PATH_MAX];

	if (is_pkgformat == FALSE) return;

	switch(howfar) {
	case DID_CREATE_ADMINFILE:
		unlink(admin_file_name);

	default: 
		break;

	}

	if (!g_dirty) {
		sprintf(tmpstr, "%s%s", client_root_path,
		    "/var/sadm/install_data");
		rmdir(tmpstr);
		sprintf(tmpstr, "%s%s", client_root_path, "/var/sadm/softinfo");
		rmdir(tmpstr);
		sprintf(tmpstr, "%s%s", client_root_path, "/var/sadm");
		rmdir(tmpstr);
		sprintf(tmpstr, "%s%s", client_root_path, "/var");
		rmdir(tmpstr);
		sprintf(tmpstr, "%s%s", client_root_path, "/usr");
		rmdir(tmpstr);
	}
}


/*
 * Make a directory and give it the requested permissions and ownership.
 * If either system call fails, set up the global variable g_errstring
 * to contain an error message.  The message will be handled by the
 * caller.  Return 0 to indicate success and 1 indicate failure.
 */

int
mkdir_chown(
	char	*path1,
	char	*path2,
	int	mode,
	int	uid,
	int	gid)
{
	char		varpath[PATH_MAX];

	sprintf(varpath,"%s%s",path1,path2);
	if (mkdir(varpath,mode) != 0 && errno != EEXIST) {
		sprintf(g_errstring, gettext("Cannot create directory %s; %s"),
				varpath, return_error_string());
		return(1);
	}
	if (chown(varpath, uid, gid) != 0) {
		sprintf(g_errstring, gettext("Cannot change ownership of %s; %s"),
				varpath, return_error_string());
		rmdir(varpath);
		return(1);
	}
	return(0);
}

extern char *sys_errlist[];
int sys_nerr;

char *
return_error_string()
{

	static char errno_text[PATH_MAX];

	if (errno > 0 && errno < sys_nerr)
		return(sys_errlist[errno]);
	else {
		sprintf(errno_text, gettext("errno = %d"), errno);
		return(errno_text);
	}
}



/*
 * Do installation of 4.x client root directories.
 *
 * This routine is given the directory into which to install the files and the
 * location of where the files are spooled. This routine returns TRUE if the
 * installation occurred error free; FALSE if anything went wrong.
 *
 * There is a chance that what we really want to do here is run pkgadd, but
 * this cut assumes that pkgadd was already run, and that spooled_root points
 * to the top of a template directory tree. What we need to do is run
 * "find | cpio" in order to duplicate the tree. Specifically, we run
 *
 *	find . -print | cpio -pmud $dest
 *
 * The "p" mode of cpio does a single-pass read and write. As far as I can
 * tell, this is the ONLY way to do this operation. "tar" does not preserve
 * directory permissions, nor does "cpio -o | cpio -i". Furthermore, tar
 * does not return any indication if an error occurred.
 *
 * The simple way would be to use "system" to run the pipeline. Unfortunately
 * this makes it very hard to diagnose errors. So we set up the pipeline
 * ourselves, which allows both processes to be children of this process.
 *
 * In the code below, we refer to the reader process and the writer process.
 * These terms are in relation to the pipe. That is, the find process writes
 * on the pipe, so it is referred to as the writer. Cpio reads from the pipe
 * so it is referred to as the reader.
 *
 * The following macros define the operations that are performed. However,
 * don't be led to think that all you need to do is change the defines in
 * order to change the operation. The defines depend on the current directory
 * being set correctly, and some other factors.
 */

#if	1
#define	READER(dest)	(void)execlp("cpio", "cpio", "-pmud", dest, NULL)
#define	WRITER()	(void)execlp("find", "find", ".", "-print", NULL)
#define	READER_PROG	"cpio"
#define	WRITER_PROG	"find"
#else
/*
 * A simpler pipeline for testing purposes. If everything runs OK, you get
 * a copy of /etc/passwd dumped to your screen with all letters in upper case
 */
#define	READER(dest)	(void)execlp("tr", "tr", "a-z", "A-Z", NULL)
#define	WRITER()	(void)execlp("cat", "cat", "/etc/passwd", NULL)
#define	READER_PROG	"tr"
#define	WRITER_PROG	"cat"
#endif
#define	PIPE_FAIL	"create pipe"
#define	FORK_FAIL	"fork"

/*
 * Use unusual exit status to indicate errors before cpio is invoked
 */
#define	READER_EXIT	100
#define	WRITER_EXIT	110


void
do_4_1_installation(
	char		*method,	/* Method name for error messages */
	char		*client_root_path,  /* Location to install root */
	char		*spooled_root,	/* Location of spooled root */
	int		dirty)		/* TRUE if second or later call */
{
	pid_t		reader_pid, writer_pid, wait_pid;
	int		reader_alive, writer_alive;
	int		pipe_fd[2];
	int		i;
	int		status, reader_status, writer_status;
	char		r_stderr[PATH_MAX], w_stderr[PATH_MAX];
	int		r_stderr_fd, w_stderr_fd;
	long		r_stderr_size, w_stderr_size;

	reader_alive = FALSE;
	writer_alive = FALSE;

	/*
	 * The permissions to write in the client_root_path were previously
	 * verified. We must first make sure that the directory we've been
	 * pointed at really exists. Note it also must be an absolute path.
	 * We assume these checks were performed earlier, so no diagnostics.
	 * However, check again anyway to avoid catastrophe.
	 */
	if ((*spooled_root != '/') || (! path_is_directory(spooled_root))) { 
		fprintf(stderr, gettext("Assert - spooled_root (%s) not a directory\n"),
			spooled_root);	/* Should never happen */
	}

	/*
	 * Create two temporary file names to store standard error output
	 */
	sprintf(r_stderr, "/tmp/.r_stderr.XXXXXX");
	(void)mktemp(r_stderr);
	sprintf(w_stderr, "/tmp/.w_stderr.XXXXXX");
	(void)mktemp(w_stderr);

	/*
	 * Create a pipe to use between find and cpio
	 */
	if (pipe(pipe_fd) < 0) {
		fw_cmdexec_fail(method, PIPE_FAIL, dirty);
		/*NOTREACHED*/
	}


	reader_pid = vfork();
	if (reader_pid < 0) {		/* I hate fork errors */
		for (i = 1; i < 5; i++) {
			sleep(i);
			reader_pid = vfork();
			if (reader_pid >= 0)
				break;
		}
	}

	if (reader_pid < 0) {
		fw_cmdexec_fail(method, READER_PROG, dirty);
		/*NOTREACHED*/
	}
		
	/*
	 * A word about file descriptors. At this point, we (probably) have:
	 *
	 *	0  - stdin
	 *	1  - stdout
	 *	2  - stderr
	 *	3  - input side of pipe (pipe_fd[0])
	 *	4  - output side of pipe (pipe_fd[1])
	 *
	 * After the closes, dup and open in the reader, we end up with:
	 *
	 *	0  - input side of pipe (pipe_fd[0])
	 *	1  - stdout
	 *	2  - r_stderr file
	 *	3  - closed
	 *	4  - closed
	 */
	if (reader_pid == 0) {		/* Child */
		(void)close(0);
		(void)dup(pipe_fd[0]);
		(void)close(pipe_fd[0]);
		(void)close(pipe_fd[1]);
		(void)close(2);		/* Redirect standard error */
		r_stderr_fd = open(r_stderr, O_WRONLY|O_CREAT|O_TRUNC, 0666);
		if (r_stderr_fd != 2) {
			if (r_stderr_fd >= 0) {
				/*
				 * Who knows? Just leave stderr undefined
				 */
				(void)close(r_stderr_fd);
				(void)unlink(r_stderr);
			}
		}

		(void)umask((mode_t)0);	/* Don't let umask muck with modes */
		if (chdir(spooled_root) < 0) {
			/*
			 * Should not happen
			 */
			exit (READER_EXIT + 1);	/* Just return failure */
		}

		/*
		 * Start up the reader (cpio)
		 */
		READER(client_root_path);

		/*
		 * If we get here, the cpio execl failed
		 */
		exit (READER_EXIT + 2);

	}
	reader_alive = TRUE;
	/* fprintf(stderr, "Reader pid %d\n", reader_pid); */

	/*
	 * Parent. Now start other side of pipeline.
	 */
	writer_pid = vfork();
	if (writer_pid < 0) {		/* I hate fork errors */
		for (i = 1; i < 5; i++) {
			sleep(i);
			writer_pid = vfork();
			if (writer_pid >= 0)
				break;
		}
	}

	if (writer_pid < 0) {
		/*
		 * Could not fork, get rid of reader process and exit
		 */
		i = SIGTERM;			/* Ask reader to exit */
		do {
			(void)kill(reader_pid, i);
			i = SIGKILL;		/* Demand reader exit */
			wait_pid = wait(&status);
		} while ((wait_pid != reader_pid) ||
			 ((! WIFEXITED(status)) && (! WIFSIGNALED(status))));

		fw_cmdexec_fail(method, WRITER_PROG, dirty);
		/*NOTREACHED*/
	}

	/*
	 * File descriptors in the writer. At this point, we still have:
	 *
	 *	0  - stdin
	 *	1  - stdout
	 *	2  - stderr
	 *	3  - input side of pipe (pipe_fd[0])
	 *	4  - output side of pipe (pipe_fd[1])
	 *
	 * After the closes, dup and open in the writer, we end up with:
	 *
	 *	0  - stdin
	 *	1  - output side of the pipe (pipe_fd[1])
	 *	2  - w_stderr file
	 *	3  - closed
	 *	4  - closed
	 */
	if (writer_pid == 0) {			/* Child */
		(void)close(1);		/* Close standard output */
		(void)dup(pipe_fd[1]);	/* stdout is now output side of pipe */
		(void)close(pipe_fd[0]);
		(void)close(pipe_fd[1]);

		(void)close(2);		/* Redirect standard error */
		w_stderr_fd = open(w_stderr, O_WRONLY|O_CREAT|O_TRUNC, 0666);
		if (w_stderr_fd != 2) {
			if (w_stderr_fd >= 0) {
				/*
				 * Who knows? Just leave stderr undefined
				 */
				(void)close(w_stderr_fd);
				(void)unlink(w_stderr);
			}
		}


		if (chdir(spooled_root) < 0) {
			/*
			 * Should not happen
			 */
			exit (WRITER_EXIT + 1);	/* Just return failure */
		}

		/*
		 * Start up the writer (find)
		 */
		WRITER();

		/*
		 * If we get here, the execl failed
		 */
		exit (WRITER_EXIT + 2);
	}
	writer_alive = TRUE;
	/* fprintf(stderr, "Writer pid %d\n", writer_pid); */

	/*
	 * Get here if both reader and writer started successfully
	 *
	 * Does this really have to be this complicated?
	 */
	(void)close(pipe_fd[0]);
	(void)close(pipe_fd[1]);

	while (writer_alive || reader_alive) {
		wait_pid = wait(&status);
		/* fprintf(stderr, "Wait returned status %x for pid %d\n",
			status, wait_pid); */
		if ((! WIFEXITED(status)) && (! WIFSIGNALED(status)))
			continue;
		if (wait_pid == writer_pid) {
			writer_alive = FALSE;
			writer_status = WEXITSTATUS(status);
		} else {
			if (wait_pid == reader_pid) {
				reader_alive = FALSE;
				reader_status = WEXITSTATUS(status);
			}
		}
	}

	/*
	 * OK, the two subprocesses are complete. Now we have to figure out if
	 * anything went wrong. The writer process, find, may return an error
	 * indication. The main thing that can go wrong with a find is if it
	 * tries to traverse a directory that it doesn't have permissions to
	 * read. Testing indicates that when this happens, find complains to
	 * standard error, but still returns a 0 status. So an indication of
	 * an error from find is simply having the size of the writer stderr
	 * capture file being non-zero.
	 *
	 * The reader process, cpio, is more complicated to deal with. On the
	 * one hand, the return status from cpio correctly indicates whether
	 * an error occurred in 255 times out of 256. If there were an exact
	 * multiple of 256 errors, cpio incorrectly returns a 0 exit status.
	 * OK, that's not so bad. But cpio also has the unfriendly behavior
	 * of ALWAYS writing a block count to stderr. It is a line that looks
	 * like:
	 *
	 *	12345 blocks
	 *
	 * Didn't these people read Kernighan and Pike? So if we consider a
	 * 10-digit number as being much much larger than could reasonably be
	 * expected in this diagnostic, a "normal" standard error would consist
	 * of 18 bytes maximum. So if the return status is 0, and standard
	 * error is 18 bytes or less, we assume it was a normal run and throw
	 * the standard error output away. If the return status is non-zero,
	 * or if stderr is larger than 18 bytes, we assume failure and copy
	 * the captured stderr to the real stderr. I repeat. Sigh.
	 */

#define		CPIO_MAXSTDERR	18

	w_stderr_size = path_size(w_stderr);
	r_stderr_size = path_size(r_stderr);

	if ((reader_status == 0) && (r_stderr_size <= CPIO_MAXSTDERR)) {
		r_stderr_size = 0;	/* The cpio went OK */
		if ((writer_status == 0) && (w_stderr_size == 0)) {
			/*
			 * Success. Delete the stderr temporary files, return
			 * to caller.
			 */
			(void)unlink(w_stderr);	
			(void)unlink(r_stderr);	
			return;
		}
	}
	/*
	 * Something went wrong. Sigh.
	 */
	if (r_stderr_size > 0) {
		dump_stderr(r_stderr);
	}
	(void)unlink(r_stderr);

	if (w_stderr_size > 0) {
		/*
		 * I suppose we should trim off the final line, but why bother?
		 */
		dump_stderr(w_stderr);
	}
	(void)unlink(w_stderr);
		
	/*
	 * Ought to explain what happened
	 */
	fw_partinstall_fail(method, client_root_path);
	/*NOTREACHED*/
}


/*
 * This routine takes a file in which stderr output has been captured, and
 * dumps it to the actual stderr
 */

#define		STDERR_BUFSZ	128

void
dump_stderr(
	char		*capture_file)	/* File name stderr was directed to */
{
	int		cap_fd;		/* File descriptor for capture file */
	char		dump_buf[STDERR_BUFSZ];	/* Read/write buffer */
	int		i;

	cap_fd = open(capture_file, O_RDONLY);
	if (cap_fd < 0)
		return;			/* Weird, but let's not make it fatal */
	
	while ((i = read(cap_fd, dump_buf, STDERR_BUFSZ)) > 0) {
		(void)write(2, dump_buf, i);
	}

	(void)close(cap_fd);

	return;
}
	
		
