/*static char *sccsid="@(#) ftgfuncs.h (1.2)  10:13:34 13 Oct 1992";			

   ftgfuncs.h - extern function declarations for parameter checking	

  | Who Rel  Date     | Comment
  |-------------------|---------------------------------		
  | rtk 5.0C 90/06/07 | avoid nested comments				
  | DG	5.0C 90/03/08 | ftshcfld replaces ftfxcxtr			
  | DG	5.0B 90/02/21 | ftfsffbf -> ftfsfgbf				
  | DG	5.0B 90/01/10 | ftmfxsio					
  | bf  5.0B 90/01/03 | ftshocat					
  | bf  5.0  89/11/03 | ftbindex,ftbistrt,ftshstrt,ftnfgfnd		
  | ah  5.0  89/11/01 | Removed ftcdup() - it is no longer supported.	
  | bf  5.0  89/11/01 | Windows: temp. reset retval of ftbindex to FTIH	
  | SM  5.0  89/11/01 | added argument to ftppfrep()			
  | DG  5.0  89/10/31 | some catalog stream functions moved to ftfgfunc.h
  | ah  5.0  89/10/30 | Catalog stream functions added			
  | DG	5.0  89/10/20 | ftuc?(),ftu?c(),ftu?scnl(),ftusstr(): FTDLFAR->FAR
  | SM  5.0  89/10/06 | add ftppallp(),ftppptoh(),ftpphtop(),ftppfrep()	
  | AH  5.0  89/09/05 | ftcalcsp moved to ftpfuncs.h			
  | KRL 5.0  89/09/05 | ftcalcsp(FTBB, ...)				
  | DG	5.0  89/09/05 | ftsmopen(), ftsmclse()				
  | DG	5.0  89/07/25 | MS-Windows: move ftumnrlc() here from fthio.h	
  | DG	5.0  89/07/12 | API repackaging					
  | DG	5.0  89/06/19 | fix ftugdfs() prototype (FAR -> FTDLFAR)	
  | DG	5.0  89/06/14 | ftudatr(), ftugdfs(): PASCAL; FTDLFAR parameters
  | DG	4.6B 89/05/30 | ftfrsdos()					
  | cs  4.6  89/05/26 | add ftsgkey(), ftsgwght(), ftswrix()		
  | DG	4.6  89/04/24 | ftpminit() returns FTHNDL; add ftpmstat()	
  | DG	4.6  89/04/18 | drop ftumnalc(), ftumnfre() for MS-Windows	
  | DG	4.6  89/04/14 | change ftpmsstk()				
  | cs  4.6  89/04/06 | add ftmfrtel(), ftmfrsek()			
  | cs  4.6  89/04/06 | remove ftmfradd,ftmfrset, change ftmfrget ftmfrput
  | pbc 4.6  89/04/05 | VMS: reinstate ftufatr KLUGE ("..." not yet supp.)
  | DG	4.6  89/02/23 | add ftfxh...(), ftuwslnh()			
  | bf  4.6  89/03/20 | merge ftfuncs.h, ftgfuncs.h; use FTPD,FTPL	
  | cs	4.6  89/02/28 | add minifile routines				
  | DG	4.6  89/01/06 | change ftu?scnl(), ftusstr()			
  | DG	4.6  88/12/22 | change parms ftntstr(); add fttrtget(),fttrtrls()
  | DG	4.6  88/12/20 | add ftuint21 for MSDOS				
  | DG	4.6  88/12/14 | change parameters to date conversion functions	
  | spa 4.6  88/12/13 | change ftfropen() parameters to FAR		
  | rtk 4.6  88/11/21 | ftumfalc, ftumffre moved to ftgmem.h		
  |-------------------|---------------------------------		

  | Fulcrum Ful/Text Copyright (c) Fulcrum Technologies Inc. 1984 - 1990.
  | All rights strictly reserved.
  | This is an unpublished work; reproduction, disclosure, or re-creation
  | of embodied computer programs or algorithms is prohibited.    */

/* this file is included by several different header files to get
   function prototypes for public functions */

/* WHERE POSSIBLE, PLEASE MAINTAIN IN ALPHABETICAL ORDER BY FUNCTION NAME */

#ifdef	ftbtyp_h
extern int		ftbcreate FTPL((FTFIG *, char *, char *, char *,
			    char **, int, long *, int));
extern int		ftbgparm FTPL((FTFIG *, char *, char *, long *));
extern int		ftbindex FTPL((FTFIG *, long, long, int));
extern FTBH		ftbopen FTPL((FTFIG *, char *, char *));
extern int		ftbremove FTPL((FTFIG *));

