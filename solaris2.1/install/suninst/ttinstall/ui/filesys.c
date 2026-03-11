/*
 * Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved. Sun
 * considers its source code as an unpublished, proprietary trade secret, and
 * it is available only under strict license provisions.  This copyright
 * notice is placed here only to protect Sun in the event the source is
 * deemed a published work.  Dissassembly, decompilation, or other means of
 * reducing the object code to human readable form is prohibited by the
 * license agreement under which this code is provided to the user or company
 * in possession of this copy.
 * 
 * RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the Government
 * is subject to restrictions as set forth in subparagraph (c)(1)(ii) of the
 * Rights in Technical Data and Computer Software clause at DFARS 52.227-7013
 * and in similar clauses in the FAR and NASA FAR Supplement.
 */

#ifndef lint
#ident "@(#)filesys.c 1.12 92/09/16"
#endif

#include <sys/types.h>
#include <sys/param.h>
#include "install.h"
#include "filesys.h"
#include "disk.h"

#define DSK_OVERHEAD .15

/*
 * declaration for the disk function which tells how large a partition is
 * currently allocated for a filesystem
 * 
 * returns a long int...
 */
extern daddr_t  mnt_pnt_size();

/*
 * exported variables
 * 
 * an array of LocalFS structures defining the names, space required and
 * err-code returned from filesys_ok, for the filesystems we're interested in
 * (see filesys.h)
 */
LocalFS         lfs[N_LOCAL_FS] = {
    {"/",            0, 0, 0, ROOT_TOO_SMALL},	        /* ROOT_FS      */
    {"/usr",         0, 0, 0, USR_TOO_SMALL},	        /* USR_FS       */
    {"/usr/openwin", 0, 0, 0, USR_OWN_TOO_SMALL},	/* USR_OWN_FS   */
    {"/opt",         0, 0, 0, OPT_TOO_SMALL},	        /* OPT_FS       */
    {"swap",         0, 0, 0, NO_SWAP},	                /* SWAP_FS      */
    {"/var",         0, 0, 0, 0},	                /* VAR_FS       */
    {"/export/exec", 0, 0, 0, EXPORT_EXEC_TOO_SMALL},	/* EXP_EXEC_FS  */
    {"/export/swap", 0, 0, 0, EXPORT_SWAP_TOO_SMALL},	/* EXP_SWAP_FS  */
    {"/export/root", 0, 0, 0, EXPORT_ROOT_TOO_SMALL},	/* EXP_ROOT_FS  */
    {"/export/home", 0, 0, 0, 0},	                /* EXP_HOME_FS  */
    {"/export",      0, 0, 0, EXPORT_TOO_SMALL}	        /* EXPORT       */
};

/*
 * Array of ClientFS structures for dataless client's filesystems
 * 
 * currently track 4 of them: /usr. /usr/kvm, /opt1, /opt2
 * 
 * array is exported so that suninstall code can get hold of them
 */

ClientFS        cfs[N_CLIENT_FS] = {
    {"", "", "", ""},		/* CLIENT_USR      */
    {"", "", "", ""},		/* CLIENT_KVM      */
    {"", "", "", ""},		/* CLIENT_OPT1     */
    {"", "", "", ""},		/* CLIENT_OPT2     */
};

/*
 * exported functions
 */

long            get_space_used(char *fsname);
int             filesys_ok(void);
int             any_filesys(void);

/* 
 * local functions
 */
static int check_size(LocalFS lfs[], int index, unsigned int rsize, 
		      unsigned int *rollup);


int any_filesys(void)
{
  int i;

  for (i=0; i< N_LOCAL_FS; i++)
    if (mnt_pnt_size(lfs[i].mnt_pt))
      return(1);

  return(0);
}

static int 
check_size(LocalFS lfs[], int index, unsigned int incsize, unsigned int *rollup)
{
    unsigned int psize;
    unsigned int rsize;
    int      error = 0;
    
    /*
     * incsize = space that is being rolled up into this filesystem.
     * rsize = how much space is needed for the s/w destined for this f/s?
     * psize = how large is the partition (if any) allocated to this f/s?
     *
     * if (psize < rsize + incsize) 
     *   partition too small
     * 
     * if (no partition)
     *   if (rollup)
     *      rollup += (rsize + incsize)
     *   else
     *      no partition
     */
     
    rsize = (unsigned int) get_space_used(lfs[index].mnt_pt);
    if (psize = (unsigned int) mnt_pnt_size(lfs[index].mnt_pt))
    {
	if (psize < (rsize + incsize))
	{
	    error = lfs[index].err;
	    lfs[index].configed = psize;
	    lfs[index].needed = rsize + incsize;
	}
    } else if (rollup) 	{
	if (index == EXP_SWAP_FS)
		rsize *= .85;		/* remove 15% UFS overhead */

	(*rollup) += (rsize + incsize);
	lfs[index].configed = (unsigned int) 0;
	lfs[index].needed = (unsigned int) 0;
    } else {
	lfs[index].needed = rsize;
	error = lfs[index].err;
    }

    return(error);
}

