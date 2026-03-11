#ident "@(#)cmapGrab.c	23.31 91/11/15 LIBSHAPES/DD SMI"

/*
 *   ----------------------------------------------------------------- 
 *          Copyright (C) 1986,1991  Sun Microsystems, Inc
 *                      All rights reserved. 
 *            Notice of copyright on this source code 
 *            product does not indicate publication. 
 *   
 *                    RESTRICTED RIGHTS LEGEND: 
 *   Use, duplication, or disclosure by the Government is subject 
 *   to restrictions as set forth in subparagraph (c)(1)(ii) of 
 *   the Rights in Technical Data and Computer Software clause at 
 *   DFARS 52.227-7013 and in similar clauses in the FAR and NASA 
 *   FAR Supplement. 
 *   ----------------------------------------------------------------- 
 */


/****
 *
 *	 @@@   @   @   @@@   @@@@           @@@@  @@@@    @@@   @@@@
 *	@      @@ @@  @   @  @   @         @      @   @  @   @  @   @
 *	@      @ @ @  @@@@@  @@@@          @ @@@  @@@@   @@@@@  @@@@
 *	@      @ @ @  @   @  @             @   @  @  @   @   @  @   @
 *	 @@@   @ @ @  @   @  @      @@@@@   @@@@  @   @  @   @  @@@@
 *
 *	Shared colormap synchronization routines.
 *
 *	Server side
 *
 ****/

/* Parameters: */

#define	SERVER

/* Globals: */

	int	sh_cmapgrab_initialized = 0 ;
static	int	cm_filesuffix = 0;

#ifdef	CMAPGRAB	/* don't compile anything if not using cmap grabber */

#include <stdio.h>
#include <sys/types.h>
#include <sys/file.h>
#include <sys/mman.h>
#include <sys/ioctl.h>
#ifdef SYSV
#include <sys/fcntl.h>
#include <sys/fbio.h>
#else
#include <sun/fbio.h>
#endif
#include "shapes.h"
#include "di/shapes.h"
#include "di/sh_SCR.h"
#include "sh_cmap_grab.h"

#ifndef GRABPAGEALLOC
#ifdef SYSV
#define GRABPAGEALLOC   _IOR('F', 10, caddr_t)
#define GRABPAGEFREE    _IOW('F', 11, caddr_t)
#define GRABATTACH      _IOW('F', 12, caddr_t)
#else
#define GRABPAGEALLOC   _IOR(F, 10, caddr_t)
#define GRABPAGEFREE    _IOW(F, 11, caddr_t)
#define GRABATTACH      _IOW(F, 12, caddr_t)
#endif /* SYSV */
#endif

#ifndef GRABLOCKINFO
#ifdef SYSV
#define GRABLOCKINFO    _IOR('F', 29, caddr_t)
#else
#define GRABLOCKINFO    _IOR(F, 29, caddr_t)
#endif /* SYSV */
#endif

/* externs */
extern	char	*malloc();
extern	int	errno ;
extern	char	*sys_errlist[] ;
extern	char	*winlockname ;

#define	GRABFILE	"/tmp/cm"
#define	NDIGITS		8


/* private data */

typedef struct cmap_record {
	struct cmap_record	*next;
	Grabbedcmap		*infop;
	} CMAP_RECORD;

static CMAP_RECORD *grab_cm_list = NULL;

static	int	cmap_debug = 0 ;


/* forward references */

static	int		sh_cmapgrab_init() ;
static	Grabbedcmap	*errret() ;
	void		sh_cmapgrab_get_ptrs() ;
static	int		sh_cmapgrab_addcmap();
static	int		sh_cmapgrab_delcmap();
static	int		get_unique_cm_filesuffix();




#ifdef	SH_USER		/* user shapes */



	/* utility: copy shared memory to shapes cmap, but don't load into HW */

