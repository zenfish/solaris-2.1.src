#ident "@(#)filesys.c 1.7 92/08/28 SMI"

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

/*
 * This module contains subroutines to mount, unmount (currently unimplemented), 
 * share, and unshare a file system.  
 *
 * All of these may:
 *  a) do an operation right now, or 
 *  b) manipulate a file so the operation takes effect at the next reboot, or 
 *  c) both.  
 *
 * These subroutines are expected to be called directly by methods.  
 * They could also be called by "wrappers" thus making these functions 
 * available as methods.  These functions formerly existed as full-fledged
 * methods. They've been "demoted" to subroutines to improve performance.  
 */

#include <stdio.h>
#include <errno.h>
#include <admin/adm_fw.h>
#include <libintl.h>
#include "cl_system_parms.h"
#include "cl_system_errs.h"
#include "system_impl.h"
#include "db_entry.h"
#include <regexpr.h>
extern char *loc1, *loc2, *locs;


#define METHOD_NAME method_id

#define MOUNT		"mount"
#define UMOUNT		"umount"
#define SHARE		"share"
#define UNSHARE		"unshare"

#define DFSTAB		"/etc/dfs/dfstab"
#define	COLUMN_SEP	UFS_DEFAULT_COLUMN_SEP
#define	COMMENT_SEP	UFS_DEFAULT_COMMENT_SEP

/*
 * All these routines are available either as
 * subroutines or as methods.  Using them as
 * subroutines is faster, using them as methods
 * is more general.  
 *
 * If you use them as subroutines, adm_err_setf()
 * and adm_err_cleanup() may get called for you
 * whether or not you want them to be.  And the text
 * of any error message will appear to come from 
 * the invoking method rather than from the subroutine
 * itself.  If you use them as subroutines you
 * probably need to be running as 'root'.  
 *
 * These subroutines return 0 if successful, and the
 * relevant SYS_ERR_XXX if not.  (The returned value
 * in case of error is a duplicate of the value in
 * the caller's struct Adm_error:code.  The return code
 * is passed back explicitly as well as in the error
 * structure because the invoker may not have
 * easy access to its own struct Adm_error.)
 *
 * If the value these subroutines pass back is not 0,
 * then the invoker's entire struct Adm_error (e.g.
 * code, type, and *message) will have all been set.  
 * The invoker can either a) ignore the
 * error, or b) simply call return(ADM_FAILURE) knowing
 * that everything else is already set up.  
 *
 * Adm_error.cleanup is handled just a bit differently.
 * These subroutines will set it ADM_FAILDIRTY when
 * necessary, but will never set it ADM_FAILCLEAN.  
 * Invoking methods should set it ADM_FAILCLEAN to
 * start with.  If this subroutine failed cleanly,
 * cleanup will be unchaged.  If this subroutine failed
 * dirtily, the value will be set to ADM_FAILDIRTY.
 * By never explicitly setting cleanup to ADM_FAILCLEAN,
 * these subroutines avoid the possibility of overriding
 * a previous setting of ADM_FAILDIRTY that had already 
 * been done by the invoking method.  
 */

/*
 * All the string arguments to all these routines 
 * are unchanged by these routines.  So they should
 * be "const char *" instead of just "char *".
 * The reaon the're not currently declared that way is
 * that some of lower-level routines called
 * by these routines don't include the "const"
 * keyword in their declarations.  So adding "const"
 * to the declarations of these routines, although
 * "correct", causes compilation errors.  
 */