/*
 * this is for the check right before starting installation... 
 * if software has been selected
 *    we know how much space is required and the filesystems affected.  
 *
 * Make sure the `important' ones have been assigned to partitions, and 
 * also that they are large enough...
 * 
 * all arithmetic is done in Kbytes.
 * 
 * we track space consumption in these filesystem mount points:
 * 
 * / 
 * /usr 
 * /opt 
 * /var 
 * /export/exec  \  can be rolled into /export 
 * /export/root  /
 * /export/swap  - only need if have diskless clients
 * /usr/openwin
 * 
 * users can assign any or all of these to separate partitions.
 * 
 * need to ensure that whatever software that will be installed into each of the
 * mount points will fit in the file system partitions that are configured.
 * 
 * possibilities:
 * 
 * 1.	each filesystem is a separate partition 
 *      for each partition, is it large enough? 
 *          psize(fs) >= space_used(fs)?
 * 
 * 2.	only a / partition: everything must fit in root... 
 *          psize(root) >= space_used(filesys[1..N])
 * 
 * 3.	only / and /usr: 
 *      psize(root) >= space_used(filesys(root)) + space_used(filesys(opt)) +
 *                     space_used(filesys(var)) psize(usr) >= 
 *                     space_used(filesys(usr)) + space_used(filesys(usr_own))
 * 
 * 4.	machine is a server, above rules apply, but need to add in space
 *      required for /export/exec and /export/root/templates 
 *      server?: 
 *          has /export/exec filesys? psize(expexec) >= space_used(expexec) 
 *          has /export/root filesys? psize(exproot) >= space_used(exproot)
 *          has diskless clients? 
 *                          if psize(expswap) >= num_clients* swap_per_client?
 *          has /export filesys?      psize(export) >= space_used(exproot +
 *                                                                expexec) 
 *          no /export* ? 
 *               psize(root) >= space_used(root + opt + var + exproot + expexec)
 * 
 */
int
filesys_ok(void)
{
    Units_t         cur_units = get_units();
    unsigned int    i = 0;
    unsigned int    add_to_usr = 0;
    unsigned int    add_to_root = 0;
    unsigned int    add_to_export = 0;
    int             machinetype = get_machinetype();

    /*
     * work in kbytes
     */
    set_units(D_KBYTE);

    if (machinetype == SERVER)
    {
	/*
	 * check /export/exec
	 * roll space up into /export if necessary
	 */
	i |= check_size(lfs, EXP_EXEC_FS, 0, &add_to_export);
	
	/*
	 * if have clients, check /export/root and /export/swap.
	 * roll space up into /export if necessary
	 */
	if (get_clients())
	{
	    i |= check_size(lfs, EXP_ROOT_FS, 0, &add_to_export);
	    i |= check_size(lfs, EXP_SWAP_FS, 0, &add_to_export);
	}
	
	/*
	 * Check /export, roll space into / if needed
	 */
	i |= check_size(lfs, EXPORT_FS, add_to_export, &add_to_root);

    }
    
    if (machinetype != DATALESS)
    {
	/*
	 * check /opt and /usr/openwin
	 */
	i |= check_size(lfs, OPT_FS, 0, &add_to_root);
	i |= check_size(lfs, USR_OWN_FS, 0, &add_to_usr);

	/*
	 * check /usr
	 */
	i |= check_size(lfs, USR_FS, add_to_usr, &add_to_root);
    }

    /*
     * check /var
     */
    i |= check_size(lfs, VAR_FS, 0, &add_to_root);

    /*
     * check /
     */
    if ((unsigned int) mnt_pnt_size(lfs[ROOT_FS].mnt_pt) > (unsigned int) 0)
    {
	i |= check_size(lfs, ROOT_FS, add_to_root, (unsigned int *)NULL);
    } else
	i |= NO_ROOT;

    /* swap specified? */
    if ((unsigned int) mnt_pnt_size(lfs[SWAP_FS].mnt_pt) == (unsigned int) 0)
	i |= lfs[SWAP_FS].err;

    set_units(cur_units);
    return (i);

}

/*
 * provide a function to return current space usage... values are based on
 * the currently selected software multiplied by the factor 1 + DSK_OVERHEAD
 * (== 1.15). The 15% gives us room for the ufs/ffs file system overhead.
 * This should isolate the the addition of the filesystem overhead to this
 * one function.
 */

long
get_space_used(char *fsname)
{
    int             i;
    unsigned int    rsize;
    static int      HundredK = (int) (100 * KBYTE);
    static float    Overhead = 1.0 + DSK_OVERHEAD;

   /*
    * special case these two file systems.
    * need to derive their sizes.
    */
    if (strcmp(fsname, lfs[EXP_ROOT_FS].mnt_pt) == 0)
    {
	/*
	 * export/root, must calculate rsize: it is a derived value.  Disk
	 * code uses 15 Mbyte per client root fs.
	 */
	rsize = get_clients() * 15;
	rsize = (int) ((rsize * MBYTE) / KBYTE);
	rsize *= Overhead;
	return ((long) rsize);
    } else if (strcmp(fsname, lfs[EXP_SWAP_FS].mnt_pt) == 0)
    {
	/*
	 * check /export/swap, must calculate and pass in the rsize: it is a
	 * derived value.
	 * 
	 */
	rsize = get_clients() * get_client_swap();
	rsize = (int) ((rsize * MBYTE) / KBYTE);
	rsize *= Overhead;
	return ((long) rsize);
    }
    
    for (i = 0; i < N_LOCAL_FS; i++)
    {
	if (strcmp(fsname, lfs[i].mnt_pt) == 0)
	    if (lfs[i].reqd > HundredK)
		return ((long) (((float) lfs[i].reqd * Overhead)
				/ (float) KBYTE));
	    else
		break;
    }

    return (0L);
}
