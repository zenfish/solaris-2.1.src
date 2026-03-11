/*static char *sccsid="@(#) ftutypes.h (1.2)  10:13:37 13 Oct 1992";			

   ftutypes.h -- public typedefs for utility functions			

  | Who Rel  Date     | Comment
  |-------------------|---------------------------------		
  | DAT 5.0D 90/08/11 | SM: VM port					
  | rtk 5.0C 90/06/07 | avoid nested comments				
  | KRL 5.0  89/11/11 | ftudatr() ftufach() ftufatr() from fthio.h	
  | bf	5.0  89/11/06 | Created.					
  |-------------------|---------------------------------		

  | Fulcrum Ful/Text Copyright (c) Fulcrum Technologies Inc. 1984 - 1990.
  | All rights strictly reserved.
  | This is an unpublished work; reproduction, disclosure, or re-creation
  | of embodied computer programs or algorithms is prohibited.    */

#ifndef	ftutyp_h
#define ftutyp_h
#ifndef	ftgcon_h
#include "ftgconst.h"
#endif
#ifndef	fthndl_h
#include "fthandle.h"
#endif

	/* device for ftufatr(), ftudatr() */
typedef struct _FTDEV	{
	int	dev;
}	FTDEV;

	/* file attributes from ftufatr() */
typedef	struct	_FTFATR	{
	long	ftufsize;		/* file length in bytes */
#ifdef	FTHUNIX
	long	ftufino;		/* inode number */
#endif
	FTTIME	ftufdate;		/* last modified date/time */
	FTTIME	ftufctime;		/* time of file's last status change */
	short	ftufmode;		/* file mode */
	USHORT	ftufuid;		/* file owner's user id */
	USHORT	ftufgid;		/* file owner's group id */
	FTDEV	ftufdev;		/* device */
}	FTFATR;

	/* bit code structure */
typedef struct 	_FTBCODE	{
	long  bit;	/* bit value */
	char *str;	/* ASCII code for corresponding bit value */
} 	FTBCODE;

typedef struct 	_FTDATR	{
	long		ftudfree;		/* total device free bytes  */
	long		ftudbpc;		/* bytes per cluster	    */
	unsigned long	ftudinod;		/* number of free inodes    */
	int		ftudmode;		/* success flags	    */
#ifdef	FTHMSDOS
	char		ftudname[FTGDEVSZ];	/* filsys name		    */
#else
	char		ftudname[FTGPATHSZ];	/* filsys name		    */
#endif
}	FTDATR;

	/* function prototypes */
#define	ftudatr(devp,f,datrp)		ftudgatr(ftapih,devp,f,datrp)
extern int PASCAL	ftudgatr FTPL((FTAPIH, FTDEV FTDLFAR *, int,
				FTDATR FTDLFAR *));
#ifndef FTHVMCMS
#define	ftufatr(fn,flags,fatrp,rfd)	ftufgatr(ftapih,fn,rfd,flags,fatrp)
extern int PASCAL	ftufgatr FTPL((FTAPIH, char FAR *, int,
				unsigned, FTFATR FAR *));
#else
#define ftufatr(fn,flags,fatrp,rfd,par) ftufgatr(ftapih,fn,rfd,flags,fatrp,par)
extern int PASCAL	ftufgatr FTPL((FTAPIH, char FAR *, int,
				unsigned, FTFATR FAR *, char FAR *));
#endif /* FTHVMCMS */
#define	ftufach(fn,flags,fatrp,rfd)	ftufsatr(ftapih,fn,flags,fatrp,rfd)
extern int PASCAL	ftufsatr FTPL((FTAPIH, char FAR *, int, FTFATR FAR *,
				int));

#endif	/*!ftutyp_h*/