int
mountfs(char *resourcename, char *fsckdev,
    char *mountpt, char *fstype_in, char *fsckpass,
    char *automnt, char *options,
    char *takeeffect, char *vfstabname,
    const char * const method_id)
{
	char *mountcmd = NULL;
	char *umountcmd = NULL;
	char workbuffer[SYS_MAXLINELEN];
	char msgbuffer[SYS_MAXLINELEN];
	char flushbuffer[SYS_MINSTR];
	char fstype[SYS_MINSTR];
	int err, when;
	FILE *cmd_results;
	Col_list *clp = NULL;
	Column *colp;
	int failure_code = 0;

#ifdef DEBUG
printf("entering mountfs(");
printf("resourcename=\"%s\", ", resourcename ? resourcename : "(null)");
printf("fsckdev=\"%s\", ", fsckdev ? fsckdev : "(null)");
printf("mountpt=\"%s\", ", mountpt ? mountpt : "(null)");
printf("fstype_in=\"%s\", ", fstype_in ? fstype_in : "(null)");
printf("fsckpass=\"%s\", ", fsckpass ? fsckpass : "(null)");
printf("automnt=\"%s\", ", automnt ? automnt : "(null)");
printf("options=\"%s\", ", options ? options : "(null)");
printf("takeeffect=\"%s\", ", takeeffect ? takeeffect : "(null)");
printf("vfstabname=\"%s\", ", vfstabname ? vfstabname : "(null)");
printf("method_id=\"%s\")\n", method_id ? method_id : "(null)");
fflush(stdout);
#endif
	/* process input arguments */

	/* get the filesystem type */
	if (!fstype_in || !(*fstype_in))
		strcpy(fstype, DEF_FS_TYPE);
	else
		strcpy(fstype, fstype_in);

	/* get the hard device for fsck */
	if (!fsckdev || !(*fsckdev)) {
		if ((strcmp(fstype, DEF_DFS_TYPE)) == 0) {
			/*
			 * not provided by caller,
			 * but we know a default we can use
			 */
			fsckdev = DEF_MNT_OPT;
		} else {
			/*
			 * not provided by caller,
			 * and we can't provide a default either
			 */
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
			    METHOD_NAME, SYS_FSCKDEV_PAR);
			return(SYS_ERR_REQ_PAR);
		}
	}

	/* get an optional string of options */
	if (!options || !(*options)) {
		if ((strcmp(fstype, DEF_DFS_TYPE)) == 0)
			options = DEF_NFSOPTION;
		else
			options = DEF_OPTION;
	}

	/* get an optional number for fsck pass */
	if (!fsckpass || !(*fsckpass)) {
		if ((strcmp(fstype, DEF_DFS_TYPE)) == 0)
			fsckpass = DEF_MNT_OPT;
		else
			fsckpass = DEF_FSCKPASS;
	}

	/* get whether or not to mount this device during init stage 3 */
	if (!automnt || !(*automnt))
		automnt = DEF_AUTOMNT;

	/* get the name of the filesystem/directory to be mounted */
	if (!resourcename ||
	    ((strcmp(resourcename, "") == 0) ||
	    (strcmp(resourcename, MINUS) == 0))) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, SYS_RESOURCE_PAR);
		return(SYS_ERR_REQ_PAR);
	}

	/* get the mount point */
	if (!mountpt ||
	    ((strcmp(mountpt, "") == 0) ||
	    (strcmp(mountpt, MINUS) == 0))) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, MOUNTPT_PAR);
		return(SYS_ERR_REQ_PAR);
	}

	/*
	 * get the value for when this should take effect
	 * - default is "nowandboot"
	 */
	if (!takeeffect || !(*takeeffect))
		takeeffect = SYS_TE_NOWANDBOOT;
	if (strcmp(takeeffect, SYS_TE_NOW) == 0)
		when = SYS_TE_NOW_BIT;
	else if (strcmp(takeeffect, SYS_TE_BOOT) == 0)
		when = SYS_TE_BOOT_BIT;
	else if (strcmp(takeeffect, SYS_TE_NOWANDBOOT) == 0)
		when = SYS_TE_NOWANDBOOT_BITS;
	else {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_BAD_VAL),
		    METHOD_NAME, takeeffect, SYS_TAKEEFFECT_PAR);
		return(SYS_ERR_BAD_VAL);
	}

	/*
	 * get the name of the vfstab to edit (could be diskless
	 * client's vfstab, so we have to make this an optional arg)
	 */
	if (!vfstabname || !(*vfstabname))
		vfstabname = DEF_VFSTAB;

	/* end of input parameter parsing */

	/* beginning of actual execution */

