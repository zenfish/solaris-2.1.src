/*static char *sccsid="@(#) fthandle.h (1.4)  10:13:34 13 Oct 1992";

   fthandle.h -- typedefs for handles and other simple objects

  | Who Rel  Date     | Comment
  |-------------------|---------------------------------
  | bf  5.0E 91/04/15 | FTHANSIC: declare ftuprntf,ftusprnt with ...
  | DG	5.0D 90/08/15 | ftnfhloc: node, nfid parms -> (char FTDLFAR **)
  | DAT 5.0D 90/08/11 | SM: VM port
  | bf  5.0D 90/08/08 | define FTNFH unconditionally
  | bf  5.0D 90/08/07 | add FTAPIH parameter to ftnconn,ftnucon,ftnfhloc
  | swr	5.0D 90/07/27 | 90071001: added protos for ftcbfsiz(), ftcsetbf()
  | DG	5.0D 90/07/19 | test ftwind_h for ftuw?clp prototypes
  | ah  5.0D 90/06/28 | remove FTBIGCAT #ifdefs
  | rtk 5.0C 90/06/07 | avoid nested comments
  | swr 5.0C 90/05/31 | ftfusgr: first arg is unsigned[]
  | bf  5.0C 90/05/15 | FTHNULL
  | DG  5.0C 90/05/01 | ftubrk() ftufix() prototypes from fthio.h
  | DG	5.0C 90/04/27 | drop ftscopen()
  | DG	5.0C 90/04/12 | add ftshropn(); drop ftswinst()
  | bf  5.0C 90/03/28 | fix ftnconn,ftnucon prototypes
  | PW  5.0C 90/03/26 | add prototypes for ftuindx(), fturindx()
  | DG	5.0C 90/03/19 | add ftmfsutp
  | bf  5.0B 90/03/14 | add ftuclist prototype
  | bf  5.0B 90/03/02 | add ftbufdmp prototype (90030205)
  | DG	5.0B 90/02/28 | ftuw?clp
  | cs  5.0B 90/02/28 | prototype change for ftmfocrt(), ftmfoget()
  | DG	5.0B 90/02/21 | FTNOD
  | DG	5.0B 90/02/12 | ftapsize()
  | bf  5.0B 90/01/11 | change ftususer return value from void to int
  | DG	5.0A 90/01/10 | add ftmfxrio prototype
  | cs  5.0B 90/01/09 | add ftmfcobj() prototype
  | bf  5.0B 90/01/05 | FTREG
  | DG	5.0A 89/12/20 | change FTAPSH, various pool manager functions
  | bf  5.0A 89/12/15 | don't declare ftusleep if it's a macro
  | bf  5.0A 89/12/13 | ftusleep now takes a long, returns void
  | bf  5.0A 89/12/08 | ftubreak,ftustrap,ftusrest if not FTHNOSIG
  | bf  5.0  89/11/29 | revise ftshstrt; move FTAPSH,FTAPSP from ftsi.h
  | bf	5.0  89/11/16 | revise ftbistrt
  | bf	5.0  89/11/16 | typedef FTAH FTBH
  | ah  5.0  89/11/15 | Changed typedef for FTAH to USHORT
  | KRL 5.0  89/11/11 | ftfr...() from fthio.h
  | rtk 5.0  89/11/09 | add ftppseqp()
  | bf	5.0  89/11/06 | Created.
  |-------------------|---------------------------------

  | Fulcrum Ful/Text Copyright (c) Fulcrum Technologies Inc. 1984 - 1990.
  | All rights strictly reserved.
  | This is an unpublished work; reproduction, disclosure, or re-creation
  | of embodied computer programs or algorithms is prohibited.    */

#ifndef	fthndl_h
#define	fthndl_h
#ifndef	fthio_h
#include "fthio.h"
#endif
#ifdef FTHVMCMS
#include <types.h>
#endif

        /* scalar types */
typedef	long	FTCID;
typedef long	FTVCC;
#ifndef FTHVMCMS
typedef long	FTTIME;
#else
typedef time_t	FTTIME;
#endif
typedef USHORT	FTFID;

	/* handles */