static
update_cmap(infop,cmap)
register Grabbedcmap	*infop ;
	CMAP		cmap ;
{
	CMAP_RGB_UNPACKED_DATA	cmap_data ;
	int		n ;
	Unsgn8		*op ;
	u_short		*ip ;

	cmap_data.index = infop->cm_start ;
	cmap_data.count = infop->cm_len ;

	/* copy and convert from 16-bit to 8-bit */

	cmap_data.red = (Unsgn8 *) malloc( 3 * infop->cm_len * sizeof(short) ) ;
#ifdef	ADD_OOM_CHECKS
	if (!cmap_data.red) return(NULL);
#endif	ADD_OOM_CHECKS
	cmap_data.green = cmap_data.red + infop->cm_len ;
	cmap_data.blue = cmap_data.green + infop->cm_len ;

	op = cmap_data.red ;
	ip = (u_short *) ( (u_char *)infop + infop->cm_shadowofs ) +
		infop->cm_start ;
	for( n=infop->cm_len; --n >= 0 ; *op++ = *ip++ >> 8 ) ;

	op = cmap_data.green ;
	ip = (u_short *) ( (u_char *)infop + infop->cm_shadowofs ) +
		infop->cm_reallen + infop->cm_start ;
	for( n=infop->cm_len; --n >= 0 ; *op++ = *ip++ >> 8 ) ;

	op = cmap_data.blue ;
	ip = (u_short *) ( (u_char *)infop + infop->cm_shadowofs ) +
		2 * infop->cm_reallen + infop->cm_start ;
	for( n=infop->cm_len; --n >= 0 ; *op++ = *ip++ >> 8 ) ;

#ifdef	DEBUG
	if( cmap_debug )
	{
	 int i,n ;
	 Unsgn8 *rp,*gp,*bp ;
	 fprintf(stderr,"loading colormap from shared memory:\n") ;
	 i = cmap_data.index ;
	 n = 8 ;
	 rp=cmap_data.red ;
	 gp=cmap_data.green ;
	 bp=cmap_data.blue ;
	 while(--n >= 0)
	  fprintf(stderr,"(%d,%d,%d)\n",*rp++,*gp++,*bp++) ;
	 fflush(stderr) ;
	}
#endif	DEBUG
	Write_Cmap(cmap, &cmap_data, CMAP_UNPACKED_RGB) ;
	free(cmap_data.red) ;
#ifdef	ADD_OOM_CHECKS
	return(1);
#endif	ADD_OOM_CHECKS
}




	/* copy shapes cmap to shared memory */

static
update_shm(infop,cmap)
register Grabbedcmap	*infop ;
	CMAP		cmap ;
{
	CMAP_RGB_UNPACKED_DATA	cmap_data ;
	short	*rp,*gp,*bp ;
	int	n ;

	infop->cm_start = 0 ;
	infop->cm_len = infop->cm_reallen ;

	n = infop->cm_len ;
	rp = (u_short *) ( (u_char *)infop + infop->cm_shadowofs ) ;
	gp = rp + infop->cm_reallen ;
	bp = gp + infop->cm_reallen ;

	cmap_data.index = 0 ;
	cmap_data.count = n ;
	cmap_data.red = (Unsgn8 *) rp ;
	cmap_data.green = (Unsgn8 *) gp ;
	cmap_data.blue = (Unsgn8 *) bp ;
	Read_Cmap(cmap, &cmap_data, CMAP_UNPACKED_RGB) ;

	/* convert to 16-bit numbers */
	while( --n >= 0 )
	{
	  *rp++ <<= 8 ;
	  *gp++ <<= 8 ;
	  *bp++ <<= 8 ;
	}

#ifdef	DEBUG
	if( cmap_debug )
	{
	 int i,n ;
	 Unsgn8 *rp,*gp,*bp ;
	 fprintf(stderr,"copying colormap to shared memory:\n") ;
	 i = cmap_data.index ;
	 n = 8 ;
	 rp=cmap_data.red ;
	 gp=cmap_data.green ;
	 bp=cmap_data.blue ;
	 while(--n >= 0)
	  fprintf(stderr,"(%d,%d,%d)\n",*rp++,*gp++,*bp++) ;
	 fflush(stderr) ;
	}
#endif	DEBUG
}
#endif	SH_USER




	/* copy rgb values into shared memory, shifted left.  However,
	 * don't clear change flags, since code which buys back changes
	 * into the X11 color map in cs_cmapgrab_sync should clear the
	 * flags when the colors are bought back
	 *
	 * This function assumes the colors start at index 0 in the cmap
	 *
	 * calling program should lock around this call
	 */