extern int PASCAL	ftnfgfnd FTPL((char FAR *, FTFIG FAR *));
#ifdef	FTHNET
extern int		ftnfind FTPL((char *, FTFIG *));
#endif

extern int		ftufgfnd FTPL((char *, FTFIG *));
extern int		ftufgset FTPL((FTFIG *, char *));
extern char FAR * PASCAL ftufigs FTPL((FTFIG FAR *, char FAR *));
extern int PASCAL	ftusfig FTPL((char FAR *, FTFIG FAR *));
#endif	/*ftbtyp_h*/

#ifdef	ftctyp_h
extern int		ftciinit FTPL((FTCH, FTCINFO *, char **, int *));
extern int		ftcmget FTPL((FTCINFO *, FTCMH, unsigned, long *));
extern FTCMH		ftcmopen FTPL((FTCH, FTCINFO *, FTCMH, long *, long *));
extern int		ftcmvcc FTPL((FTCINFO *, FTCMH, FTVCC, unsigned *,
			    long *));
extern int		ftcread FTPL((FTCH, FTCINFO *, int));
extern int		ftcrewrt FTPL((FTCH, FTCINFO *, FTCINFO *, int));
extern int		ftcsdup FTPL((FTCH, FTCINFO *, FTCID, FTCINFO *, int));
extern int		ftcsget FTPL((FTCH, FTCEST *, int));
extern int		ftcsrblk FTPL((FTAPIH, FTCH, FTCINFO *, int, int,
			    FTFID *, int, char *, int));
extern int		ftcwrt FTPL((FTCH, FTCINFO *));

extern int PASCAL	ftfucfmt FTPL((FTCINFO *, int[], int, USHORT, char *,
			    int, int));
extern int PASCAL	ftfxcget FTPL((FTBH, FTSH, FTCID, FTCH, FTCINFO *,
			    int, int *));
extern int PASCAL	ftfxdopn FTPL((int, FTBH, FTSH, FTCID, FTCH, FTCINFO *,
			    int, int, int, int, int *));
extern int PASCAL	ftfxpmrg FTPL((int, FTBH, FTSH, FTCID, FTCH,
			    FTCINFO *, int, int *));

extern int PASCAL	ftshcfld FTPL((FTAPIH, FTSH, FTCID, FTCINFO *,
			    unsigned, char *, unsigned, unsigned,
			    unsigned *));
extern int		ftshocat FTPL((FTAPIH, FTSH, FTCINFO *, FTCID, int *));
extern int		ftsocat FTPL((FTSH, FTCINFO *, int *));
#endif	/*ftctyp_h*/

#ifdef	ftfb_h
#ifdef	ftbtyp_h
extern FTFB *		ftbfblog FTPL((FTFIG *));
#endif	/*ftbtyp_h*/
#ifdef	ftctyp_h
#ifdef	ftutyp_h
extern int		ftbfatr FTPL((FTBH, FTCINFO *, FTFB *, int, FTFATR *));
#endif	/*ftutyp_h*/
extern FTFB *		ftbfopen FTPL((FTBH, FTCINFO *));
extern int		ftcsread FTPL((FTAPIH, FTCH, FTFB **, FTCINFO *, 
			    int, int, FTFID *, int));
extern int		ftcsrwrt FTPL((FTAPIH, FTCH, FTCINFO *, FTFB **, int));
extern int		ftcssdup FTPL((FTAPIH, FTCH, FTFB **, FTCINFO *, 
			    FTCID, FTCINFO *, int, int, FTFID *, int));
extern int		ftcswrt FTPL((FTAPIH, FTCH, FTFB **, FTCINFO *));
#endif	/*ftctyp_h*/
extern FTFFB FAR * PASCAL ftfsfdop FTPL((FTAPIH, int, int, char FAR *));
extern int		ftfsfgbf FTPL((FTFFB FAR *));
extern FTFFB FAR * PASCAL ftfsfopn FTPL((FTAPIH, char FAR *, char FAR *));
extern int		ftfsfsek FTPL((FTFFB FAR *, long FAR *));
extern int		ftfsftel FTPL((FTFFB FAR *, long FAR *));
extern FTFB * PASCAL	ftfuopen FTPL((FTFB *, FTBH, FTSH, int, int));
extern FTFFB FAR * PASCAL ftmfsopn FTPL((FTMFFH, FTMFOH, unsigned, char FAR *));
extern int PASCAL	ftmfxsio FTPL((FTAPIH, unsigned, char FAR *,
			    short FAR *, unsigned, FTFFB FAR * FAR *));
#endif	/*ftfb_h*/