typedef USHORT	FTAH;
typedef FTAH	FTBH;
typedef FTHNDL	FTCH;
typedef FTHNDL	FTCMH;
typedef FTHNDL	FTIH;
typedef FTHNDL	FTMFFH;		/* instance handle of FTMFFB */
typedef short	FTMFOH;		/* object handle, index into index block */
typedef int	FTMFRH;		/* handle for FTMFD structure */
typedef FTHNDL	FTNFH;
typedef FTHNDL	FTSH;
typedef FTHNDL	FTXH;

#define FTHNULL	((FTHNDL)0)

	/* generic structure type */
typedef struct	_FTSTRUC	{
	int	integer;
}	FTSTRUC;

	/* typedef for near/far pointers used as function return values */
#ifdef	FTHMSDOS
typedef	char NEAR *	FTNP;
typedef	char FAR *	FTFP;
#else	/*!FTHMSDOS*/
#ifdef	M_XENIX
typedef	char NEAR *	FTNP;
typedef	char FAR *	FTFP;
#else	/*!M_XENIX*/
typedef	char *	FTNP;
typedef	char *	FTFP;
#endif	/*!M_XENIX*/
#endif	/*!FTHMSDOS*/

	/* private typedefs used for API functions */
typedef FTSTRUC	*FTPDP;
typedef	USHORT	FTAPSH;			/* private structure handle */
typedef	FTNP	FTAPSP;			/* private structure pointer */

	/* API instance handle */
typedef	FTSTRUC FTDLFAR *	FTAPIH;

#ifndef	FTNOD
	/* provide external reference for global API handle declared in
	   ftpglob.h (for ftapiini()) */
extern	FTAPIH	ftgapih;	/* reserved global API handle */
	/* ftapih is undef'd in ftapi.h */
#define	ftapih	ftgapih
#endif	/*!FTNOD*/

	/* cause register declarations to go away if debugging */
#ifdef	FTDEBUG
#define FTREG
#else
#define FTREG	register
#endif

	/* FUNCTION PROTOTYPES */
/* WHERE POSSIBLE, PLEASE MAINTAIN IN ALPHABETICAL ORDER BY FUNCTION NAME */
	/* FTPL means prototype used only if FTLINT is defined */
	/* the definition for FTPL is in fthio.h */

	/* fta... */
extern int PASCAL	ftapiini FTPL((char FAR * FAR *, int,
			    long FAR *, int, FTAPIH FAR *));
extern int PASCAL	ftapitrm FTPL((FTAPIH));
extern int PASCAL	ftapsize FTPL((FTAPIH, unsigned FAR *,
			    unsigned FAR *));

	/* ftb... */
extern int		ftbclose FTPL((FTBH));
extern int		ftbistrt FTPL((FTAPIH, char *, char *, long, long, long,
			    long, FTIH *));
extern int		ftblock FTPL((char *, int));
extern int		ftbset FTPL((FTBH, int, char *));
extern int		ftbskill FTPL((FTBH));
extern int		ftbstat FTPL((FTBH, int, char *));
extern int		ftbstrt FTPL((FTBH));
extern void		ftbufdmp FTPL((char FAR *, int));
extern FTBH		ftbxopen FTPL((char *, char *, char *));
extern int		ftbxuex FTPL((char *, char *, char *, long, long));

	/* ftc... */
extern unsigned int	ftcbfsiz FTPL((FTCH));
extern int		ftcclose FTPL((FTCH));
extern int		ftcdel FTPL((FTCH, FTCID));
extern int		ftcfget FTPL((FTAPIH, FTCH, FTFID *, FTVCC *,
			    USHORT *));
extern int		ftcfput FTPL((FTAPIH, FTCH, FTFID, short));
extern int		ftcfulfn FTPL((char *, FTBH, char *));
extern int		ftcmclse FTPL((FTCMH));
extern FTCH		ftcopen FTPL((FTBH, int, int, int));
extern FTCH		ftcreopn FTPL((FTBH, FTCH, int, int, int));
extern int		ftcrlse FTPL((FTCH));
extern int		ftcseek FTPL((FTCH, FTCID));
extern int		ftcsetbf FTPL((FTCH, char *));
extern int		ftcsfree FTPL((FTAPIH, FTCH));
extern int		ftcsput FTPL((FTCH, int));

	/* ftd... */