sh_cmapgrab_grab_load(infop, cmap, r,g,b,n)
register Grabbedcmap	*infop ;
register CMAP		cmap;
	Unsgn8		*r,*g,*b ;
	int		n ;
{
	int	start, len ;
	u_short	*rp,*gp,*bp ;
	u_char	*rp2,*gp2,*bp2 ;
	u_char	*fp ;
	void	sh_cmapgrab_grab_install();

	if( infop->cm_reallen < n ) n = infop->cm_reallen ;

	sh_cmapgrab_get_ptrs(infop, &start, &len,
		&rp,&gp,&bp,&fp,&rp2,&gp2,&bp2) ;

	if( infop->cm_installed )
		sh_cmapgrab_grab_install(infop, cmap);

	while( --n >= 0 ) {
	  *rp++ = *r++ << 8 ;
	  *gp++ = *g++ << 8 ;
	  *bp++ = *b++ << 8 ;
	}

	/* Signal to clients that an update has occurred;  However if the
	 * X11 color map isn't synced up to date, don't bump cm_scount
	 */
	if (infop->cm_scount == infop->cm_count)
	    infop->cm_scount = ++infop->cm_count ;
	else
	    ++infop->cm_count;

#ifdef	DEBUG
	if( cmap_debug )
	{
	 fprintf(stderr,"copying colormap to shared memory:\n") ;
	 n = 8 ;
	 rp = (u_short *) ( (u_char *)infop + infop->cm_shadowofs ) ;
	 gp = rp + infop->cm_reallen ;
	 bp = gp + infop->cm_reallen ;
	 while(--n >= 0)
	  fprintf(stderr,"  (%d,%d,%d)\n",*rp++,*gp++,*bp++) ;
	 fflush(stderr) ;
	}
#endif	DEBUG
}




	/* copy cmap values into shared memory.
	 *
	 * calling program should probably lock around this call
	 */

void
sh_cmapgrab_grab_install(infop, cmap)
register Grabbedcmap	*infop ;
	CMAP		cmap ;
{
	CMAP_RGB_UNPACKED_DATA	cmap_data ;
	int	start, len ;
	u_short	*rp,*gp,*bp ;
	u_char	*rp2,*gp2,*bp2 ;
	u_char	*fp ;

	sh_cmapgrab_get_ptrs(infop, &start, &len,
		&rp,&gp,&bp,&fp,&rp2,&gp2,&bp2) ;

	cmap_data.index = 0 ;
	cmap_data.count = infop->cm_reallen ;
	cmap_data.red = (Unsgn8 *) rp2 ;
	cmap_data.green = (Unsgn8 *) gp2 ;
	cmap_data.blue = (Unsgn8 *) bp2 ;
	Read_Cmap(cmap, &cmap_data, CMAP_UNPACKED_RGB) ;
}


void
sh_cmapgrab_grab_uninstall(infop, cmap)
register Grabbedcmap	*infop ;
	CMAP		cmap ;
{
	CMAP_RGB_UNPACKED_MASKED_DATA	cmap_data ;
	int	start, len ;
	u_short	*rp,*gp,*bp ;
	u_char	*rp2,*gp2,*bp2 ;
	u_char	*fp ;

	sh_cmapgrab_get_ptrs(infop, &start, &len,
		&rp,&gp,&bp,&fp,&rp2,&gp2,&bp2) ;

	cmap_data.index = start ;
	cmap_data.count = len;
	cmap_data.red = (Unsgn8 *) rp2 ;
	cmap_data.green = (Unsgn8 *) gp2 ;
	cmap_data.blue = (Unsgn8 *) bp2 ;
	cmap_data.allocs = (Unsgn8 *) fp;
	Write_Cmap(cmap, &cmap_data, CMAP_UNPACKED_MASKED_RGB) ;
}





#ifndef	SH_USER		/* system shapes */

