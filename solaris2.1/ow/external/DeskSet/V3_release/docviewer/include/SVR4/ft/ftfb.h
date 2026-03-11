/*static char *sccsid="@(#) ftfb.h (1.2)  10:13:30 13 Oct 1992";			

   ftfb.h  - typedefs for filters					

  | Who Rel  Date     | Comment
  |-------------------|---------------------------------		
  | bf  5.0D 90/08/02 | add ftfb_bh					
  | rtk 5.0C 90/06/07 | avoid nested comments				
  | ah  5.0  90/05/18 | added comments					
  | bf  5.0  89/11/07 | include fthandle.h instead of ftgtypes.h	
  | DG	5.0  89/08/18 | include ftgtypes.h FTHNET or not		
  | DG	5.0  89/08/17 | add ftfb_apih to FTFFB				
  | bf  4.6  89/03/20 | rename FTHNET fields				
  | cs	4.6  88/12/23 | FTFFB elements ftfb_poff & ftfb_appl now FAR	
  | DG	4.6  88/12/22 | move FTNTAB to ftgtypes.h			
  | rtk 4.6  88/12/07 | add FTFFB					
  |-------------------|---------------------------------		

  | Fulcrum Ful/Text Copyright (c) Fulcrum Technologies Inc. 1984 - 1990.
  | All rights strictly reserved.
  | This is an unpublished work; reproduction, disclosure, or re-creation
  | of embodied computer programs or algorithms is prohibited.    */

#ifndef ftfb_h
#ifndef	fthndl_h
#include "fthandle.h"		/* for FTNFH and FTAPIH definitions */
#endif

#define ftfb_h  1

typedef long     FTFT;          /* ptr to area used by ftftell, ftfseek */

typedef struct  _FTFB {   /* control block used by input filters */
#ifdef	FTHNET
	/* these elements only used if file is remote */
	long		ftfb_rfh;	/* remote FTFB handle */
	FTNFH		ftfb_nfh;	/* virtual circuit connection */
#endif	/*FTHNET*/
	UCHAR           *ftfb_ptr;      /* current char within buffer */
	UCHAR           *ftfb_base;     /* buffer address */
	FTFT            *ftfb_poff;     /* ptr to area used for ftftell info*/
	struct  _FTFB	*ftfb_next;     /* ptr to next FTFB in chain */
		/* pointers to the filter functions */
	struct  _FTFB	*(*ftfb_reop)();
	int		(*ftfb_close)(); /* ptr to filter's close function */
	int		(*ftfb_fbuf)(); /* ptr to filter's fillbuf function */
	int		(*ftfb_pbuf)(); /* ptr to filter's flushbuf function */
	int		(*ftfb_tell)(); /* ptr to filter's tell function */
	int		(*ftfb_seek)(); /* ptr to filter's seek function */
	int		(*ftfb_latr)(); /* ptr to lib filter's latr function */
	UCHAR		*ftfb_appl;	/* ptr to filter specific data block */
	UCHAR		*ftfb_edit;     /* filter-specific editor name */
	short		ftfb_cnt;       /* bytes remaining in buffer */
	short		ftfb_bsiz;      /* buffer length */
	short		ftfb_file;      /* returned by open() */
	unsigned	ftfb_tsize;     /* size of info returned by ftftell */
	USHORT		ftfb_flag;      /* see ftftypes.h */
	USHORT		ftfb_flg2;      /* filter-specific */
	FTBH		ftfb_bh;	/* for ftbfopen() */
} FTFB;


/* control block used when buffer must be in FAR memory, e.g. for	*/
/* minifile stream object.						*/

typedef struct  _FTFFB {
#ifdef	FTHNET
	/* these elements only used if file is remote */
	long		ftfb_rfh;	/* remote FTFB handle */
	FTNFH		ftfb_nfh;	/* virtual circuit connection */
#endif	/*FTHNET*/
	UCHAR	FAR	*ftfb_ptr;      /* current char within buffer */
	UCHAR	FAR	*ftfb_base;     /* buffer address */
	FTFT FAR        *ftfb_poff;     /* ptr to area used for ftftell info*/
	struct  _FTFFB FAR	*ftfb_next;     /* ptr to next FTFB in chain */
		/* pointers to the filter functions */
	struct  _FTFB FAR	*(*ftfb_reop)();
	int		(*ftfb_close)();
	int		(*ftfb_fbuf)();
	int		(*ftfb_pbuf)();
	int		(*ftfb_tell)();
	int		(*ftfb_seek)();
	int		(*ftfb_latr)();
	UCHAR FAR	*ftfb_appl;
	FTAPIH		ftfb_apih;	/* API handle */
	short		ftfb_cnt;       /* bytes remaining in buffer */
	short		ftfb_bsiz;      /* buffer length */
	short		ftfb_file;      /* returned by open() */
	unsigned	ftfb_tsize;     /* size of info returned by ftftell */
	USHORT		ftfb_flag;      /* see ftftypes.h */
	USHORT		ftfb_flg2;      /* filter-specific */
} FTFFB;


typedef struct  _FTFILTT {
	char    *fid;           /* filter id */
	FTFB    *(*ptr_open)(); /* ptr to filter open function */
} FTFILTT;

/* pull in the function prototypes requiring FTFB definition */
#include "ftffuncs.h"

#endif  /* ftfb_h */