#ifdef	FTDLENV
extern void PASCAL	ftdllini FTPL((FTAPIH, unsigned, unsigned));
#endif

	/* ftf... */
extern int		ftfcef FTPL((void));
extern int		ftfcpc FTPL((int));
extern int		ftfcsf FTPL((FTFID));
extern int PASCAL	ftffmtl FTPL((long, unsigned, int, char FAR *));
extern int PASCAL	ftfmtl FTPL((long, unsigned, int, char FAR *));
	/* ftfr... */
extern long PASCAL	ftfrseek FTPL((int, long, int));
	/* ftfu... */
extern char * PASCAL	ftfuafmt FTPL((int, int, int, int));
extern void		ftfucrnd FTPL((int [], int [], int));
extern int		ftfuernd FTPL((int, int [], int));
extern int		ftfufrnd FTPL((int [], int [], int, char *, int));
extern int PASCAL	ftfuqfmt FTPL((char *, int[], int, USHORT, char *,
			    int, int));
extern char * PASCAL	ftfuqget FTPL((int, int, int, int, int, char *, int *));
extern int		ftfuqrnd FTPL((int, int [], int));
extern void PASCAL	ftfuqspc FTPL((char *));
extern int		ftfusgr FTPL((unsigned [], int, int [], int, int, int *));
	/* ftfx... */
extern int PASCAL	ftfxclse FTPL((int));
extern int PASCAL	ftfxfopn FTPL((int, char *, char *, int, int, int));
extern int PASCAL	ftfxhini FTPL((int, char *, unsigned, FTAPSH *));
extern int PASCAL	ftfxhtrm FTPL((FTAPSH));
extern int PASCAL	ftfxhopn FTPL((FTAPSH, char *, unsigned *, int, int,
			    int, unsigned));
extern USHORT PASCAL	ftfxhnit FTPL((FTAPSH, unsigned));
extern int PASCAL	ftfxinit FTPL((void));
extern int PASCAL	ftfxlget FTPL((int, char NEAR *, int, int[], int[],
			    int));
extern int PASCAL	ftfxsmrg FTPL((int, char *));
extern int PASCAL	ftfxsxit FTPL((int, int, char *, char *, int));
extern int PASCAL	ftfxterm FTPL((int));
extern int PASCAL	ftfxthaw FTPL((void));
extern long PASCAL	ftfxvpos FTPL((int, long, int, int));

	/* ftg... */
extern char *		ftgmess FTPL((unsigned));
extern char *		ftgnmess FTPL((unsigned));

	/* ftmf... */
extern FTMFFH PASCAL	ftmfinit FTPL((FTAPIH, char FAR *, int, char FAR *));
extern int PASCAL	ftmfcobj FTPL((FTMFFH,FTMFRH,FTMFRH));
extern FTMFOH PASCAL	ftmfocrt FTPL((FTMFFH, unsigned, unsigned, unsigned, 
			    unsigned, char FAR *));
extern int PASCAL	ftmfodel FTPL((FTMFFH, FTMFOH));
extern FTMFOH PASCAL	ftmfoget FTPL((FTMFFH, FTMFOH, unsigned, unsigned,
			    int));
extern FTTIME PASCAL	ftmfomod FTPL((FTMFFH, unsigned, int));
extern FTMFOH PASCAL	ftmfosch FTPL((FTMFFH, char FAR *, unsigned));
extern int PASCAL	ftmfrcls FTPL((FTMFFH, FTMFRH));
extern int PASCAL	ftmfrget FTPL((FTMFFH,FTMFRH,int,long,char FAR *,int));
extern FTMFRH PASCAL	ftmfropn FTPL((FTMFFH, FTMFOH, unsigned));
extern int PASCAL	ftmfrput FTPL((FTMFFH,FTMFRH,int,long,char FAR *,int));
extern unsigned long PASCAL ftmfrtel FTPL((FTMFFH, FTMFRH));
extern int PASCAL	ftmfrsek FTPL((FTMFFH, FTMFRH, unsigned long));
extern int PASCAL	ftmfsutp FTPL((FTMFFH, FTMFRH, unsigned));
extern int PASCAL	ftmfterm FTPL((FTMFFH));
extern int PASCAL	ftmfxrio FTPL((FTAPIH, unsigned, char FAR *,
			    short FAR *, unsigned));

	/* ftn... */