static Grabbedcmap *
sh_cmapgrab_grab_create(ras, screen, cmap, installed, flag)
	RASTER	ras ;
	SCREEN	screen ;
	CMAP	cmap ;
	int	installed ;
	int	flag;
{
	Grabbedcmap *infop ;
	char	fn[sizeof(GRABFILE)+NDIGITS+1];
	char	*lockp ;
	char	*unlockp ;
	u_long	cookie;
	int	devfd, infofd ;
	int	filesuffix;
	int	cmaplen ;
	int	len, filelen ;
	u_char	*fp ;
	int	locktype = -1 ;

	if( !sh_cmapgrab_initialized )
	    sh_cmapgrab_init() ;

	devfd = screen->SCR_DEV_FD ;

	/* ask the device driver to create a lock page */

	cookie = sh_wg_get_lockpages(flag, devfd, &lockp, &unlockp, &locktype) ;
	if( cookie == 0 )
	  return(NULL) ;

	/* allocate a filesuffix */

	if (flag) {		/* new style protocol request from client */
		filesuffix = get_unique_cm_filesuffix();
		}
	else {			/* old style protocol request from client */
		filesuffix = cookie;
		}

	/* create the shared memory file */

	sprintf(fn, "%s%08x", GRABFILE, filesuffix) ;

	cmaplen = Get_Cmap(cmap,CMAP_SIZE) ;
	filelen = sizeof(Grabbedcmap) + 3*cmaplen*sizeof(short) + 4*cmaplen ;

        if ((infofd = open(fn,O_RDWR|O_CREAT|O_TRUNC,0666))<0)
	{
	    cleanup_lockpages(lockp,unlockp,devfd,-1,NULL,cookie,locktype);
	    return errret("can't open info page", filesuffix) ;
	}

	chmod(fn, 0666);

        if( ftruncate(infofd, (off_t) filelen) < 0 )
	{
	    cleanup_lockpages(lockp, unlockp, devfd, infofd, fn,
		cookie, locktype );
	    return errret("can't truncate info page", filesuffix) ;
	}

        infop = (Grabbedcmap *)mmap(0,
			filelen,
			PROT_READ|PROT_WRITE,
			MAP_SHARED|_MAP_NEW,
			infofd,
			(off_t)0);

	/* note: we no longer need infofd, the mappings will remain
	 * valid once we close it.
	 */

	(void) close(infofd);
	infofd = -1 ;

	if (infop == (Grabbedcmap *)-1)
	{
	    cleanup_lockpages(lockp, unlockp, devfd, infofd, fn,
		cookie, locktype );
	    return errret("can't map info page", filesuffix) ;
	}

	if (sh_cmapgrab_addcmap(infop) != 0) {
		munmap((caddr_t)infop, filelen);
		cleanup_lockpages(lockp, unlockp, devfd, infofd, fn,
		    cookie, locktype );
		return errret("can't malloc CMAP_GRAB_RECORD", filesuffix) ;
		}

	/* fill in the misc stuff */

	infop->cm_magic = CMMAGIC;
	infop->cm_version = CMVERS;
	infop->cm_scount = infop->cm_count = 0 ;
	infop->cm_ptr = infop ;
	infop->cm_cmap = 0 ;		/* not used */
	infop->cm_cookie = cookie ;

	infop->cm_sinfofd = infofd ;
	infop->cm_sdevfd = devfd ;
	infop->cm_slockp = (u_long *) lockp ;
	infop->cm_sunlockp = (u_long *) unlockp ;
	infop->cm_slockcnt = 0 ;
	infop->cm_filesuffix = filesuffix ;
	infop->cm_shras = ras ;
	infop->cm_locktype = locktype ;

	strncpy(infop->cm_devname, screen->SCR_NAME,
		sizeof(infop->cm_devname)) ;

	switch( locktype )
	{
	  case CM_LOCKDEV:
	    infop->cm_lockdevname[0] = '\0' ;
	    break ;
	  case CM_WINLOCK:
	    strncpy(infop->cm_lockdevname, winlockname, MAX_CM_DEVNAME) ;
	    break ;
	}
	infop->cm_installed = installed ;
	infop->cm_load_method = HW_DEVICE_IOCTL ; /* subclass may change this */
	infop->cm_clientype = flag;

	/* fields cm_sunwindows_* will be set by the calling routine,
	 * which has access to info not available at this point.
	 */

	infop->cm_reallen = cmaplen ;
	infop->cm_start = 0 ;
	infop->cm_len = 0 ;
	if( installed ) {
	  infop->cm_cmapnum = cmap->cmap_hwindex ;
	  infop->cm_ioctlbits = Get_Cmap(cmap, CMAP_IOCTL_INDEX) ;
	}

	infop->cm_shadowofs = sizeof(Grabbedcmap) ;

	/* clear change flags */
	fp = (u_char *)infop + infop->cm_shadowofs +
		3 * sizeof(short) * infop->cm_reallen + infop->cm_start ;
	for(len=infop->cm_reallen; --len >= 0; *fp++ = 0 ) ;

	return(infop);
}


static
cleanup_lockpages(lockp,unlockp,devfd,infofd,fn,cookie,locktype)
	char	*fn ;
	char	*lockp ;
	char	*unlockp ;
	u_long	cookie;
	int	devfd, infofd ;
	int	locktype ;
{
	sh_wg_release_lockpages(devfd, locktype, cookie, lockp, unlockp) ;
	if( infofd != -1 )
	  close(infofd);
	if( fn != NULL )
	  unlink(fn);
}




