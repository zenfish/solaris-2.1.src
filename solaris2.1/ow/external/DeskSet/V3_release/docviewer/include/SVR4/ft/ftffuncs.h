/*static char *sccsid="@(#) ftffuncs.h (1.2)  10:13:31 13 Oct 1992";			

   ftffuncs.h -- function prototypes for document text filters		

  | Who Rel  Date     | Comment
  |-------------------|---------------------------------		
  | bf  5.0E 91/04/11 | FTHANSIC: ftfprntf prototype
  | rtk 5.0C 90/06/07 | avoid nested comments				
  | KRL 5.0C 90/05/29 | ftmfpbuf(unsigned, ... );			
  | bf  5.0  89/11/09 | test fthndl_h instead of ftgtyp_h; drop FTPD,FTFL
  | DG	5.0  89/10/03 | add ftihflin(),ftffmemo; change ftufcs(),ftuscs()
  | bf  4.6  89/04/04 | FTPL						
  | DG	4.6  89/02/10 | add ftfxaopn()					
  |-------------------|---------------------------------		

  | Fulcrum Ful/Text Copyright (c) Fulcrum Technologies Inc. 1984 - 1990.
  | All rights strictly reserved.
  | This is an unpublished work; reproduction, disclosure, or re-creation
  | of embodied computer programs or algorithms is prohibited.    */

/* WHERE POSSIBLE, PLEASE MAINTAIN IN ALPHABETICAL ORDER BY FUNCTION NAME */

	/* the function prototypes in this file require ftfb.h
	   but not fthandle.h; the rest are in ftgfuncs.h */

extern int		ftfbchk FTPL((FTFB *));
extern FTFT *		ftfbinit FTPL((FTFB *));
extern FTFB *		ftfdopen FTPL((int, char *));
extern int		ftfdper FTPL((FTFB *, long));
extern void		ftffmemo FTPL((char FAR *, int, FTFFB FAR *));
extern int PASCAL	ftffpbuf FTPL((FTFFB FAR *));
extern void		ftfmemo FTPL((char *, int, FTFB *));
extern FTFB *		ftfoopen FTPL((char *, char *, int));
extern FTFB *		ftfopen FTPL((char *, char *));
extern int		ftfopfin FTPL((FTFB *));
extern FTFB *		ftfopint FTPL((int, char *, char *, FTFT **));
extern void		ftfpbchk FTPL((int, FTFB *, int));
extern int PASCAL	ftfpbuf FTPL((FTFB *));
extern FTFT *		ftfpbint FTPL((FTFB *));
#ifdef	FTHANSIC
extern int		ftfprntf(FTFB *, char *, ...);
#endif
extern FTFB *		ftfsdopn FTPL((int, int, char *));
extern FTFB *		ftfsopen FTPL((char *, char *));
extern int		ftftclose FTPL((FTFB *));
extern FTFB * PASCAL	ftfubop FTPL((char *, char *));
extern FTFB * PASCAL	ftfufop FTPL((FTFB *, int, int (PASCAL *)(), int));
extern int PASCAL	ftfxaopn FTPL((int, FTFB *, int, int, int, int));
extern int PASCAL	ftfxtopn FTPL((int, int, FTFB *, int (PASCAL *)(),
			    int));

extern long PASCAL	ftihflin FTPL((FTFFB FAR *));
extern int		ftmfclos FTPL((FTFFB FAR *));
extern int		ftmfgbuf FTPL((FTFFB FAR *));
extern int		ftmfpbuf FTPL((unsigned, FTFFB FAR *));
extern int		ftmfseek FTPL((FTFFB FAR *, FTFT *));
extern int		ftmftell FTPL((FTFFB FAR *, FTFT *));

extern int PASCAL	ftucseq FTPL((FTFB *, unsigned[], int, int, char *,
			    int));
extern int PASCAL	ftufcs FTPL((FTFB *, char FAR *, int *));
extern int		ftufis FTPL((FTFB *, int *));
extern long		ftufls FTPL((FTFB *, int *));
extern int PASCAL	ftuscs FTPL((FTFB *, char FAR *, int *));

#ifdef	fthndl_h
#include "ftgfuncs.h"
#endif