try_again:
#ifdef DEBUG
printf("just went by label try_again:\n");
fflush(stdout);
#endif

	if (when & SYS_TE_NOW_BIT) {
		/*
		 * Create a mount command for execution
		 */
		if (strlen(options) == 0)
			sprintf(workbuffer, "(%s -F %s %s %s) 2>&1",
			    MOUNT, fstype, resourcename, mountpt);
		else
			sprintf(workbuffer, "(%s -F %s -o %s %s %s) 2>&1",
			    MOUNT, fstype, options, resourcename, mountpt);
		mountcmd = strdup(workbuffer);
		/*
		 * if the mount command is successful, but the subroutine to
		 * update /etc/vfstab fails, then we need to umount the
		 * specified pathname in order to return with FailClean status.
		 * Create the umount command now, just in case:
		 */
		sprintf(workbuffer, "%s %s >/dev/null 2>&1", UMOUNT, mountpt);
		umountcmd = strdup(workbuffer);

#ifdef DEBUG
printf("going to call popen(\"%s\", \"r\")\n", mountcmd);
printf("backout command is \"%s\"\n", umountcmd);
fflush(stdout);
#endif
		if ((cmd_results = popen(mountcmd, "r")) == NULL) { 
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_MOUNT_FAILED),
			    METHOD_NAME, MOUNT, resourcename, "");
			failure_code = SYS_ERR_MOUNT_FAILED;
			goto mount_now_done;
		}
		if (fgets(msgbuffer, sizeof(msgbuffer), cmd_results)) {
			/* 
			 * a message was output by the mount command,
			 * which means it detected some error
			 *
			 * let the system command complete
			 */
			while (fgets(flushbuffer, sizeof(flushbuffer),
			    cmd_results));
			/*
			 * pass the message back to our invoker
			 */
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_MOUNT_FAILED),
			    METHOD_NAME, MOUNT, resourcename, msgbuffer);
			failure_code = SYS_ERR_MOUNT_FAILED;
			goto mount_now_done;
		}
	mount_now_done:
		if (failure_code == 0) {
			/* successful so far */
			if (mountcmd)
					free(mountcmd);
		} else {
			/* failed already, give up */
			if (mountcmd)
					free(mountcmd);
			if (umountcmd)
					free(umountcmd);
			/*
			 * in some cases retry for other file system type
			 */
#ifdef DEBUG
printf("command failed, going to check if we should do it again\n");
printf("before changing any values, fstype=\"%s\", options=\"%s\"\n", fstype, options);
fflush(stdout);
#endif
			if ((strcmp(fstype, SYS_VAL_FS_TYPE_HSFS) == 0)
			    && (strstr(options, SYS_DEF_ROOPTION) != NULL)) { 
				/* change fstype and try again */
				strcpy(fstype, SYS_VAL_FS_TYPE_UFS);
				failure_code = 0;	/* give ourselves another chance */
				goto try_again;
			}

			return(failure_code);
		}
	}

	if (when & SYS_TE_BOOT_BIT) {
		/*
		 * Now, want to add/replace this entry into the /etc/vfstab
		 * database. Need to properly format data for the
		 * replace_db_entry() call
		 */

		if (new_col_list(&clp, COLUMN_SEP, COMMENT_SEP, NULL) != 0) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_NO_MEMORY),
			    METHOD_NAME);
			failure_code = SYS_ERR_NO_MEMORY;
			goto mount_boot_done;
		}
		if ((resourcename == NULL) || (strlen(resourcename) == 0))
			resourcename = MINUS;
		if (new_column(clp, UFS_VFSTAB_RESOURCE_COL, 
		      UFS_VFSTAB_RESOURCE_COL, UFS_VFSTAB_RESOURCE_COL, 
		      resourcename, resourcename, DBE_CASE_SENSITIVE) != 0) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_NO_MEMORY),
			    METHOD_NAME);
			failure_code = SYS_ERR_NO_MEMORY;
			goto mount_boot_done;
		}
		if ((fsckdev == NULL) || (strlen(fsckdev) == 0))
			fsckdev = MINUS;
		if (new_column(clp, UFS_VFSTAB_FSCKDEV_COL, 
		      UFS_VFSTAB_FSCKDEV_COL, UFS_VFSTAB_FSCKDEV_COL, 
		      NULL, fsckdev, DBE_CASE_SENSITIVE) != 0) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_NO_MEMORY),
			    METHOD_NAME);
			failure_code = SYS_ERR_NO_MEMORY;
			goto mount_boot_done;
		}
		if ((mountpt == NULL) || (strlen(mountpt) == 0))
			mountpt = MINUS;
		if (new_column(clp, UFS_VFSTAB_MOUNTPT_COL, 
		      UFS_VFSTAB_MOUNTPT_COL, UFS_VFSTAB_MOUNTPT_COL, 
		      NULL, mountpt, DBE_CASE_SENSITIVE) != 0) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_NO_MEMORY),
			    METHOD_NAME);
			failure_code = SYS_ERR_NO_MEMORY;
			goto mount_boot_done;
		}
		if ((fstype == NULL) || (strlen(fstype) == 0))
			strcpy(fstype, MINUS);
		if (new_column(clp, UFS_VFSTAB_FSTYPE_COL, 
		      UFS_VFSTAB_FSTYPE_COL, UFS_VFSTAB_FSTYPE_COL, 
		      NULL, fstype, DBE_CASE_SENSITIVE) != 0) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_NO_MEMORY),
			    METHOD_NAME);
			failure_code = SYS_ERR_NO_MEMORY;
			goto mount_boot_done;
		}
		if ((fsckpass == NULL) || (strlen(fsckpass) == 0))
			fsckpass = MINUS;
		if (new_column(clp, UFS_VFSTAB_FSCKPASS_COL, 
		      UFS_VFSTAB_FSCKPASS_COL, UFS_VFSTAB_FSCKPASS_COL, 
		      NULL, fsckpass, DBE_CASE_SENSITIVE) != 0) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_NO_MEMORY),
			    METHOD_NAME);
			failure_code = SYS_ERR_NO_MEMORY;
			goto mount_boot_done;
		}
		if ((automnt == NULL) || (strlen(automnt) == 0))
			automnt = MINUS;
		if (new_column(clp, UFS_VFSTAB_AUTOMNT_COL, 
		      UFS_VFSTAB_AUTOMNT_COL, UFS_VFSTAB_AUTOMNT_COL, 
		      NULL, automnt, DBE_CASE_SENSITIVE) != 0) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_NO_MEMORY),
			    METHOD_NAME);
			failure_code = SYS_ERR_NO_MEMORY;
			goto mount_boot_done;
		}
		if ((options == NULL) || (strlen(options) == 0))
			options = MINUS;
		if (new_column(clp, UFS_VFSTAB_OPTIONS_COL, 
		      UFS_VFSTAB_OPTIONS_COL, UFS_VFSTAB_OPTIONS_COL, 
		      NULL, options, DBE_CASE_SENSITIVE) != 0) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_NO_MEMORY),
			    METHOD_NAME);
			failure_code = SYS_ERR_NO_MEMORY;
			goto mount_boot_done;
		}
		if ((err = replace_db_entry(vfstabname, clp, DBE_ADD_OVERWRITE))
		    != 0) {
			switch (err) {
			case -ETXTBSY:
				sprintf(msgbuffer, SYSTEM_MSGS(SYS_ERR_DB_BUSY),
				    "", vfstabname);
				break;
			case -ENOENT:
				sprintf(msgbuffer, SYSTEM_MSGS(SYS_ERR_NO_ENTRY),
				    "", resourcename, vfstabname);
				break;
			default:
				sprintf(msgbuffer, ": %s",
				    strerror((err > 0) ? err : -err));
				break;
			}
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_UPDATING_TABLE_REASON),
			    METHOD_NAME, resourcename, vfstabname, msgbuffer);
			failure_code = SYS_ERR_UPDATING_TABLE;
			goto mount_boot_done;
		}
	mount_boot_done:
		if (clp)
			free_col_list(&clp);
		if (failure_code != 0) {
			/* we failed, clean up and give up */
			if (umountcmd) {
				/*
				 * the 'now' part already did something and
				 * left us an "undo" command for reversing it -
				 * execute it, set FAILDIRTY if necessary,
				 * and finally free it
				 */
				if (system(umountcmd) != 0)
					adm_err_cleanup(ADM_NOCATS,
					    ADM_FAILDIRTY);
				free(umountcmd);
			}
			return(failure_code);
		}
	}

	return(0);
}

