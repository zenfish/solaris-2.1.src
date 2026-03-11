/*static char *sccsid="@(#) ftfgfunc.h (1.2)  10:13:31 13 Oct 1992";

   ftfgfunc.h -- prototypes which need both ftgtypes.h and ftfb.h

  | Who Rel  Date     | Comment
  |-------------------|---------------------------------
  | DG	5.0B 90/02/21 | ftfsffbf -> ftfsfgbf
  | DG  5.0  89/10/31 | some catalog stream functions moved from ftgfuncs.h
  | DG	5.0  89/10/04 | ftfsffbf(), ftfsfsek(), ftfsftel()
  | DG	5.0  89/08/18 | ftfsfdop(), ftfsfopn()
  | bf	4.6  89/04/05 | Created.
  |-------------------|---------------------------------

  | Fulcrum Ful/Text Copyright (c) Fulcrum Technologies Inc. 1984 - 1990.
  | All rights strictly reserved.
  | This is an unpublished work; reproduction, disclosure, or re-creation
  | of embodied computer programs or algorithms is prohibited.    */


/* WHERE POSSIBLE, PLEASE MAINTAIN IN ALPHABETICAL ORDER BY FUNCTION NAME */

	/* the prototypes in this file require both ftgtypes.h and ftfb.h */
	/* both ftgfuncs.h and ftffuncs.h will try to include this file if */
	/* the other has already been included */

extern int		ftbfatr FTPL((FTBH, FTCINFO *, FTFB *, int, FTFATR *));
extern FTFB *		ftbfblog FTPL((FTFIG *));
extern FTFB *		ftbfopen FTPL((FTBH, FTCINFO *));
extern int		ftcsread FTPL((FTAPIH, FTCH, FTFB **, FTCINFO *, 
			    int, int, FTFID *, int));
extern int		ftcsrwrt FTPL((FTAPIH, FTCH, FTCINFO *, FTFB **, int));
extern int		ftcssdup FTPL((FTAPIH, FTCH, FTFB **, FTCINFO *, 
			    FTCID, FTCINFO *, int, int, FTFID *, int));
extern int		ftcswrt FTPL((FTAPIH, FTCH, FTFB **, FTCINFO *));
extern FTFFB FAR * PASCAL ftfsfdop FTPD((FTAPIH, int, int, char FAR *));
extern int		ftfsfgbf FTPD((FTFFB FAR *));
extern FTFFB FAR * PASCAL ftfsfopn FTPD((FTAPIH, char FAR *, char FAR *));
extern int		ftfsfsek FTPD((FTFFB FAR *, long FAR *));
extern int		ftfsftel FTPD((FTFFB FAR *, long FAR *));
extern FTFB * PASCAL	ftfuopen FTPL((FTFB *, FTBH, FTSH, int, int));
extern FTFFB FAR * PASCAL ftmfsopn FTPD((FTMFFH, FTMFOH, unsigned, char FAR *));