/*
** Creates and initializes a Grabbedcmap structure.
**
** The saved RGB values are initialized to NULL.  Also
** allocates cmap grab info and lock pages.
**
** 'ras' is the device raster of the screen with which the
** colormap is associated.
**
** The argument 'installed' is 1 if the colormap being
** grabbed is currently installed in the hardware,
** otherwise it is zero.
**
** The flag argument is 0 for old-style grabs, 1 for new-style
**
** Returns:
**
**	NULL on error, otherwise pointer to Grabbedcmap
**	structure.
**
** Called by:
**
**	"Grab colormap" protocol request
*/


/*ARGSUSED*/
Grabbedcmap *
sh_cmapgrab_grab(ras,installed,flag)
	RASTER	ras ;
	int	installed,
		flag ;
{
	CMAP	cmap ;

	cmap = Get_Raster(ras,RAS_CMAP) ;

	return sh_cmapgrab_grab_create(ras, ras->ras_screen, cmap,
	    installed, flag) ;
}



/*****
 *
 * sh_cmapgrab_grab_ct(ct, flag)
 *
 * Same as sh_cmapgrab_grab, but intended to be called from the CT package.
 * Creates and initializes a Grabbedcmap structure.
 *
 * The saved RGB values are initialized to NULL.  Also
 * allocates cmap grab info and lock pages.
 *
 * 'ct' is the Colormap Translation Object with which the
 * colormap is associated.
 *
 * flag is 0 for old-style grabs, 1 for new-style
 *
 * Returns:
 *
 *	NULL on error, otherwise pointer to Grabbedcmap
 *	structure.
 *
 * Called by:
 *
 *	cmap_grab_ct() in ct.c
 */


/*ARGSUSED*/
Grabbedcmap *
sh_cmapgrab_grab_ct(ct, flag)
	CT	ct ;
	int	flag;
{
	CMAP	cmap ;

	cmap = ct->CT_screen->SCR_CMAPS[ct->CT_HW_CMAP] ;

	return sh_cmapgrab_grab_create(NULL,
			ct->CT_screen, cmap, ct->CT_INSTALLED, flag) ;
}



/******************************************
 *
 * cmapgrab_multigrab: Server Side
 *
 *	Grabbedcmap	*infop;		INPUT
 *		pointer to colormap_info
 *
 *	returns non-zero	if grabbing a single colormap from 
 *				multiple clients is supported
 *
 *	returns 0		otherwise
 *
 *****************************************/

int
sh_cmapgrab_multigrab(infop)
        Grabbedcmap     *infop ;
{
	u_long multi;

	switch( infop->cm_locktype )
	{
	  case CM_LOCKDEV:
	    if (ioctl(infop->cm_sdevfd,GRABLOCKINFO,&multi)<0) 
		return(0);
	    return (multi);
	  case CM_WINLOCK:
	    return(1);
	}
}


/******************************************
 *
 * cmapgrab_release: Server Side
 *
 *	cleanup  Colormap Grabber:
 *		unmap lock page
 *		tell kernel to free lock page
 *		close shared memory file
 *		unmap colormap_info pointer
 *		unlink colormap info from global list
 *
 *	arguments:
 *
 *	Grabbedcmap	*infop;		INPUT
 *		pointer to colormap_info
 *
 *	int		flag		INPUT
		0 for old-style grabs, 1 for new-style
 *
 *	returns 0 if anything doesn't go right.
 *	returns -1 if all is well.
 *
 *****************************************/