static int
enable_nfs_file_serving(const char * const method_id)
{
/*
 * If no files were shared when the server booted,
 * the NFS serving daemons may not be running.
 * Start them up right now so we can use them right away.
 *
 * This is needed for any kind of client that mounts
 * anything over the net, which means diskless, dataless,
 * and anything with remote install privileges. 
 *
 * Note that this routine does _not_ check for
 * inappropriate calls and will start up NFS file sharing
 * even if you call it in a situation (ex: diskfull without
 * remote install privileges) where it isn't necessary.
 */
	int err;
	int daemon_running;
	char *tempstr;
	char minibuffer[SYS_MINSTR];
	int mountd_pid, nfsd_pid;

	/*
	 * Check to make sure the mount daemon is running
	 */

#ifdef DEBUG
fflush(stdout);
printf("checking for mountd, ");
fflush(stdout);
#endif
	/*
	 * enable daemon if it's been disabled so 
	 * we can start it either right below or at
	 * next boot time
	 */
	rename(SYS_MOUNTD_FULLPATH_MINUS, SYS_MOUNTD_FULLPATH);

	daemon_running = check_daemon(SYS_MOUNTD, &mountd_pid);
#ifdef DEBUG
fflush(stdout);
printf("rc = %d, pid = %d, ", daemon_running, mountd_pid);
fflush(stdout);
#endif
	if (daemon_running == SYS_RET_NODAEMON) {
#ifdef DEBUG
fflush(stdout);
printf("will start mountd, ");
fflush(stdout);
#endif
		/*
		 * no mount daemon currently running
		 *
		 * start it now for immediate use
		 */
		if ((err = start_daemon(SYS_MOUNTD_FULLPATH, (char *)NULL))
		    != 0) {
			tempstr = strerror(err);
			if (!tempstr) {
				sprintf(minibuffer, "%d", err);
				tempstr = minibuffer;
			}
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_DAEMON_FAILED),
			    method_id, SYS_MOUNTD_FULLPATH, tempstr);
			return(SYS_ERR_DAEMON_FAILED);
		}
	}
#ifdef DEBUG
fflush(stdout);
printf("finished with mountd\n");
fflush(stdout);
#endif

	/*
	 * Check to make sure the nfs daemons are running
	 */

#ifdef DEBUG
fflush(stdout);
printf("checking for nfsds, ");
fflush(stdout);
#endif
	/*
	 * enable daemon if it's been disabled so 
	 * we can start it either right below or at
	 * next boot time
	 */
	rename(SYS_NFSD_FULLPATH_MINUS, SYS_NFSD_FULLPATH);

	daemon_running = check_daemon(SYS_NFSD, &nfsd_pid);
#ifdef DEBUG
fflush(stdout);
printf("rc = %d, pid = %d, ", daemon_running, nfsd_pid);
fflush(stdout);
#endif
	if (daemon_running == SYS_RET_NODAEMON) {
#ifdef DEBUG
fflush(stdout);
printf("will start nfsds, ");
fflush(stdout);
#endif
		/*
		 * no nfs daemons currently running
		 *
		 * start it now for immediate use
		 */
		if ((err = start_daemon(SYS_NFSD_FULLPATH, SYS_NFSD_ARG))
		    != 0) {
			tempstr = strerror(err);
			if (!tempstr) {
				sprintf(minibuffer, "%d", err);
				tempstr = minibuffer;
			}
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_DAEMON_FAILED),
			    method_id, SYS_NFSD_FULLPATH, tempstr);
			return(SYS_ERR_DAEMON_FAILED);
		}
	}
#ifdef DEBUG
fflush(stdout);
printf("finished with nfsdn\n");
fflush(stdout);
#endif

}