#ifdef	FTHNET
extern FTNFH		ftnconn FTPL((FTAPIH, char *, char *));
extern int		ftnfhloc FTPL((FTAPIH, FTNFH, char FTDLFAR **,
			    char FTDLFAR **));
extern int		ftnterm FTPL((FTAPIH));
extern int		ftnucon FTPL((FTAPIH, FTNFH, int));
#endif	/*FTHNET*/
extern void PASCAL	ftnpath FTPL((char FAR *));
extern int PASCAL	ftntstr FTPL((char FAR *, int, char FAR *, int,
			    int, int));

	/* ftp... */
#ifndef ftpfpstk
extern	int		ftpfflay FTPL((int, int));
extern	int		ftpffstk FTPL((int, int));
extern	FTFP		ftpfplay FTPL((int, int, unsigned	*));
extern	FTFP		ftpfpstk FTPL((int, int, unsigned	*));
extern	int		ftpftlay FTPL((int, FTFP));
extern	int		ftpftstk FTPL((int, FTFP));
#endif
extern int		ftpiinit FTPL((unsigned, unsigned));
extern FTHNDL PASCAL	ftpigph FTPL((void));
extern int		ftpiterm FTPL((void));
	/* ftpm... */
extern int		ftpmalay FTPL((int, unsigned));
extern int PASCAL	ftpmastk FTPL((FTHNDL, unsigned, FTAPSH FAR *));
extern int		ftpmclay FTPL((int));
extern int PASCAL	ftpmcstk FTPL((FTHNDL));
extern int		ftpmhlay FTPL((int));
extern FTAPSH PASCAL	ftpmhstk FTPL((FTHNDL));
extern FTHNDL PASCAL	ftpminit FTPL((FTAPIH, unsigned, unsigned, unsigned,
				unsigned));
extern int		ftpmnlay FTPL((int));
extern int PASCAL	ftpmnstk FTPL((FTHNDL));
extern int PASCAL	ftpmrstk FTPL((FTHNDL, unsigned, FTNP FAR *));
extern int		ftpmslay FTPL((int));
extern unsigned PASCAL	ftpmsstk FTPL((FTHNDL, unsigned FAR *));
extern int PASCAL	ftpmstat FTPL((FTHNDL, FTWHO));
extern int PASCAL	ftpmterm FTPL((FTHNDL));
extern unsigned		ftpmxlay FTPL((int));
extern unsigned PASCAL	ftpmxstk FTPL((FTHNDL));
	/* ftpn... */
extern	int		ftpnflay FTPL((int, int));
extern	int PASCAL	ftpnfstk FTPL((FTHNDL, FTAPSH));
extern	FTNP		ftpnplay FTPL((int, int, unsigned *));
extern	FTNP PASCAL	ftpnpstk FTPL((FTHNDL, FTAPSH, unsigned FAR *));
extern int		ftpntlay FTPL((int, FTNP));
extern int PASCAL	ftpntstk FTPL((FTHNDL, FTNP));

	/* ftpp... */
extern int PASCAL	ftppallp FTPL((FTAPIH,int,unsigned,int,FTAH,FTPDP *));
extern int PASCAL	ftppfrep FTPL((FTAPIH, FTPDP, int));
extern int PASCAL	ftpphtop FTPL((FTAPIH, FTAH, FTPDP *));
extern int PASCAL	ftppptoh FTPL((FTAPIH, FTPDP, FTAH *));
extern int PASCAL	ftppseqp FTPD((FTAPIH, int, FTAH, FTPDP *));

	/* ftr... */
#define	ftfrcls(rfd)	ftrfcls(ftapih,rfd)
extern int PASCAL	ftrfcls FTPL((FTAPIH,int));
extern int PASCAL	ftrfdel FTPL((FTAPIH, char FTDLFAR *));
extern int PASCAL	ftrfinit FTPL((FTAPIH));
#define	ftfrio(rfd,offset,mode,buf,len)	ftrfio(ftapih,rfd,offset,mode,(buf),len)
extern int PASCAL	ftrfio FTPL((FTAPIH, int, long, unsigned, char FAR *,
			    unsigned));