int
sh_cmapgrab_release(infop, flag)
	Grabbedcmap	*infop ;
	int		flag;
{
	char	fn[sizeof(GRABFILE)+NDIGITS+1];
	char	*lockp, *unlockp ;
	int	infofd, devfd ;
	int	cmaplen, filelen ;
	int	cookie ;
	int	rval = -1 ;
	int	locktype ;

	sprintf(fn, "%s%08x", GRABFILE, infop->cm_filesuffix) ;

	lockp = (char *) infop->cm_slockp ;
	unlockp = (char *) infop->cm_sunlockp ;
	infofd = infop->cm_sinfofd ;
	devfd = infop->cm_sdevfd ;
	cmaplen = infop->cm_reallen ;
	filelen = sizeof(Grabbedcmap) + 3*cmaplen*sizeof(short) + 4*cmaplen ;
	cookie = infop->cm_cookie ;

	locktype = infop->cm_locktype ;

	sh_cm_lock(infop) ;
	infop->cm_scount = ++infop->cm_count ;	/* inform clients of change */
	infop->cm_installed = 0 ;	/* inhibit client modifications */
	infop->cm_slockcnt = 1 ;	/* force unlock */
	sh_cm_unlock(infop) ;

	if (munmap((caddr_t)infop, filelen) < 0 ) rval = 0 ;
	if (infofd != -1 && close(infofd) < 0 ) rval = 0 ;

	sh_wg_release_lockpages(devfd, locktype, cookie, lockp, unlockp) ;
	sh_cmapgrab_delcmap(infop);

	unlink(fn);

	return(rval);
}




/******************************************
 *
 * sh_cmapgrab_get_ptrs: Server Side
 *
 *	Server wants pointers to red,green,blue,flags arrays
 *
 *	arguments:
 *
 *	Grabbedcmap	*infop;			INPUT
 *		pointer to colormap_info
 *	short		**rp, **gp, **bp ;	OUTPUT
 *	u_char		**fp,*rsp,*gsp,**bsp ;	OUTPUT
 *		returned pointers
 *
 *
 *****************************************/

void
sh_cmapgrab_get_ptrs(infop, start, len, rp,gp,bp,fp,rsp,gsp,bsp)
	Grabbedcmap	*infop ;
	int		*start, *len ;
	short		**rp,**gp,**bp ;
	u_char		**fp,**rsp,**gsp,**bsp ;
{
	assert(start && len && rp && gp && bp && fp) ;

	*start = infop->cm_start ;
	*len = infop->cm_len ;
	*rp = (short *) ( (u_char *)infop + infop->cm_shadowofs ) ;
	*gp = *rp + infop->cm_reallen ;
	*bp = *gp + infop->cm_reallen ;
	*fp = (u_char *)infop + infop->cm_shadowofs +
		3 * sizeof(short) * infop->cm_reallen ;
	if( rsp != NULL )
	{
	  assert(gsp && bsp) ;
	  *rsp = *fp + infop->cm_reallen ;
	  *gsp = *rsp + infop->cm_reallen ;
	  *bsp = *gsp + infop->cm_reallen ;
	}
}



/* initialize data structures */

static	int
sh_cmapgrab_init()
{
	int	i ;
	sh_cmapgrab_initialized = 1 ;
}


/* print error message and return NULL */

static Grabbedcmap *
errret(msg,filesuffix)
	char	*msg ;
	int	filesuffix ;
{
#ifdef	DEBUG
	fprintf(stderr, "X11 colormap-grab: %s, %s\n",
		msg, sys_errlist[errno]) ;
#endif	/* DEBUG */
	return NULL ;
}


static int
sh_cmapgrab_addcmap(infop)
Grabbedcmap     *infop;
{
	register CMAP_RECORD	*recp;

	recp = (CMAP_RECORD *) malloc(sizeof(CMAP_RECORD));
	if (recp == 0)
		return -1;
	recp->next = grab_cm_list;
	grab_cm_list = recp;
	recp->infop = infop;
	return 0;
}

static int
sh_cmapgrab_delcmap(infop)
Grabbedcmap	*infop;
{
	register CMAP_RECORD	*recp, **prevp;

	prevp = &grab_cm_list;
	recp = grab_cm_list;
	while (recp) {
		if (recp->infop == infop) {
			*prevp = recp->next;
			free(recp);
			return 0;
			}
		prevp = &recp->next;
		recp = recp->next;
		}
	return -1;
}

static int
get_unique_cm_filesuffix()
{
extern		int	connection_number;
		int	filesuffix;
		int	match;
register	CMAP_RECORD *recp;

	do {
		filesuffix = (++cm_filesuffix) & 0x00FFFFFF;
		if (filesuffix == 0)
			++filesuffix, ++cm_filesuffix;
		filesuffix = (connection_number << 24) | filesuffix;
		match = 0;
		for (recp = grab_cm_list; recp != NULL; recp = recp->next) {
			if (recp->infop->cm_filesuffix == filesuffix) {
				match++;
				break;
				}
			}
	} while (match);
	return(filesuffix);
}


#else	SH_USER		/* user shapes */

