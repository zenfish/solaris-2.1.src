#ifndef lint
static  char sccsid[] = "@(#)fstest_db.c 1.11 92/08/07 Copyright Sun Micro";
#endif

#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <signal.h>
#include <sys/ipc.h>
#include <sys/sem.h>
#include <sys/param.h>
#ifdef	 SVR4
#include <sys/mkdev.h>
#include <sys/fcntl.h>
#include <sys/fs/ufs_fs.h>
#include <sys/statvfs.h>
#include <sys/statfs.h>
#include <sys/mntent.h>
#include <sys/mnttab.h>
#else
#include <sys/file.h>
#include <ufs/fs.h>
#include <sun/dkio.h>
#include <sys/vfs.h>
#include <mntent.h>
#endif
#include "../../../lib/include/libonline.h"
#include "sdrtns.h"
#include "fstest.h"

#ifdef	 SVR4
union semun {
	int             val;    /* value for SETVAL */
	struct semid_ds *buf;   /* buffer for IPC_STAT & IPC_SET */
	ushort          *array; /* array for GETALL & SETALL */
};
#endif


extern  int	errno ;
extern	char	*sys_errlist[] ;
static	int	mtab_sem ;

int	oldmask = 0 ;

init_mtabsem()
{
	union semun arg ;

	if ((mtab_sem = semget((key_t)FSTEST_DB,1,
		IPC_EXCL| IPC_CREAT|0666)) < 0 )
	{
	    /* sem already exist */
	    if ((mtab_sem = semget((key_t)FSTEST_DB,1,IPC_CREAT|0666)) < 0 )
	    	send_message(-FAIL_GET,ERROR,"fail get sem%s",sys_errlist[errno]);
	}
	else
	{
	    /* I am the creator */
	    arg.val = 1 ;
	    semctl(mtab_sem,0,SETVAL,arg); /* OK, mutex channel open */
	}
}

mtabsem_p()
{
	struct sembuf buf ;

	buf.sem_num = 0 ;
	buf.sem_op = -1 ;
	buf.sem_flg = ~IPC_NOWAIT & ~SEM_UNDO ;
	if ( semop(mtab_sem,&buf,1) < 0 )
	    send_message(-FAIL_LOCK,ERROR,"fail lock mtabsem:%s",sys_errlist[errno]);
}
mtabsem_v()
{
	struct sembuf buf ;

	buf.sem_num = 0 ;
	buf.sem_op = 1 ;
	buf.sem_flg = ~IPC_NOWAIT & ~SEM_UNDO ;
	if ( semop(mtab_sem,&buf,1) < 0 )
	    send_message(-FAIL_UNLOCK,ERROR,"fail unlock mtabsem:%s",sys_errlist[errno]);
}


getmajmin(name,j,i)
char *name ;
int *j,*i ;
{
	int fd ;
	struct stat f_stat ;

	if ( (fd=open(name, O_RDONLY, 0666)) < 0 )
	{
	    return(-1) ;
	}
	if ( stat(name,&f_stat) < 0 )
	{
	    send_message(0,WARNING,"stat %s failed:%s",name,sys_errlist[errno]);
	    close(fd);
	    return(-1);
	}
	*j = major(f_stat.st_rdev);
	*i = minor(f_stat.st_rdev);
	close(fd);
	return(0);
}