#define ftfropen(path,oflag,param)	ftrfopen(ftapih,(path),(oflag),(param))
extern int PASCAL	ftrfopen FTPL((FTAPIH, char FAR *, int, char FAR *));
extern int PASCAL	ftrflock FTPL((FTAPIH, int, int, long));
#define	ftfrsize(rfd)	ftrfsize(ftapih,rfd)
extern long PASCAL	ftrfsize FTPL((FTAPIH, int));
#define	ftfrtell(rfd)	ftrftell(ftapih,rfd)
extern long PASCAL	ftrftell FTPL((FTAPIH, int));
extern int PASCAL	ftrfterm FTPL((FTAPIH));
#define	ftfrtofd(rfd)	ftrftofd(ftapih,rfd)
extern int PASCAL	ftrftofd FTPL((FTAPIH, int));

	/* fts... */
extern int		ftsclose FTPL((FTSH, int));
extern FTSH		ftscreat FTPL((FTBH[], unsigned, unsigned, char * [],
			    int, long[], int));
extern int		ftsgcnt FTPL((FTSH));
extern FTCID		ftsgetc FTPL((FTSH, FTCID, int *));
extern FTVCC		ftsgev FTPL((FTSH, FTVCC *));
extern int		ftsgkey FTPL((FTSH, long *));
extern int		ftsgwght FTPL((FTSH, long *));
extern int PASCAL	ftshropn FTPL((FTAPIH, FTBH[], char *, FTSH *));
extern int		ftshstrt FTPL((FTAPIH, FTBH[], unsigned, FTCID,
			    unsigned, char *, char *, long, FTSH *));
extern int PASCAL	ftsmclse FTPL((FTAPIH));
extern int PASCAL	ftsmopen FTPL((FTAPIH, char FTDLFAR *, unsigned));
extern FTSH		ftsopen FTPL((FTBH[], unsigned, FTCID, unsigned,
			    int (*)(), char *, unsigned, char *, char *));
extern FTCID		ftsputc FTPL((FTSH, FTCID[], FTCID, int));
extern int		ftsrclse FTPL((char *));
extern char *		ftsrlink FTPL((FTSH, char *));
extern FTSH		ftsropen FTPL((char *));
extern int		ftsrstat FTPL((char *, int, char *));
extern int		ftsstat FTPL((FTSH, int, char *));
extern int		ftswrix FTPL((FTSH, long *, FTCID));

	/* ftu... */
#ifdef	FTHDEVEL
extern int	ftubrk FTPL((char *, char *, char *, FTHNDL *));
extern char	*ftufix FTPL((char *, char *, FTHNDL));
#endif
#ifdef	FTHMSDOS
	/* these functions are only compiled in MS-DOS */
extern char FAR * PASCAL ftucfstr(char FAR *, char FAR *);
extern int PASCAL	ftugcd(int, char FAR *);
extern int PASCAL	ftugdfs(int, unsigned long FTDLFAR *);
extern int PASCAL	ftugdsk(void);
extern int PASCAL	ftuint21(void FAR *, void FAR *, void FAR *);
extern int PASCAL	ftulfstr(char FAR *);
#endif
extern int PASCAL	ftuci FTPL((char FAR *, int));
extern long PASCAL	ftucl FTPL((char FAR *, int));
extern int		ftuclist FTPL((int (*)(), char *, unsigned));
extern char *		ftucstr FTPL((char *, char *));
extern void PASCAL	ftuddflt FTPL((char FAR *));
extern FTTIME PASCAL	ftudnix FTPL((FTTIME, int));
extern int PASCAL	ftudnjss FTPL((FTTIME, int, char FAR *, int));
extern int PASCAL	ftudntos FTPL((FTTIME, int, char FAR *));
extern FTTIME PASCAL	ftudston FTPL((char FAR *, int));
#define	ftufcopy(from,to,flags)		ftufcp(ftapih,from,to,flags)
extern int PASCAL	ftufcp FTPL((FTAPIH, char FTDLFAR *, char FTDLFAR *,
				int));
extern int PASCAL	ftuffind FTPL((char FAR *, char FAR *, char FAR *));
extern char *		ftufgval FTPL((char *, char *));
extern char *		ftuflfnd FTPL((char *, char *));
extern char FTDLFAR * PASCAL ftuflxpnd FTPL((char FTDLFAR *, char FTDLFAR *,
			    char FTDLFAR *, int));