/*
** set colormap grabbing for a raster
**
** 'ras' is the device raster of the screen with which the
** colormap is associated.
**
** The cookie is the colormap grabber cookie provided by the
** server.
**
** Returns:
**
**	NULL on error, otherwise pointer to Cmap_Grab
**	structure.
**
*/


/*ARGSUSED*/
Grabbedcmap *
sh_cmapgrab_grab_usr(ras,cookie)
	RASTER	ras ;
	u_long	cookie ;
{
	Grabbedcmap	*infop, tmp ;
	Cmap_Grab	*cmap_grab ;
	char		fn[sizeof(GRABFILE)+NDIGITS+1];
	char		*lockp;
	char		*lock;
	char		*unlock ;
	int		devfd, infofd ;
	int		filesuffix;
	int		cmaplen ;
	int		len, filelen ;

	devfd = ras->ras_screen->SCR_DEV_FD ;

	/* open the file.  Read in enough data to find out long it is. */

	sprintf(fn, "%s%08x", GRABFILE, cookie) ;

        if ((infofd = open(fn,O_RDWR,0666))<0)
	    return errret("can't open info page, ", fn) ;

	if( read(infofd, &tmp, sizeof(tmp)) != sizeof(tmp) )
	{
	    close(infofd) ;
	    return errret("info page too short", fn) ;
	}

	if( tmp.cm_magic != CMMAGIC )
	{
	    close(infofd) ;
	    return errret("invalid magic number", fn) ;
	}

	cmaplen = tmp.cm_reallen ;

	filelen = sizeof(Grabbedcmap) + 3*cmaplen*sizeof(short) + cmaplen ;
	len = 2*CM_PAGESZ + filelen ;

	lockp = (char *)valloc((unsigned)len);
	if (lockp == NULL)
	    return(NULL);	/* OOM OK */

	lock = (char *)mmap(lockp,
		CM_PAGESZ,
		PROT_READ|PROT_WRITE,
		MAP_FIXED|MAP_SHARED|_MAP_NEW,
		devfd, (off_t)cookie);

	if (lock == (char *)-1)
	{
	    free(lockp);
	    close(infofd) ;
	    return errret("can't map lock page",tmp.cm_devname) ;
	}

	unlock = (char *) mmap(lockp+CM_PAGESZ,
		  CM_PAGESZ,
		  PROT_READ|PROT_WRITE,
		  MAP_FIXED|MAP_SHARED|_MAP_NEW,
		  devfd,(off_t)cookie) ;

	if( unlock == (char *)-1 )
	{
	    munmap(lock,CM_PAGESZ);
	    free(lockp);
	    close(infofd) ;
	    return errret("can't map unlock page", tmp.cm_devname) ;
	}


        infop = (Grabbedcmap *)mmap(lockp+2*CM_PAGESZ,
			filelen,
			PROT_READ|PROT_WRITE,
			MAP_FIXED|MAP_SHARED,
			infofd,
			(off_t)0);

	if (infop == (Grabbedcmap *)-1)
	{
	    munmap(lock,CM_PAGESZ);
	    munmap(lockp+CM_PAGESZ,CM_PAGESZ);
	    free(lockp);
	    close(infofd);
	    return errret("can't map info page", fn) ;
	}

	/* fill in the misc stuff */
	if( (cmap_grab = (Cmap_Grab *)malloc(sizeof(Cmap_Grab))) == NULL )
	{
	    munmap(lock,CM_PAGESZ);
	    munmap(lockp+CM_PAGESZ,CM_PAGESZ);
	    free(lockp);
	    close(infofd);
	    return errret("malloc failed", "") ;	/* OOM OK */
	}

	cmap_grab->cm_info = infop ;
	cmap_grab->cm_client = (caddr_t) ras ;
	cmap_grab->cm_count = 0 ;
	cmap_grab->cm_cinfofd = infofd ;
	cmap_grab->cm_cdevfd = devfd ;
	cmap_grab->cm_clockp = (u_long *) lock ;
	cmap_grab->cm_cunlockp = (u_long *) unlock ;
	cmap_grab->cm_lockcount = 0 ;

	return(infop);
}



/******************************************
 *
 * cmapgrab_release_usr: User Shapes
 *
 *	cleanup  Colormap Grabber:
 *		unmap lock page
 *		close shared memory file
 *		unmap colormap_info pointer
 *
 *	arguments:
 *
 *	Cmap_Grab	*infop;		INPUT
 *		pointer to colormap_info
 *		This pointer becomes invalid after this call.
 *
 *	returns -1 if anything doesn't go right.
 *	returns 0 if all is well.
 *
 *****************************************/

