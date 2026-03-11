#ifndef lint
static  char sccsid[] = "@(#)rawtest_db.c 1.10 92/08/25 Copyright Sun Micro";
#endif


/*
 * Copyright (c) 1989 by Sun Microsystems, Inc.
 */


#include <stdio.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/sem.h>

#ifdef   SVR4
#include <sys/fcntl.h>
#include <sys/dkio.h>
#include <sys/fdio.h>

union semun {
	int             val;    /* value for SETVAL */
	struct semid_ds *buf;   /* buffer for IPC_STAT & IPC_SET */
	ushort          *array; /* array for GETALL & SETALL */
};
#else
#include <sys/file.h>
#include <sun/dkio.h>
#endif
#include "../../../lib/include/libonline.h"
#include "sdrtns.h"
#include "fstest.h"

extern int which_instances ;
extern int errno ;
extern char *sys_errlist[] ;

/*
 *	Shared memory database for scalable Sundiag tests sychronization
 *
 *			-----------------------------------------
 *	head --------> 	| major | minor | from # | to # | next  |
 *			-----------------------------------------
 *			| major | minor | from # | to # | next  |
 *			-----------------------------------------    
 */
#define	NITEM	800
#define GROUND	-1
#define FSTEST	-1	/* to be used on blk field to indicate fstest */

typedef struct dbitem 
{
	short	type;		/* 1: fstest, 2:rawtest */
	short 	count ;		/* for fstest use */
	int	maj ;
	int	min ;
	int	from ;
	int	to ;
	int	next ;
}ITEM ;

typedef struct {
	int	head ;
	int	free ;
	ITEM	item[NITEM] ;
} SDB ;

static int shm_id ;
static int sem_id ;
static SDB  *db ;


init_db()
{
	union semun arg ;
	int i,init_flg ;

	/*
	 * Initialize semaphore
	 */
	init_flg = 0 ;
	if ((sem_id = semget((key_t)RAWTEST_DB,1,
		IPC_EXCL|IPC_CREAT|0666)) < 0 )
	{
	    if ((sem_id = semget((key_t)RAWTEST_DB,1,IPC_CREAT|0666)) < 0 )
		send_message(-FAIL_GET,ERROR,"Can`t get sem, %s\n",sys_errlist[errno]);
	}
	else
	    init_flg = 1 ;
	if ((shm_id = shmget((key_t)RAWTEST_DB,sizeof(SDB),
				IPC_CREAT|0666)) < 0 )
	{
	    send_message(-FAIL_GET,ERROR,"fail get shm:%s\n",sys_errlist[errno]);
	}
	if ((db = (SDB *)shmat(shm_id,(char *)0,0)) < (SDB *)0 )
	{
	    send_message(-FAIL_ATT,ERROR,"fail attch shm:%s\n",sys_errlist[errno]);
	}
	if ( init_flg )
	{
	    db->head = GROUND ;
	    db->free = 0 ;
	    for (i=0; i<NITEM-1; i++) db->item[i].next = i+1 ;
	    db->item[i].next = GROUND ;
	    arg.val = 1 ;
	    semctl(sem_id,0,SETVAL,arg); /* OK, mutex channel open */
	}
	return(0);
}

sem_p()
{
	struct sembuf buf ;

	buf.sem_num = 0 ;
	buf.sem_op = -1 ;
	buf.sem_flg = ~IPC_NOWAIT & ~SEM_UNDO ;
	if ( semop(sem_id,&buf,1) < 0 )
	    send_message(-FAIL_LOCK,ERROR,"fail lock sem:%s",sys_errlist[errno]);
}

sem_v()
{
	struct sembuf buf ;

	buf.sem_num = 0 ;
	buf.sem_op = 1 ;
	buf.sem_flg = ~IPC_NOWAIT & ~SEM_UNDO ;
	if ( semop(sem_id,&buf,1) < 0 )
	    send_message(-FAIL_UNLOCK,ERROR,"fail unlock sem=%s",sys_errlist[errno]);
}