#define	ftufmove(from,to,flags)		ftufmv(ftapih,from,to,flags)
extern int PASCAL	ftufmv FTPL((FTAPIH, char FTDLFAR *, char FTDLFAR *,
				int));
extern int PASCAL	ftufnorm FTPL((char FAR *));
extern int PASCAL	ftufscnl FTPL((char FAR *, char FAR *, long FAR *));
extern char *		ftufullp FTPL((int));
extern int		ftugwd FTPL((char *, int));
extern int PASCAL	ftuic FTPL((int, char FAR *, int));
extern int PASCAL	ftulc FTPL((long, char FAR *, int));
extern int PASCAL	ftumcmp FTPL((char FAR *, char FAR *, int));
extern int PASCAL	ftumkdir FTPL((FTAPIH, char FTDLFAR *));
#ifdef	FTHWIN
extern char NEAR * PASCAL	ftumnrlc(FTAPIH, char NEAR *, unsigned);
#endif
extern int PASCAL	ftuncmp FTPL((UCHAR FAR *, UCHAR FAR *, int));
#ifdef	FTHANSIC
extern int		ftdbg(char *, ...);
extern int		ftnprntf(FTNFH, char *, ...);
extern int		ftnscanf(FTNFH, char *, ...);
extern int		ftuprntf(FILE *, char *, ...);
extern int		ftusprnt(FTAPIH, char FAR *, unsigned, char FAR *, ...);
#else	/*!FTHANSIC*/
#ifndef	vms
	/* KLUGE -- variable number of parameters doesn't work in vms */
extern int		ftuprntf FTPL((FILE *, char *, ...));
extern int		ftusprnt FTPL((FTAPIH, char FAR *, unsigned,
			    char FAR *, ...));
#endif	/*!vms*/
#endif	/*!FTHANSIC*/
extern int PASCAL	ftuscmp FTPL((UCHAR FAR *, UCHAR FAR *));
extern int PASCAL	ftusdlst FTPL((FTAPIH));
extern int PASCAL	ftusdtmp FTPL((FTAPIH));
extern int PASCAL	ftusfsch FTPL((FTAPIH, char FAR *, unsigned,
				char FAR *));
extern int PASCAL	ftusftmp FTPL((FTAPIH, char FAR *));
#ifndef	ftusleep
extern void PASCAL	ftusleep FTPL((long));
#endif
extern int PASCAL	ftusscnl FTPL((char FAR *, char FAR *, long FAR *));
extern int PASCAL	ftusstr FTPL((char FAR *, char FAR *));
#ifndef	FTHNOSIG
extern void		ftubreak FTPL((void));
extern int		ftusrest FTPL((FTAPIH, FTSIGTYPE (*[])()));
extern int		ftustrap FTPL((FTAPIH, FTSIGTYPE (*[])()));
#endif
extern int		ftuspawn FTPL((char *, char *, int, int (*)(), char *));
extern int		ftususer FTPL((char *, char *));
extern char *		ftutdnam FTPL((char *));
extern int PASCAL	ftutfnam FTPL((char *, char *));
extern long		ftutime FTPL((void));
extern int		ftutw FTPL((char *, int, int (*)(), char *));
#ifdef	ftwind_h
extern int PASCAL	ftuwgclp FTPL((FTAPIH, HWND, HANDLE FAR *,
			    unsigned FAR *));
extern int PASCAL	ftuwpclp FTPL((FTAPIH, HWND, HANDLE, unsigned));
extern int PASCAL	ftuwxclp FTPL((FTAPIH, HWND, HWND));
#endif
#ifdef	FTHWIN
extern int PASCAL	ftuwslnh FTPL((USHORT));
#endif	/*FTHWIN*/

	/* ftx... */
extern int		ftxclose FTPL((FTXH));
extern int		ftxgetw FTPL((FTXH, unsigned, UCHAR *, long *));
extern FTFID		ftxgez FTPL((FTXH, unsigned, long *, long *));
extern FTXH		ftxopen FTPL((FTBH, FTXH, UCHAR *, UCHAR *,
			    unsigned, unsigned));
#ifdef	FTHWIN
extern int		ftxwinst FTPL((USHORT, USHORT));
#endif

#endif	/*!fthndl_h*/