int
sh_cmapgrab_release_usr(infop)
	Cmap_Grab	*infop ;
{
	char	fn[sizeof(GRABFILE)+NDIGITS+1];
	char	*lockp, *unlockp ;
	int	infofd, devfd ;
	int	cmaplen, filelen ;
	int	cookie ;
	int	rval = 0 ;

	sprintf(fn, "%s%08x", GRABFILE, infop->cm_info->cm_cookie) ;

	lockp = (char *) infop->cm_clockp ;
	unlockp = (char *) infop->cm_cunlockp ;
	infofd = infop->cm_cinfofd ;
	devfd = infop->cm_cdevfd ;
	cmaplen = infop->cm_info->cm_reallen ;
	filelen = sizeof(Grabbedcmap) + 3*cmaplen*sizeof(short) + cmaplen ;

	if( munmap(lockp,CM_PAGESZ) < 0 )  rval = -1 ;
	if( munmap(unlockp,CM_PAGESZ) < 0 ) rval = -1 ;
	if( munmap(infop,filelen) < 0 ) rval = -1 ;
	free(lockp);
	free(infop) ;
	close(infofd);

	unlink(fn);

	return(rval);
}



/******************************************
 *
 * sh_cmapgrab_write: User Shapes
 *
 *	Write colormap to hardware and to shared memory file as appropriate
 *
 *	arguments:
 *
 *	Cmap_Grab	*infop;		INPUT
 *		pointer to colormap_info
 *	CMAP_data	data		INPUT
 *		pointer to colormap data
 *	int		format		INPUT
 *		format of data
 *
 *	returns -1 if anything doesn't go right.
 *	returns 0 if all is well.
 *
 *****************************************/

void
sh_cmapgrab_write(cmap_grab, data, format)
register Cmap_Grab	*cmap_grab ;
	CMAP_RGB_UNPACKED data ;
	int		format ;
{
register Grabbedcmap	*infop = cmap_grab->cm_info ;
	RASTER		ras = (RASTER) cmap_grab->cm_client ;
	CMAP		cmap = Get_Raster(ras, RAS_CMAP) ;
	u_char		*fp ;
	int		n ;

	sh_cm_lock(cmap_grab) ;

	/* put data into colormap */
	cmap = Get_Raster(ras, RAS_CMAP) ;
	Write_Cmap(cmap, data, format) ;

	/* also put data into shared memory */
	update_shm(infop,cmap) ;

	/* flag entries as changed */
	fp = (u_char *)infop + infop->cm_shadowofs +
		3 * infop->cm_reallen * sizeof(u_short) + data->index ;
	for( n=data->count; --n >= 0; *fp++ = 1 ) ;

	/* write to hardware if installed */
	if( infop->cm_installed )
	/*FIXME: NYI (this is user shapes) */

	sh_cm_unlock(cmap_grab) ;
}



/******************************************
 *
 * sh_cmapgrab_read: User Shapes
 *
 *	Read colormap from shared memory
 *
 *	arguments:
 *
 *	Cmap_Grab	*infop;		INPUT
 *		pointer to colormap_info
 *	CMAP_data	data		INPUT
 *		pointer to colormap data
 *	CMAP_FORMAT	format		INPUT
 *		format of data
 *
 *****************************************/

sh_cmapgrab_read(cmap_grab, data, format)
register Cmap_Grab	*cmap_grab ;
	CMAP_RGB_UNPACKED data ;
	int		format ;
{
register Grabbedcmap	*infop = cmap_grab->cm_info ;
	RASTER		ras = (RASTER) cmap_grab->cm_client ;
	CMAP		cmap = Get_Raster(ras, RAS_CMAP) ;
	short		*shadow ;

	sh_cm_lock(cmap_grab) ;

	/* copy shared memory to cmap */
	update_cmap(infop,cmap) ;

	/*FIXME (this is user shapes) */

	sh_cm_unlock(cmap_grab) ;
}

static Grabbedcmap *
errret(msg,file)
	char	*msg, *file ;
{
#ifdef	DEBUG
	fprintf(stderr, "colormap-grab: %s%s, %s\n",
		msg, file, sys_errlist[errno]) ;
#endif	/* DEBUG */
	return NULL ;
}

#endif	SH_USER

#endif	CMAPGRAB