addmtab(nbuf, tmp_dir)
char *nbuf, *tmp_dir;
{
        FILE *mnted;
	char	opts[132];
        char 	buf[16];

#	ifndef SVR4
	struct stat st;
	struct mntent mnt;

	/*
	 * stat the new mount and get its dev
	 */
	if (stat(tmp_dir, &st) < 0) {
		return(-AUTO_MNT_ERROR); /* Try next partition */
	}
	(void) sprintf(opts, "rw,sundiag");

	/*
	 * update /etc/mtab
	 */
	mnt.mnt_opts = opts;
	mnt.mnt_fsname = nbuf;
	mnt.mnt_dir = tmp_dir;
	mnt.mnt_type = MNTTYPE_42;
	mnt.mnt_freq = 0;
	mnt.mnt_passno = 0;
#	ifdef SVR4
        if (strcmp(mnt.mnt_type, MNTOPT_IGNORE) != 0) {
#	else
        if (strcmp(mnt.mnt_type, MNTTYPE_IGNORE) != 0) {
#	endif
            if (stat(mnt.mnt_dir, &st) < 0) {
                perror(mnt.mnt_dir);
                return;
            }
            (void) sprintf(buf, ",%s=%04x",
                    MNTINFO_DEV, (st.st_dev & 0xFFFF));
            (void) strcat(mnt.mnt_opts, buf);
        }
        mnted = setmntent(MOUNTED, "r+");
        if (mnted == NULL) {
                send_message(-FAIL_SMNTENT,ERROR,"fail setmntent:%s",sys_errlist[errno]);
        }
        if (addmntent(mnted, mnt)<0) {
                send_message(-FAIL_PMNTENT,ERROR,"fail addmntent:%s",sys_errlist[errno]);
        }
        (void) endmntent(mnted);
#else
	struct stat st ;
	struct mnttab mnt;
	char timeb[20];
	time_t t ;

	if ( (mnted = fopen(MNTTAB,"a")) == NULL) {
	    send_message(-FAIL_OPEN,ERROR,"Can't open %s",MNTTAB);
	}
        (void) strcpy(opts, "rw,sundiag");

	t = time((time_t)0);
	sprintf(timeb,"%d",t);
        mnt.mnt_mntopts = opts;
        mnt.mnt_special = nbuf;
        mnt.mnt_mountp  = tmp_dir;
        mnt.mnt_fstype  = MNTTYPE_UFS;
	mnt.mnt_time	= timeb ;
        if (strcmp(mnt.mnt_fstype, MNTOPT_IGNORE) != 0) {
            if (stat(mnt.mnt_mountp, &st) < 0) {
                send_message(-FAIL_STAT,ERROR,"Can't stat %s",mnt.mnt_mountp);
            }
            sprintf(buf, ",%s=%04x",MNTOPT_DEV, (st.st_dev & 0xFFFF));
            strcat(mnt.mnt_mntopts, buf);
        }
        if (putmntent(mnted, &mnt) == EOF) {
            send_message(-FAIL_PMNTENT,ERROR,"Can't putmntent");
        }
        fclose(mnted);
#endif
}

/*
 *  Remove an entry from /etc/mtab
 */
clean_mtab(mntpnt)
        char *mntpnt;
{
        FILE *fold, *fnew;
        char tmpnam[64];
#	ifdef SVR4
	struct mnttab mnt;

	if ( (fold = fopen(MNTTAB,"r+")) == NULL ) {
	    send_message(-FAIL_OPEN,ERROR,"fail open %s",MNTTAB);
	}
        sprintf(tmpnam, "%s.XXXXXX", MNTTAB);
        mktemp(tmpnam);
	if ( (fnew = fopen(tmpnam,"w")) == NULL ) {
		send_message(-FAIL_OPEN,ERROR,"fail open %s",tmpnam);
	}

	while ((getmntent(fold,&mnt)) != -1) 
	{
	    if ( strcmp(mnt.mnt_mountp,mntpnt) == 0 )
	    {
		/* find a match */
		if ( strstr(mnt.mnt_mntopts,"sundiag") != NULL )
		{
		    /* yes, it's mounted by sundiag */
		    continue ;
		}
	    }
	    if ( putmntent(fnew,&mnt) == EOF ) {
                fclose(fold);
                fclose(fnew);
                unlink(tmpnam);
                send_message(-FAIL_PMNTENT,ERROR,"fail putmntent");
	    }
	}
        fclose(fold);
        fclose(fnew);
	if ( rename(tmpnam, MNTTAB) < 0 ) {
	    unlink(tmpnam);
	    send_message(-FAIL_RENAME,ERROR,"fail rename file");
	}
#	else
        struct mntent *mnt;

        fold = setmntent(MOUNTED, "r+");
        if (fold == NULL) {
                send_message(-FAIL_PMNTENT,ERROR,"fail setmntent");
        }
        sprintf(tmpnam, "%s.XXXXXX", MOUNTED);
        mktemp(tmpnam);
        fnew = setmntent(tmpnam, "w");
        if (fnew == NULL) {
                (void) endmntent(fold);
                send_message(-FAIL_SMNTENT,ERROR,"fail setmntent %s",tmpnam);
        }

        while (mnt = getmntent(fold)) {

                if (strcmp(mnt->mnt_dir, mntpnt) == 0 && 
		    strstr(mnt->mnt_opts,"sundiag") != NULL ) {
			send_message(0,VERBOSE,"%s mount by sundiag\n",mntpnt) ;
                        continue;
		}
                if (addmntent(fnew, mnt)) {
                        (void) endmntent(fold);
                        (void) endmntent(fnew);
                        (void) unlink(tmpnam);
                        send_message(-FAIL_PMNTENT,ERROR,"fail addmntent %s",tmpnam);
                }
        }

        (void) endmntent(fold);
        (void) endmntent(fnew);
        if (rename(tmpnam, MOUNTED) < 0) {
                (void) unlink(tmpnam);
                send_message(-FAIL_RENAME,ERROR,"fail rename %s %s", tmpnam, MOUNTED);
        }
#	endif
}

/*
 * This function is called just before executing
 * some critical part of the code. The SIGINT
 * signal when/if received while executing this 
 * part of the code will be temporarily blocked 
 * and serviced at a later stage(in exit_critical()).
 */
enter_critical()
{
#	ifdef SVR4
	oldmask = sighold(SIGINT);
#	else
	oldmask = sigblock(sigmask(SIGINT));
#	endif
}

/*
 * This function is called just after executing
 * some critical part of the code. The SIGINT
 * signal will be  unblocked and the old signal
 * mask will be restored, so that the interrupts
 * may be serviced as originally intended.
 */
exit_critical()
{
#	ifdef SVR4
	sigrelse(SIGINT);
#	else
	(void) sigsetmask(oldmask);
#	endif
}