/*
 *	blk_chkin() is passed a major and minor unit number of a
 *	disk and a logical block range(from/to) relative to 
 *	beginning of partition c(the whole disk).
 *	it then check the shared memory database to see if any
 *	other rawtest is testing this block. It return TRUE if
 *	condition met. Otherwise, it register maj, min and block
 *	into the database and return FALSE.
 */

blk_chkin(type,maj,min,from,to)
int type,maj, min ;
int from,to ;
{
	int indx ;
	ITEM *pt ;

	sem_p() ;
	indx = db->head ;
	if ( indx != GROUND ) /* non-empty db */
	{
	    do
	    {
		pt = &db->item[indx] ;
	    	if ( pt->maj == maj && pt->min == min 
		     && overlay(from,to,pt->from,pt->to) ) 
		{
		     if (pt->type == 1 && type == 1 ) /* fstest */
		     {
			(pt->count)++;
		     	sem_v();
			return(0);
		     }
		     sem_v();
		     return(-1);
		}
		if (pt->next == GROUND) break ;
		indx = pt->next ;
	    }
	    while (1);
	    pt->next = db->free ;
	    db->free = (db->item[db->free]).next ;
	    pt = &db->item[pt->next] ;
	    pt->next = GROUND ;
	}
	else
	{
	    db->head = db->free ;
	    pt = &db->item[db->free] ;
	    db->free = pt->next ;
	    pt->next = GROUND ;
	}

	pt->type = type ;
	pt->count = 1 ;
	pt->maj = maj ;
	pt->min = min ;
	pt->from = from ;
	pt->to = to ;
	sem_v();
	return(0) ;
}

blk_chkout(type,maj,min,from,to)
int type,maj, min ;
int from,to ;
{
	ITEM *pt, *prev = (ITEM *)GROUND ;

	sem_p() ;
	pt = &db->item[db->head] ;
	if ( db->head != GROUND ) /* non-empty db */
	{
	    do
	    {
	    	if ( pt->maj == maj && pt->min == min 
			&& pt->from == from && pt->to == to )
		{
		    /* found a match */
		    if ( pt->type==1 && type==1 && pt->count>1 )
		    {
			(pt->count)--;
		    	sem_v();
		    	return(1);
		    }
		    if ( pt == &db->item[db->head] ) /* first item */
		    {
			db->head = pt->next ;
		    }
		    else
		    	prev->next = pt->next ;

		    /* return pt to free list */
		    pt->next = db->free ;
		    db->free = pt - (db->item) ;
		    sem_v();
		    return(0);
		}
		prev = pt ;
		if ( pt->next == GROUND )
		    pt = (ITEM *)GROUND ;
		else 
		    pt = &db->item[pt->next] ;
	    }
	    while ( pt != (ITEM *)GROUND ) ;
	    send_message(0,WARNING,"item not found in db");
	    sem_v();
	    return(-1);
	}
	else
	{
	    
	    send_message(0,WARNING,"try to remove from empty database");
	    sem_v();
	    return(-1);
	}
}

dump_db()
{
	int i ;

	if ( db->head == GROUND )
	    printf("db is empty\n");

	printf("head=%x, free=%x\n",db->head,db->free);
	for (i=0;i<10;i++)
	    printf("%x:(%d,%d) %d %d [%d %d] %d\n",&db->item[i],
		   (db->item)[i].type,(db->item)[i].count,(db->item)[i].maj,
		   (db->item)[i].min,(db->item)[i].from,(db->item)[i].to,
		   (db->item[i]).next);
}