int
sharefs(char *dfstype, char *options,
    char *description, char *pathname, 
    char *takeeffect, const char * const method_id)
{
	char *sharecmd = NULL;
	char *unsharecmd = NULL;
	char workbuffer[SYS_MAXLINELEN];
	char msgbuffer[SYS_MAXLINELEN];
	char flushbuffer[SYS_MINSTR];
	Col_list *re_sharecmd = NULL;
	int columns;
	int err, when;
	Adm_arg *argp;
	FILE *cmd_results;
	char matchstring[SYS_MAXLINELEN];
	int failure_code = 0;

	/* parse parameters from command line */

	/* get the distributed filesystem type */
	if (!dfstype || !(*dfstype))
		dfstype = DEF_DFS_TYPE;
	if (strcmp(dfstype, DEF_DFS_TYPE) != 0) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_ONLY_NFS),
		    METHOD_NAME, DEF_DFS_TYPE);
		return(SYS_ERR_ONLY_NFS);
	}

	/* get an optional string of options */
	if (!options || !(*options))
		options = DEF_OPTION;

	/* get an optional description */
	if (!description || !(*description))
		description = "";

	/* get the pathname of the filesystem/directory to be shared */
	if (!pathname || !(*pathname)) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, SYS_PATHNAME_PAR);
		return(SYS_ERR_REQ_PAR);
	}

	/*
	 * get the value for when this should take effect
	 * - default is "nowandboot"
	 */
	if (!takeeffect || !(*takeeffect))
		takeeffect = SYS_TE_NOWANDBOOT;
	if (strcmp(takeeffect, SYS_TE_NOW) == 0)
		when = SYS_TE_NOW_BIT;
	else if (strcmp(takeeffect, SYS_TE_BOOT) == 0)
		when = SYS_TE_BOOT_BIT;
	else if (strcmp(takeeffect, SYS_TE_NOWANDBOOT) == 0)
		when = SYS_TE_NOWANDBOOT_BITS;
	else {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_BAD_VAL),
		    METHOD_NAME, takeeffect, SYS_TAKEEFFECT_PAR);
		return(SYS_ERR_BAD_VAL);
	}

	/* end of input parameter parsing */

	/* beginning of actual execution */

	/*
	 * end of setup section, now perform the requested operations
	 *
	 * from here on:
	 * - failclean is NOT assumed,
	 *	rather FAILDIRTY if both times attempted but only one
	 *	succeeded and the other couldn't be reversed, 
	 *	otherwise leave code unchanged (probably but
	 *	not necessarily failclean)
	 *
	 * if the 'now' part fails, we exit immediately without
	 *  attempting the 'boot' part
	 * if the 'now' part succeeds but then the 'boot' part 
	 *  fails, we try to undo the 'now' part
	 */

	if (when & SYS_TE_NOW_BIT) {
		/*
		 * Create a share command for execution
		 */
		if (strcmp(description, "") == 0)  /* description provided? */
			sprintf(workbuffer, "(%s -F %s -o %s %s) 2>&1",
			    SHARE, dfstype, options, pathname);
		else
			sprintf(workbuffer, "(%s -F %s -o %s -d %s %s) 2>&1",
			    SHARE, dfstype, options, description, pathname);
		sharecmd = strdup(workbuffer);
		/*
		 * if the share command is successful, but the subroutine to
		 * update /etc/dfs/dfstab fails, then we need to unshare the
		 * specified pathname in order to exit with FailClean status.
		 * Create the unshare command now, just in case:
		 */
		sprintf(workbuffer, "%s -F %s %s >/dev/null 2>&1",
		    UNSHARE, dfstype, pathname);
		unsharecmd = strdup(workbuffer);

		if ((cmd_results = popen(sharecmd, "r")) == NULL) { 
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_SHARE_FAILED),
			    METHOD_NAME, SHARE, pathname, "");
			failure_code = SYS_ERR_SHARE_FAILED;
			goto share_now_done;
		}
		if (fgets(msgbuffer, sizeof(msgbuffer), cmd_results)) {
			/* 
			 * a message was output by the share command,
			 * which means it detected some error
			 *
			 * let the system command complete
			 */
			while (fgets(flushbuffer, sizeof(flushbuffer),
			    cmd_results));
			/*
			 * pass the message back to our invoker
			 */
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_SHARE_FAILED),
			    METHOD_NAME, SHARE, pathname, msgbuffer);
			/*
			 * examine the message, 
			 * it may be okay to proceed as though 
			 * the share succeeded
			 *
			 * this won't work in many circumstances
			 * (share command changed, different language, etc.)
			 * it's included here to ease casual testing
			 * and development, not as something that
			 * production use should rely on
			 */
			compile("parent.*already.*shared",
			    matchstring, (matchstring + sizeof(matchstring)));
			err = step(msgbuffer, matchstring);
			if (err == 0)	/* no match */
				failure_code = SYS_ERR_SHARE_FAILED;
				goto share_now_done;
		}
	share_now_done:
		if (failure_code == 0) {
			/* successful so far */
			if (sharecmd)
					free(sharecmd);
			enable_nfs_file_serving(METHOD_NAME);
			/*
			 * if it fails, this routine will set the error
			 * return code and message and return() itself,
			 * so there's no need for us to check it's return 
			 *
			 * this routine is expected to actually do something
			 * very seldom and to fail even more seldom 
			 * (if it does fail, the cleanup code may still
			 * say FAILCLEAN even though a useless "share"
			 * command was executed and never reversed)
			 */
		} else {
			/* failed already, give up */
			if (sharecmd)
					free(sharecmd);
			if (unsharecmd)
					free(unsharecmd);
			return(failure_code);
		}
	}

	if (when & SYS_TE_BOOT_BIT) {
		/*
		 * Create a share command very similar to the one we
		 * execute right now - add this share command to the dfstab file
		 * using db_entry structures 
		 */
		
		if (new_col_list(&re_sharecmd, " \t",
		    strlen(description) ? "#" : NULL,
		    strlen(description) ? description : NULL) != 0) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_NO_MEMORY),
			    METHOD_NAME);
			failure_code = SYS_ERR_NO_MEMORY;
			goto share_boot_done;
		}
		columns = 0;
		if (new_column(re_sharecmd, columns++, 0, 0,
		    SHARE, SHARE, DBE_CASE_SENSITIVE) != 0) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_NO_MEMORY),
			    METHOD_NAME);
			failure_code = SYS_ERR_NO_MEMORY;
			goto share_boot_done;
		}
		if (strlen(dfstype)) {
			if (new_column(re_sharecmd, columns++, 1, 1,
			    "-F", "-F", DBE_CASE_SENSITIVE) != 0) {
				adm_err_setf(ADM_NOCATS,
				    SYS_CODE_AND_MSG(SYS_ERR_NO_MEMORY),
				    METHOD_NAME);
				failure_code = SYS_ERR_NO_MEMORY;
				goto share_boot_done;
			}
			if (new_column(re_sharecmd, columns++, 2, 2,
			    dfstype, dfstype, DBE_CASE_SENSITIVE) != 0) {
				adm_err_setf(ADM_NOCATS,
				    SYS_CODE_AND_MSG(SYS_ERR_NO_MEMORY),
				    METHOD_NAME);
				failure_code = SYS_ERR_NO_MEMORY;
				goto share_boot_done;
			}
		}
		if (strlen(options)) {
			if (new_column(re_sharecmd, columns++, 1, 3,
			    NULL, "-o", DBE_CASE_SENSITIVE) != 0) {
				adm_err_setf(ADM_NOCATS,
				    SYS_CODE_AND_MSG(SYS_ERR_NO_MEMORY),
				    METHOD_NAME);
				failure_code = SYS_ERR_NO_MEMORY;
				goto share_boot_done;
			}
			if (new_column(re_sharecmd, columns++, 2, 4,
			    NULL, options, DBE_CASE_SENSITIVE) != 0) {
				adm_err_setf(ADM_NOCATS,
				    SYS_CODE_AND_MSG(SYS_ERR_NO_MEMORY),
				    METHOD_NAME);
				failure_code = SYS_ERR_NO_MEMORY;
				goto share_boot_done;
			}
		}
		if (strlen(description)) {
			if (new_column(re_sharecmd, columns++, 1, 5,
			    NULL, "-d", DBE_CASE_SENSITIVE) != 0) {
				adm_err_setf(ADM_NOCATS,
				    SYS_CODE_AND_MSG(SYS_ERR_NO_MEMORY),
				    METHOD_NAME);
				failure_code = SYS_ERR_NO_MEMORY;
				goto share_boot_done;
			}
			if (new_column(re_sharecmd, columns++, 2, 6,
			    NULL, description, DBE_CASE_SENSITIVE) != 0) {
				adm_err_setf(ADM_NOCATS,
				    SYS_CODE_AND_MSG(SYS_ERR_NO_MEMORY),
				    METHOD_NAME);
				failure_code = SYS_ERR_NO_MEMORY;
				goto share_boot_done;
			}
		}
		if (new_column(re_sharecmd, columns++, 1, 7,
		    pathname, pathname, DBE_CASE_SENSITIVE) != 0) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_NO_MEMORY),
			    METHOD_NAME);
			failure_code = SYS_ERR_NO_MEMORY;
			goto share_boot_done;
		}
		/*
		 * Bug 1083791: We want the db routines to continue
		 * processing the entry, if a partial match is
		 * found in the file. In other words, we only want
		 * to overwrite existing entries if they exactly
		 * match each and every column provided.
		 * (Specify this behaviour via IGNORE_MIX_MATCH flag.)
		 */
		if ((err = replace_db_entry(DFSTAB, re_sharecmd,
		    DBE_ADD_OVERWRITE|DBE_IGNORE_MIX_MATCH)) != 0) {
			switch (err) {
			case -ETXTBSY:
				sprintf(msgbuffer, SYSTEM_MSGS(SYS_ERR_DB_BUSY),
				    "", DFSTAB);
				break;
			case -ENOENT:
				sprintf(msgbuffer, SYSTEM_MSGS(SYS_ERR_NO_ENTRY),
				    "", pathname, DFSTAB);
				break;
			default:
				sprintf(msgbuffer, ": %s",
				    strerror((err > 0) ? err : -err));
				break;
			}
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_UPDATING_TABLE_REASON),
			    METHOD_NAME, pathname, DFSTAB, msgbuffer);
			failure_code = SYS_ERR_UPDATING_TABLE;
			goto share_boot_done;
		}
	share_boot_done:
		if (re_sharecmd)
			free_col_list(&re_sharecmd);
		if (failure_code != 0) {
			/* we failed, clean up and give up */
			if (unsharecmd) {
				/*
				 * the 'now' part already did something and
				 * left us an "undo" command for reversing it -
				 * execute it, set FAILDIRTY if necessary,
				 * and finally free it
				 */
				if (system(unsharecmd) != 0)
					adm_err_cleanup(ADM_NOCATS,
					    ADM_FAILDIRTY);
				free(unsharecmd);
			}
			return(failure_code);
		}
	}

	return(0);
}