rmv_db()
{
	int stat, shm, sem1, sem2 ;
	union semun arg ;
	struct shmid_ds *buf = NULL ;

	stat = 0 ;

	/* remove RAWTEST_DB semaphor */
	if ((sem1 = semget((key_t)RAWTEST_DB,1,0666)) >= 0 )
	    if ( semctl(sem1,0,IPC_RMID,arg) < 0 ){
	    	fprintf(stderr,"fail rmv sem for rawtest:%s\n",sys_errlist[errno]);
		stat = -1 ;
	    }

	/* remove RAWTEST_DB shared memory */
	if ((shm = shmget((key_t)RAWTEST_DB,1,0666)) >= 0 )
	    if ( shmctl(shm,IPC_RMID,buf) < 0 ) {
	    	fprintf(stderr,"fail rmv shm for rawtest:%s\n",sys_errlist[errno]);
		stat = -1 ;
	    }

	/* remove FSTEST_DB semaphor */
	if ((sem2 = semget((key_t)FSTEST_DB,1,0666)) >= 0 )
	    if ( semctl(sem2,0,IPC_RMID,arg) < 0 ){
	    	fprintf(stderr,"fail rmv sem for fstest=%s\n",sys_errlist[errno]);
		stat = -1 ;
	    }

	return(stat);
}

overlay(f1,t1,f2,t2)
int f1,t1,f2,t2 ;
{
	if ( f1 > t2 ) return(0);
	if ( f2 > t1 ) return(0);
	return(1);
}

struct dk_allmap map ;

#ifdef SVR4
flopy_base(devname,base,nblk)
char *devname;
long *base, *nblk ;
{
	int fd ;
	struct fd_char fdchar ;

	if ( (fd=open(devname, O_RDONLY, 0666)) < 0 )
	{
	    send_message(-FAIL_OPEN,ERROR,"fail openfloppy");
	}
	if ( ioctl(fd,FDIOGCHAR,&fdchar) < 0 ) {
	    send_message(FAIL_IOCTL,ERROR,"fail FDIOGCHAR");
	    return(-1);
	}
	*nblk = fdchar.fdc_nhead*fdchar.fdc_ncyl*fdchar.fdc_secptrack ;
	*base = 0 ;
}
#endif

blk_base(devname,part,base,nblk)
char *devname ;
int part ;
long *base, *nblk ;
{
	int fd ;
	struct dk_map *pt ;
	struct dk_geom geom ;

	if ( (fd=open(devname, O_RDONLY, 0666)) < 0 )
	{
	    send_message(-FAIL_OPEN,ERROR,"failed open %s:%s",devname,sys_errlist[errno]);
	    return(-1) ;
	}
	if ( ioctl(fd,DKIOCGAPART,&map) < 0 )
	    send_message(-FAIL_IOCTL,ERROR,"fail dkiocgpart\n");

 	if ( ioctl(fd,DKIOCGGEOM,&geom) < 0 )
	    send_message(-FAIL_IOCTL,ERROR,"fail dkiocggeom\n");
	
	pt = map.dka_map ;
	pt += part ;
	*base = pt->dkl_cylno*geom.dkg_nhead*geom.dkg_nsect;
	*nblk = pt->dkl_nblk ;
	return(0);
}

/*
 *	mode: 1 - IN
 *	      2 - OUT
 */
rawtestrw(disk,p,mode)
char *disk, p ;
int mode ;
{
	char buf[50] ;
	int flg, maj,min ;
	long frm,nblk,to ;

	flg = 0 ;
#	ifdef SVR4
	if ( !strncmp(disk,"di",2) ) {
	    sprintf(buf,"/dev/r%s",disk);
	    getmajmin(buf,&maj,&min);
	    flopy_base(buf,&frm,&nblk);
	    to = frm + nblk -1 ;
	}
	else
	{
	    sprintf(buf,"/dev/rdsk/%ss%c",disk,p);
	    getmajmin(buf,&maj,&min);
	    blk_base(buf,min % 8,&frm,&nblk);
	    to = frm + nblk -1 ;
	}
#	else
	sprintf(buf,"/dev/r%s%c",disk,p);
	getmajmin(buf,&maj,&min);
	blk_base(buf,min % 8,&frm,&nblk);
	to = frm + nblk -1 ;
#	endif

	if ( mode == 1 ) {
	    enter_critical();
	    flg = blk_chkin(1,maj,min/8,frm,to);
	    exit_critical();
	    return(flg);
	}
	else {
	    enter_critical();
	    flg = blk_chkout(1,maj,min/8,frm,to) ;
	    exit_critical();
	    return(flg);
	}
}