int 
unsharefs(char *dfstype, char *pathname, char *hostname, 
    char *takeeffect, const char * const method_id)
{
	char *unsharecmd = NULL;
	char workbuffer[SYS_MAXLINELEN];
	char msgbuffer[SYS_MAXLINELEN];
	char flushbuffer[SYS_MINSTR];
	char matchstring[SYS_MAXLINELEN];
	Col_list *re_unsharecmd = NULL;
	int columns;
	int err, when;
	Adm_arg *argp;
	FILE *cmd_results;
	int attempts, failures;
	int failure_code;

	/* parse parameters from command line */

	/* get the distributed filesystem type */
	if (!dfstype || !(*dfstype))
		dfstype = DEF_DFS_TYPE;
	if (strcmp(dfstype, DEF_DFS_TYPE) != 0) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_ONLY_NFS),
		    METHOD_NAME, DEF_DFS_TYPE);
		return(SYS_ERR_ONLY_NFS);
	}

	/* get the pathname of the filesystem/directory to be unshared */
	if (!pathname || !(*pathname)) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, SYS_PATHNAME_PAR);
		return(SYS_ERR_REQ_PAR);
	}

	/*
	 * get the value for when this should take effect
	 * - default is "nowandboot"
	 */
	if (!takeeffect || !(*takeeffect))
		takeeffect = SYS_TE_NOWANDBOOT;
	if (strcmp(takeeffect, SYS_TE_NOW) == 0)
		when = SYS_TE_NOW_BIT;
	else if (strcmp(takeeffect, SYS_TE_BOOT) == 0)
		when = SYS_TE_BOOT_BIT;
	else if (strcmp(takeeffect, SYS_TE_NOWANDBOOT) == 0)
		when = SYS_TE_NOWANDBOOT_BITS;
	else {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_BAD_VAL),
		    METHOD_NAME, takeeffect, SYS_TAKEEFFECT_PAR);
		return(SYS_ERR_BAD_VAL);
	}

	/*
	 * Get optional parameter restricting this command to
	 * a specific host
	 */
	if (!hostname || !(*hostname))
		hostname = "";


	/* end of input parameter parsing */

	/* beginning of actual execution */

	/*
	 * Set up the matchstring for the one specified host
	 * in case it's needed
	 * it may be used by either TE_NOW or TE_BOOT or both,
	 * so we set it up outside the conditionals
	 */
	if (strlen(hostname) != 0) {
		sprintf(workbuffer, "=%s\\>", hostname);
		compile(workbuffer, matchstring,
		    (matchstring + sizeof(matchstring)));
	} else {
		strcpy(matchstring, "");
	}

	/*
	 * end of setup section, now perform the requested operations
	 *
	 * from here on:
	 * - failclean is NOT assumed,
	 *	rather FAILDIRTY if both times attempted but only one
	 *	succeeded, otherwise leave code unchanged (probably but
	 *	not necessarily failclean)
	 * - exit code is stored rather than exiting immediately
	 *	(so 'now' and 'boot' can both try to perform the request
	 *	even if the other one fails)
	 *	(this is different from sharefs() which does the 'now'
	 *	first then if the 'boot' fails goes back and undoes
	 *	the 'now' - reason: we don't have enough information
	 *	to undo the 'now')
	 *
	 * error message and code returned to invoker on failure will
	 * reflect the last failure only -- messages and codes from earlier
	 * failures will be lost
	 */
	failures = attempts = 0;

	if (when & SYS_TE_NOW_BIT) {
		++attempts;
		/*
		 * Create the unshare command now:
		 */
		sprintf(workbuffer, "(%s -F %s %s) 2>&1",
		    UNSHARE, dfstype, pathname);
		unsharecmd = strdup(workbuffer);

		if (strlen(hostname) != 0) {
			/* be sure this only affects specified host */
			/* first get relevant current share */
			cmd_results = popen("share", "r");
			while (fgets(msgbuffer, sizeof (msgbuffer),
			    cmd_results) != NULL) {
				if (strstr(msgbuffer, pathname) != NULL)
					break;
			}
			while (fgets(flushbuffer, sizeof (flushbuffer),
			    cmd_results) != NULL);
			if ((strstr(msgbuffer, pathname) != NULL) &&
			    ((step(msgbuffer, matchstring) == 0) ||
			    (*loc2 == ':'))) {
				adm_err_setf(ADM_NOCATS,
				    SYS_CODE_AND_MSG(SYS_ERR_OTHER_HOSTS),
				    METHOD_NAME,
				    UNSHARE, pathname, hostname);
				failure_code = SYS_ERR_OTHER_HOSTS;
				++failures;
				goto unshare_now_done;
			}
		}
		if ((cmd_results = popen(unsharecmd, "r")) == NULL) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_SHARE_FAILED),
			    METHOD_NAME, UNSHARE, pathname, "");
			failure_code = SYS_ERR_SHARE_FAILED;
			++failures;
		} else {
			if (fgets(msgbuffer, sizeof (msgbuffer),
			    cmd_results)) {
				/*
				 * a message was output by the unshare command,
				 * which means it detected some error
				 *
				 * let the system command complete
				 */
				while (fgets(flushbuffer, sizeof (flushbuffer),
				    cmd_results));
				/*
				 * pass the message back to our invoker
				 */
				adm_err_setf(ADM_NOCATS,
				    SYS_CODE_AND_MSG(SYS_ERR_SHARE_FAILED),
				    METHOD_NAME, UNSHARE, pathname, msgbuffer);
				failure_code = SYS_ERR_SHARE_FAILED;
				++failures;
			}
		}
	unshare_now_done:
		if (unsharecmd)
			free(unsharecmd);
	}

	if (when & SYS_TE_BOOT_BIT) {
		++attempts;
		/*
		 * Create a share command for removing a possibly existing
		 * re-share command from the dfstab file
		 * using db_entry structures
		 */
		if (new_col_list(&re_unsharecmd, " \t", NULL, NULL != 0)) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_NO_MEMORY),
			    METHOD_NAME);
			failure_code = SYS_ERR_NO_MEMORY;
			++failures;
			goto unshare_boot_done;
		}
		columns = 0;
		if (new_column(re_unsharecmd, columns++, 0, 0,
		    SHARE, NULL, DBE_CASE_SENSITIVE) != 0) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_NO_MEMORY),
			    METHOD_NAME);
			failure_code = SYS_ERR_NO_MEMORY;
			++failures;
			goto unshare_boot_done;
		}
		if (strlen(dfstype)) {
			if (new_column(re_unsharecmd, columns++, 1, 1,
			    "-F", NULL, DBE_CASE_SENSITIVE) != 0) {
				adm_err_setf(ADM_NOCATS,
				    SYS_CODE_AND_MSG(SYS_ERR_NO_MEMORY),
				    METHOD_NAME);
				failure_code = SYS_ERR_NO_MEMORY;
				++failures;
				goto unshare_boot_done;
			}
			if (new_column(re_unsharecmd, columns++, 2, 2,
			    dfstype, dfstype, DBE_CASE_SENSITIVE) != 0) {
				adm_err_setf(ADM_NOCATS,
				    SYS_CODE_AND_MSG(SYS_ERR_NO_MEMORY),
				    METHOD_NAME);
				failure_code = SYS_ERR_NO_MEMORY;
				++failures;
				goto unshare_boot_done;
			}
		}
		if (new_column(re_unsharecmd, columns++, 1, 7,
		    pathname, NULL, DBE_CASE_SENSITIVE) != 0) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_NO_MEMORY),
			    METHOD_NAME);
			failure_code = SYS_ERR_NO_MEMORY;
			++failures;
			goto unshare_boot_done;
		}
		if (strlen(hostname) != 0) {
			/* be sure this only affects specified host */
			/* first get relevant current share boot entry */
			get_db_entry(DFSTAB, re_unsharecmd,
			    msgbuffer, sizeof (msgbuffer));
			if ((strstr(msgbuffer, pathname) != NULL) &&
			    ((step(msgbuffer, matchstring) == 0) ||
			    (*loc2 == ':'))) {
				adm_err_setf(ADM_NOCATS,
				    SYS_CODE_AND_MSG(SYS_ERR_OTHER_HOSTS),
				    METHOD_NAME,
				    UNSHARE, pathname, hostname);
				failure_code = SYS_ERR_OTHER_HOSTS;
				++failures;
				goto unshare_boot_done;
			}
		}
		if ((err = remove_db_entry(DFSTAB, re_unsharecmd)) != 0) {
			switch (err) {
			case -ETXTBSY:
				sprintf(msgbuffer, SYSTEM_MSGS(SYS_ERR_DB_BUSY),
				    "", DFSTAB);
				break;
			case -ENOENT:
				sprintf(msgbuffer, SYSTEM_MSGS(SYS_ERR_NO_ENTRY),
				    "", pathname, DFSTAB);
				break;
			default:
				sprintf(msgbuffer, ": %s",
				    strerror((err > 0) ? err : -err));
				break;
			}
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_UPDATING_TABLE_REASON),
			    METHOD_NAME, pathname, DFSTAB, msgbuffer);
			failure_code = SYS_ERR_UPDATING_TABLE;
			++failures;
			goto unshare_boot_done;
		}
	unshare_boot_done:
		if (re_unsharecmd)
			free_col_list(&re_unsharecmd);
	}

	if (failures == 0) {
		return(0);
	} else {
		/* some failures */
		if (failures != attempts)
			adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
		return(failure_code);
	}
}
