/*
  static char *sccsid="@(#) ftads.h (1.4)  10:13:27 13 Oct 1992";

   ftads.h -- stubs for disabled API services

  | Who Rel  Date     | Comment
  |-------------------|---------------------------------
  | bf  5.0E 91/04/15 | FTHANSIC: declear ftnprntf, ftnscanf with ...
  | hjb	5.0E 91/04/12 | stub ftuprntf,ftufprtf under FTADSMSG
  | hjb	5.0E 91/04/11 | FTADSBKCM; FTADSMODF stubs ftuisnet() in DOS
  | hjb	5.0E 91/04/10 | stub local catalog access routines under FTADSSLOC
  | hjb	5.0E 91/04/09 | ftsirsrt, ftqraset, ftqterm, ftqlem; FTADSMODF
  | hjb	5.0E 91/04/08 | FTADSRANK, FTADSVRNT, FTADSTHES; FTADSSLOC: ftnfgfnd()
  | bf  5.0D 90/09/20 | move ftnsinfo again, to permit ftsipi link
  | bf  5.0D 90/09/18 | move ftnsinfo definition; add ftnver (90091301)
  | DG	5.0D 90/08/15 | ftnfhloc: node, nfid parms must be (char FTDLFAR **)
  | bf  5.0D 90/08/10 | add ftncdrop
  | pbc 5.0D 90/08/08 | add FTAPIH parameter to ftnterm
  | bf  5.0D 90/08/07 | add FTAPIH parameter to ftnconn,ftnucon,ftnfhloc
  | pbc 5.0D 90/06/22 | use apih instead of ftapih as function argument
  | DG	5.0C 90/06/01 | FTADSSLOC
  | DG	5.0C 90/05/22 | use FTSTRUC instead of FTCINFO if !ftctyp_h
  | KRL 5.0C 90/05/09 | ASNI function declarations
  | DG	5.0C 90/03/29 | FTADSCATS; ignore FTADSMSG unless FTADSINDX (90032704)
  | bf  5.0C 90/03/26 | add ftninit; drop keep from ftnconn; add drop to ftnucon
  | bf  5.0B 90/01/09 | stub ftsvloop if FTADSII
  | bf  5.0B 90/01/08 | stub ftnsinfo,ftniinfo if FTADSRNET
  | KRL 5.0A 89/12/12 | int ftgmclos(ftapih)
  | bf  5.0A 89/12/08 | ftnsinfo()
  | ah  5.0A 89/12/04 | aopt added to ftbyopen args #89113003
  | DG	5.0A 89/12/01 | fticntab, ftudjs for MS-Windows
  | bf  5.0  89/12/01 | change ftfcsf parameter from unsigned to FTFID
  | bf  5.0  89/11/28 | ftnpeek, ftbiresm, and catalog update stubs
  | DG	5.0  89/11/24 | ftsmclse()
  | bf  5.0  89/11/09 | FTADSINDX
  | DG	5.0  89/10/12 | ftsiccls()
  | AH  5.0  89/09/27 | ftivcati() -- put FTFB param back in
  | KRL 5.0  89/09/18 | ftivcati() -- drop FTFB param
  | RL	5.0  89/09/13 | ftgmess(),ftgmopen(),ftgmclos(),ftgnmess(),...
  | DG	5.0  89/08/22 | ftsiinit(), ftsiterm(), ftbyopen(), ftisbi()
  |-------------------|---------------------------------

  | Fulcrum Ful/Text Copyright (c) Fulcrum Technologies Inc. 1984 - 1990.
  | All rights strictly reserved.
  | This is an unpublished work; reproduction, disclosure, or re-creation
  | of embodied computer programs or algorithms is prohibited.    */

/*
   NOTE: This file is intended to be included by mainlines of programs
	 which call ftapiini() and want to eliminate the code and data
	 space occupied by unwanted API services, as opposed to merely
	 suppressing the initialization of these services at run-time.

	 The procedure is as follows:

	 (1) In the source module containing the invocation of ftapiini(),
	     define one or more of the following symbols to disable
	     the noted service:

		FTADSSRCH	search engine
		FTADSIOPN	immediate index open
		FTADSIUPD	immediate index update
		FTADSRNET	remote services in a FT/NET environment
		FTADSINDX	periodic indexing
		FTADSMSG	message file and formatter (requires FTADSINDX)
		FTADSCATS	catalog scanning for null query
		FTADSSLOC	searching local collections
		FTADSRANK*	ranking
		FTADSVRNT*	variant generation
		FTADSTHES*	thesaurus lookup
		FTADSMODF	collection modification (write,update,delete)
		FTADSBKCM	backward compatibility (ftpiinit())
	
	     *only meaningful if FTADSSLOC is NOT defined

	 (2) Include this file (ftads.h) following the chosen definitions
	     and the other major header files.  For example,

		#include "ftdefs.h"
		#define	FTADSSRCH
		#include "ftads.h"

	 If a service is disabled with this header file, it is not
	 necessary to also suppress it at run-time with ftapiini().
	 However, some memory might be conserved by doing so.
*/

	/* search engine */

#ifdef	FTADSSRCH
int PASCAL	ftsiinit(apih,flags)
FTAPIH		apih;
unsigned	flags;
{
#ifdef	mac
FTPRAGMA (unused, (apih,flags))
#endif
	FTWHO	who = (FTWHO)1139;

	ftentry();

	ftreterr(-1,FTENOSRV);
}

int PASCAL	ftsiterm(apih)
FTAPIH		apih;
{
#ifdef	mac
FTPRAGMA (unused, (apih))
#endif
	FTWHO	who = (FTWHO)1140;

	ftentry();

	ftreterr(-1,FTENOSRV);
}

#ifdef	FTLINT
int PASCAL	ftsiccls(FTAPIH apih, FTBH bh)
#else
int PASCAL	ftsiccls(apih,bh)
FTAPIH		apih;
FTBH		bh;
#endif
{
#ifdef	mac
FTPRAGMA (unused, (apih,bh))
#endif
	FTWHO	who = (FTWHO)1185;

	ftentry();

	ftreterr(-1,FTENOSRV);
}

int PASCAL	ftsmclse(apih)
FTAPIH		apih;
{
#ifdef	mac
FTPRAGMA (unused, (apih))
#endif
	FTWHO	who = (FTWHO)1172;

	ftentry();

	ftreterr(-1,FTENOSRV);
}


#ifdef	FTHNET
#define	FTADSSI
#endif

#else	/*!FTADSSRCH*/

#ifdef	FTADSSLOC
#ifdef	FTADSCATS
/* FTADSCATS is redundant if FTADSSLOC is defined */
#undef	FTADSCATS
#endif

#ifndef	FTADSMODF
/* ftcdflsh,ftcvset are stubbed by FTADSMODF */
#define	FTADSMODF
#endif

#ifndef	ftfb_h
#include "ftfb.h"
#endif

int PASCAL	ftsbkcls(bk,sip)
char		*bk;
FTSTRUC NEAR	*sip;
{
	FTWHO		who = (FTWHO)663;

	ftentry();
	ftreterr(-1,FTENOSRV);
}

#ifdef	FTLINT
int PASCAL	ftsisbeg(FTAPIH apih,FTBH bh,FTBH mbh,unsigned colndx)
#else
int PASCAL	ftisbeg(apih,bh,mbh,colndx)
FTAPIH		apih;
FTBH		bh,mbh;
unsigned	colndx;
#endif
{
	FTWHO	who = (FTWHO)1143;

	ftentry();
	ftreterr(-1,FTENOSRV);
}

int PASCAL	ftsisend(apih,sbp)
FTAPIH		apih;
FTSTRUC FTDLFAR	*sbp;
{
	FTWHO	who = (FTWHO)1144;

	ftentry();
	ftreterr(-1,FTENOSRV);
}

#ifdef	FTLINT
int PASCAL	ftsiswat(FTAPIH apih, FTSTRUC FTDLFAR *sbp, unsigned retafter,
		int cancel, FTBH currbh)
#else
int PASCAL	ftsiswat(apih,sbp,retafter,cancel,currbh)
FTAPIH		apih;
FTSTRUC FTDLFAR	*sbp;
unsigned	retafter;	/* return interval, in ms */
int		cancel;		/* cancel search if non-zero */
FTBH		currbh;		/* bh of current coll. (used in ftsrwcid) */
#endif
{
	FTWHO		who = (FTWHO)1161;

	ftentry();
	ftreterr(-1,FTENOSRV);
}

int PASCAL	ftsirsrt(apih, sb, cancel, retafter, reenter)
FTAPIH		apih;
FTSTRUC		*sb;
int		cancel;		/* cancel search if non-zero */
unsigned	retafter;	/* return interval, in ms */
int		reenter;	/* sort being reentered */
{
	FTWHO		who = (FTWHO)1176;

	ftentry();
	ftreterr(-1,FTENOSRV);
}

int	PASCAL	ftnfgfnd(cname,fig)
char	FAR	*cname;
#ifdef	ftbtyp_h
FTFIG	FAR	*fig;
#else	/*!ftbtyp_h*/
FTSTRUC	FAR	*fig;
#endif	/*!ftbtyp_h*/
{
	FTWHO		who = (FTWHO)627;

	ftentry();
	ftreterr(-1,FTENOSRV);
}

int		ftcvclse(cviob,b0)
FTSTRUC		*cviob;
FTSTRUC		*b0;
{
	FTWHO		who = (FTWHO)69;

	ftentry();
	ftreterr(-1,FTENOSRV);
}

int		ftcddel(cviob,b0,cid)
FTSTRUC		*cviob;
FTSTRUC		*b0;
FTCID		cid;
{
	FTWHO		who = (FTWHO)70;

	ftentry();
	ftreterr(-1,FTENOSRV);
}

int		ftcdfind(cviob,b0,name,cest)
FTSTRUC		*cviob;
FTSTRUC		*b0;
char		*name;
FTSTRUC		*cest;
{
	FTWHO		who = (FTWHO)82;

	ftentry();
	ftreterr(-1,FTENOSRV);
}

int		ftcdgnxt(fbp,rfid,vcc,count,datevcc)
FTFB		*fbp;
FTFID		*rfid;
FTVCC		*vcc;
USHORT		*count;
int		datevcc;
{
	FTWHO		who = (FTWHO)1073;

	ftentry();
	ftreterr(-1,FTENOSRV);
}

int		ftcdhndl(fbp,bh)
FTFB		*fbp;
FTBH		bh;
{
	FTWHO		who = (FTWHO)1076;

	ftentry();
	ftreterr(-1,FTENOSRV);
}

int		ftcvinit(catfn,mapfn,catparms,yndsz)
char		*catfn;
char		*mapfn;
long		*catparms;
long		yndsz;
{
	FTWHO		who = (FTWHO)73;

	ftentry();
	ftreterr(-1,FTENOSRV);
}

unsigned	ftcviobsz()
{
	return(0);
}

int		ftcvopen(catfn,mapfn,cviob,b0,mode)
char		*catfn;
char		*mapfn;
FTSTRUC		*cviob;
FTSTRUC		*b0;
int		mode;
{
	FTWHO		who = (FTWHO)75;

	ftentry();
	ftreterr(-1,FTENOSRV);
}

int		ftcdpnxt(fbp,fid,count)
FTFB		*fbp;
FTFID		fid;
USHORT		*count;
{
	FTWHO		who = (FTWHO)1077;

	ftentry();
	ftreterr(-1,FTENOSRV);
}

int		ftcdrd(cviob,b0,fbp,cest,list,listsz,mode,lock)
FTSTRUC		*cviob;
FTSTRUC		*b0;
FTFB		*fbp;
FTSTRUC		*cest;
FTFID		*list;
int		listsz;
int		mode;
int		lock;
{
	FTWHO		who = (FTWHO)1082;

	ftentry();
	ftreterr(-1,FTENOSRV);
}

int		ftcvrm(apih,catfn,mapfn)
FTAPIH		apih;
char		*catfn;
char		*mapfn;
{
	FTWHO		who = (FTWHO)77;

	ftentry();
	ftreterr(-1,FTENOSRV);
}

int		ftcdsget(cviob,b0,cest,lock)
FTSTRUC		*cviob;
FTSTRUC		*b0;
FTSTRUC		*cest;
int		lock;
{
	FTWHO		who = (FTWHO)80;

	ftentry();
	ftreterr(-1,FTENOSRV);
}

int		ftcdsput(cviob,b0,cest)
FTSTRUC		*cviob;
FTSTRUC		*b0;
FTSTRUC		*cest;
{
	FTWHO		who = (FTWHO)81;

	ftentry();
	ftreterr(-1,FTENOSRV);
}

int		ftcvstat(cviob,b0,stid,area)
FTSTRUC		*cviob;
FTSTRUC		*b0;
int		stid;
char		*area;
{
	FTWHO		who = (FTWHO)83;

	ftentry();
	ftreterr(-1,FTENOSRV);
}

int		ftcdwr(cviob,b0,fbp,cest,name,maxsubd,mode)
FTSTRUC		*cviob;
FTSTRUC		*b0;
FTFB		*fbp;
FTSTRUC		*cest;
char		*name;
int		maxsubd;
int		mode;
{
	FTWHO		who = (FTWHO)1085;

	ftentry();
	ftreterr(-1,FTENOSRV);
}
#else	/*!FTADSSLOC*/

#ifdef	FTADSRANK
long PASCAL	ftsrgdat(n)
FTSTRUC	FAR	*n;
{
	return(0L);
}

long PASCAL	ftsrkqt(n)
FTSTRUC	FAR	*n;
{
	return(0L);
}

long PASCAL	ftsrkocc(n)
FTSTRUC	FAR	*n;
{
	return(0L);
}

long PASCAL	ftsrkst(sip,n)
FTSTRUC	NEAR	*sip;
FTSTRUC	FAR	*n;
{
	return(0L);
}

int		ftqraset(f,ps)
FTSTRUC		*f;
char		*ps;
{
	return(0);
}

int	PASCAL	ftsirsrt(apih,sb,cancel,retafter,reenter)
FTAPIH		apih;
FTSTRUC		*sb;
int		cancel;
unsigned	retafter;
int		reenter;
{
	return(0);
}
#endif	/*FTADSRANK*/

#ifdef	FTADSVRNT
unsigned	ftqlrsiz(apih)
FTAPIH		apih;
{
	return(0);
}

int		ftqlini(apih,areap)
FTAPIH		apih;
char		*areap;
{
	return(0);
}

int		ftqlend(apih,areap)
FTAPIH		apih;
char		*areap;
{
	return(0);
}

int		ftqlmset(apih,areap)
FTAPIH		apih;
char		*areap;
{
	return(0);
}

int		ftqlmadd(apih,areap,st)
FTAPIH		apih;
char		*areap;
char		*st;
{
	return(0);
}

void		ftqlmrst(apih,areap)
FTAPIH		apih;
char		*areap;
{
	return;
}

int	PASCAL	ftqlmtck(apih,areap,smpp)
FTAPIH		apih;
char		*areap;
FTSTRUC		*smpp;
{
	return(0);
}

int	PASCAL	ftqlmip(apih,areap,f,qip)
FTAPIH		apih;
char		*areap;
FTSTRUC		*f;
FTSTRUC	FAR	*qip;
{
	return(0);
}

int		ftqlem(cregmw,crgsb,crgst,irgsb,irgst)
int		cregmw;
FTSTRUC		**crgsb;
FTSTRUC		**crgst;
FTSTRUC		**irgsb;
FTSTRUC		**irgst;
{
	return(0);
}
#endif	/*FTADSVRNT*/

#ifdef	FTADSTHES
int		ftqthrst()
{
	return(0);
}

int		ftqthset()
{
	return(0);
}

int		ftqthadd(sfn)
char		*sfn;
{
	return(0);
}

int	PASCAL	ftqtsuf(fs,cpppret)
char	FAR	*fs;
char FAR * FAR **cpppret;
{
	return(0);
}

int	PASCAL	ftqtsyn(fs,cpppret)
char	FAR	*fs;
char FAR * FAR **cpppret;
{
	return(0);
}

int		ftqterm(cregmw,crgsb,crgst,irgsb,irgst)
int		cregmw;
FTSTRUC		**crgsb;
FTSTRUC		**crgst;
FTSTRUC		**irgsb;
FTSTRUC		**irgst;
{
	return(0);
}
#endif	/*FTADSTHES*/

#endif	/*!FTADSSLOC*/

#ifdef	FTADSMODF
#ifndef	FTADSSLOC
int		ftcdblck(cviob)
FTSTRUC		*cviob;
{
	return(0);
}

int		ftcdbulk(cviob)
FTSTRUC		*cviob;
{
	return(0);
}

int	PASCAL	ftrflock(apih,rfd,func,size)
FTAPIH		apih;
int		rfd;
int		func;
long		size;
{
	return(0);
}

#ifdef	FTHMSDOS
int		ftuisnet()
{
	return(0);
}
#endif	/*FTHMSDOS*/
#endif	/*!FTADSSLOC*/

int		ftcvset(cviob,b0,stid,area)
FTSTRUC		*cviob;
FTSTRUC		*b0;
int		stid;
char		*area;
{
	FTWHO		who = (FTWHO)79;

	ftentry();
	ftreterr(-1,FTENOSRV);
}

int		ftcdflsh(cviob,unlock)
FTSTRUC		*cviob;
int		unlock;
{
	return(0);
}
#endif	/*FTADSMODF*/

#ifdef	FTADSBKCM
char		*ftufullp(flags)
int		flags;
{
	return((char *)NULL);
}

int		ftpiinit(optpool,minpool)
unsigned	optpool;
unsigned	minpool;
{
	return(FTENOSRV);
}
#endif	/*FTADSBKCM*/

#ifdef	FTADSCATS
int PASCAL	ftsicbeg(sip)
FTSTRUC NEAR	*sip;
{
#ifdef	mac
FTPRAGMA (unused, (sip))
#endif
	FTWHO	who = (FTWHO)1304;

	ftentry();

	ftreterr(-1,FTENOSRV);
}

int PASCAL	ftsicwat(sip)
FTSTRUC NEAR	*sip;
{
#ifdef	mac
FTPRAGMA (unused, (sip))
#endif
	FTWHO	who = (FTWHO)1304;

	ftentry();

	ftreterr(-1,FTENOSRV);
}

int PASCAL	ftsicend(sip)
FTSTRUC NEAR	*sip;
{
#ifdef	mac
FTPRAGMA (unused, (sip))
#endif
	FTWHO	who = (FTWHO)1304;

	ftentry();

	ftreterr(-1,FTENOSRV);
}
#endif	/*FTADSCATS*/

#ifdef	FTHWIN
#define	FTADSCC
#else	/*!FTHWIN*/
#ifdef	FTADSINDX
#ifndef	FTHDYX
#define	FTADSCC
#endif	/*!FTHDYX*/
#endif	/*FTADSINDX*/
#endif	/*!FTHWIN*/
#ifdef	FTADSCC
	/* This global prevents the inclusion of fticntab */
UCHAR FAR	*fticntab=NULL;
	/* This global prevents the inclusion of ftuccini */
char FAR	*ftudjs=NULL;
#endif	/*FTADSCC*/
#endif	/*!FTADSSRCH*/

	/* immediate index open */

#ifdef	FTHDYX
#ifdef	FTADSIOPN
#if	defined(__STDC__)
int	ftbyopen(char	       * /* dyxfn */,
		 char	       * /* dctfn */,
		 FTSTRUC       * /* bb */,
		 int		 /* mode */,
		 int		 /* aopt */)
#else
int	ftbyopen(dyxfn, dctfn, bb, mode, aopt)
char	*dyxfn;
char	*dctfn;
FTSTRUC *bb;
int	mode;
int	aopt;
#endif	/* defined(__STDC__) */
{
#ifdef	mac
FTPRAGMA (unused, (dyxfn,dctfn,bb,mode,aopt))
#endif
	FTWHO	who = (FTWHO)44;

	ftentry();

	ftreterr(-1,FTENOSRV);
}
#if	defined(__STDC__)
int	ftbyclse(FTSTRUC * /* yiob */, int /* mode */)
#else
int	ftbyclse(yiob, mode)
FTSTRUC	*yiob;
int	mode;
#endif	/* defined(__STDC__) */
{
#ifdef	mac
FTPRAGMA (unused, (yiob,mode))
#endif
	FTWHO	who = (FTWHO)42;

	ftentry();

	ftreterr(-1,FTENOSRV);
}
#endif	/*FTADSIOPN*/

	/* immediate index update */

#ifdef	FTADSIUPD
#if	defined(__STDC__)
int	ftivcati(FTSTRUC       * /* vm */,
#ifdef	ftctyp_h
		 FTCINFO       * /* pcinfo */,
#else
		 FTSTRUC       *pcinfo,
#endif
#ifdef	ftfb_h
		 FTFB	       *fb,
#else
		 FTSTRUC       * /* fb */,
#endif
		 FTVCC		 /* voff */)
#else	/* defined(__STDC__) */
int	ftivcati(vm,pcinfo,fb,voff)
FTSTRUC *vm;
#ifdef	ftctyp_h
FTCINFO *pcinfo;
#else
FTSTRUC *pcinfo;
#endif
#ifdef	ftfb_h
FTFB	*fb;
#else
FTSTRUC	*fb;
#endif
FTVCC	voff;
#endif	/* defined(__STDC__) */
{
#ifdef	mac
FTPRAGMA (unused, (vm,fb,pcinfo,voff))
#endif
	FTWHO	who = (FTWHO)187;

	ftentry();

	ftreterr(-1, FTENOSRV);
}
#if	defined(__STDC__)
int	ftivtxti(FTSTRUC       * /* vm */,
		 FTSTRUC       * /* fb */,
#ifdef	ftctyp_h
		 FTCINFO       * /* pcinfo */,
#else
		 FTSTRUC       *pcinfo,
#endif
		 FTVCC		 /* voff */)
#else	/* defined(__STDC__) */
int	ftivtxti(vm,fb,pcinfo,voff)
FTSTRUC *vm;
FTSTRUC	*fb;
#ifdef	ftctyp_h
FTCINFO *pcinfo;
#else
FTSTRUC *pcinfo;
#endif
FTVCC	voff;
#endif	/* defined(__STDC__) */
{
#ifdef	mac
FTPRAGMA (unused, (vm,fb,pcinfo,voff))
#endif
	FTWHO	who = (FTWHO)192;

	ftentry();

	ftreterr(-1, FTENOSRV);
}
#if	defined(__STDC__)
int	ftybtupd(FTSTRUC      ** /* cwvec */,
		 long		 /* cwvlen */,
		 char	       * /* yiob */)
#else	/* defined(__STDC__) */
int	ftybtupd(cwvec, cwvlen, yiob)
FTSTRUC	**cwvec;
long	cwvlen;
char	*yiob;
#endif	/* defined(__STDC__) */
{
#ifdef	mac
FTPRAGMA (unused, (cwvec,cwvlen,yiob))
#endif
	FTWHO	who = (FTWHO)462;

	ftentry();

	ftreterr(-1,FTENOSRV);
}
#if	defined(__STDC__)
int	ftisbi(FTSTRUC * /* pisb */)
#else	/* defined(__STDC__) */
int	ftisbi(pisb)
FTSTRUC	*pisb;
#endif	/* defined(__STDC__) */
{
#ifdef	mac
FTPRAGMA (unused, (pisb))
#endif
	FTWHO	who = (FTWHO)179;

	ftentry();

        ftreterr(-1, FTENOSRV);
}
#if	defined(__STDC__)
int	ftisbc(int	(*)()	/* int (*putfun)() */,
	       char    *	/* arg */)
#else	/* defined(__STDC__) */
int	ftisbc(putfun,arg)
int	(*putfun)();
char	*arg;
#endif	/* defined(__STDC__) */
{
#ifdef	mac
FTPRAGMA (unused, (putfun,arg))
#endif
	FTWHO	who = (FTWHO)176;

	ftentry();

        ftreterr(-1, FTENOSRV);
}

int	ftisbe()
{
	FTWHO	who = (FTWHO)177;

	ftentry();

        ftreterr(0, FTENOSRV);
}
#endif	/*!FTADSIUPD*/
#endif	/*FTHDYX*/

	/* remote services in a FT/NET environment */

#ifdef	FTADSRNET
#define FTADSII

/* ftnlunk() -- indicate to caller whether networking code is lunk in */

int	ftnlunk()
{
	return(0);
}

#ifdef	FTHNET
#include "ftnfb.h"

int	ftninit(apih)
FTAPIH	apih;
{
#ifdef	mac
FTPRAGMA (unused, (apih))
#endif
	return(0);
}

FTNFH	ftnconn(apih,node,nfid)
FTAPIH 	apih;
char	*node;
char	*nfid;
{
#ifdef	mac
FTPRAGMA (unused, (apih,node,nfid))
#endif
	FTWHO	who = (FTWHO)223;

	ftentry();

	ftreterr((FTNFH)NULL,FTENOSRV);
}

#ifdef	FTLINT
int	ftnucon(FTAPIH apih,FTNFH nfh, int drop)
#else
int	ftnucon(apih,nfh,drop)
FTAPIH 	apih;
FTNFH	nfh;
int	drop;
#endif
{
#ifdef	mac
FTPRAGMA (unused, (apih,nfh,drop))
#endif
	FTWHO	who = (FTWHO)258;

	ftentry();

	ftreterr(-1,FTENOSRV);
}

FTNFH	ftnopen(node,nfid)
char	*node,*nfid;
{
#ifdef	mac
FTPRAGMA (unused, (node,nfid))
#endif
	FTWHO	who = (FTWHO)242;

	ftentry();

	ftreterr((FTNFH)NULL,FTENOSRV);
}
int	ftnpeek(nfh)
FTNFH	nfh;
{
#ifdef	mac
FTPRAGMA (unused, (nfh))
#endif
	FTWHO	who = (FTWHO)31;

	ftentry();

	ftreterr(-1,FTENOSRV);
}

#ifdef	FTHANSIC
int ftnprntf(FTNFH nfh, char *f, ...)
#else
/*VARARGS3*/
int	ftnprntf(nfh,f,ip)
FTNFH	nfh;
char	*f;
char	*ip;
#endif
{
#ifdef	mac
FTPRAGMA (unused, (nfh,f,ip))
#endif
	FTWHO	who = (FTWHO)244;

	ftentry();

	ftreterr(-1,FTENOSRV);
}

#ifdef	FTHANSIC
int ftnscanf(FTNFH nfh, char *f, ...)
#else
/*VARARGS3*/
int	ftnscanf(nfh,f,ip)
FTNFH	nfh;
char	*f;
char	*ip;
#endif
{
#ifdef	mac
FTPRAGMA (unused, (nfh,f,ip))
#endif
	FTWHO	who = (FTWHO)245;

	ftentry();

	ftreterr(-1,FTENOSRV);
}

int	ftnfind(cname,fig)
char	*cname;
FTFIG	*fig;
{
#ifdef	mac
FTPRAGMA (unused, (cname,fig))
#endif
	FTWHO	who = (FTWHO)237;

	ftentry();

	ftreterr(-1,FTENOTDB);
}

#ifdef	FTLINT
int	ftnfhloc(FTAPIH apih,FTNFH nfh, char FTDLFAR **node,
  char FTDLFAR **nfid)
#else
int	ftnfhloc(apih,nfh,node,nfid)
FTAPIH 	apih;
FTNFH	nfh;
char FTDLFAR	**node;
char FTDLFAR	**nfid;
#endif
{
#ifdef	mac
FTPRAGMA (unused, (apih,nfh,node,nfid))
#endif
	FTWHO	who = (FTWHO)512;

	ftentry();

	ftreterr(-1,FTENOSRV);
}

#ifdef	FTLINT
int	ftnterm(FTAPIH apih)
#else
int	ftnterm(apih)
FTAPIH 	apih;
#endif
{
#ifdef	mac
FTPRAGMA (unused, (apih))
#endif
	return(0);
}

#ifdef	FTLINT
int	ftncdrop(FTAPIH apih)
#else
int	ftncdrop(apih)
FTAPIH 	apih;
#endif
{
#ifdef	mac
FTPRAGMA (unused, (apih))
#endif
	return(0);
}

FTNFILTT *ftnftabp()
{
	FTWHO	who = (FTWHO)568;

	ftentry();

	ftreterr((FTNFILTT *)NULL,FTENOSRV);
}

unsigned ftnpacksz(nfh)
FTNFH	nfh;
{
#ifdef	mac
FTPRAGMA (unused, (nfh))
#endif
	FTWHO	who = (FTWHO)888;

	ftentry();

	ftreterr(-1,FTENOSRV);
}

int	ftnread(nfh,buf,len)
register FTNFH	nfh;
char		*buf;
int		len;
{
#ifdef	mac
FTPRAGMA (unused, (nfh,buf,len))
#endif
	FTWHO	who = (FTWHO)928;

	ftentry();

	ftreterr(-1,FTENOSRV);
}

USHORT ftnver(nfh)
FTREG FTNFH	nfh;
{
#ifdef	mac
FTPRAGMA (unused, (nfh))
#endif
	FTWHO		who = (FTWHO)931;

	ftentry();

	ftreterr(-1,FTENOSRV);
}
#endif	/*FTHNET*/
#endif	/*FTADSRNET*/

#ifdef	FTADSINDX
#define FTADSII
#ifndef	ftityp_h
#include "ftitypes.h"
#endif
#if	defined(__STDC__)
int	ftbistrt(FTAPIH	  /* apih */,
		 char   * /* cname */,
		 char   * /* ftprog */,
		 long	  /* textlim */,
		 long	  /* srtbsiz */,
		 long	  /* flags */,
		 long	  /* msgint */,
		 FTIH  *  /* ih */)
#else	/* defined(__STDC__) */
int	ftbistrt(apih,cname,ftprog,textlim,srtbsiz,flags,msgint,ih)
FTAPIH	apih;
char	*cname;
char	*ftprog;
long	textlim;
long	srtbsiz;
long	flags;
long	msgint;
FTIH	*ih;
#endif	/* defined(__STDC__) */
{
#ifdef	mac
FTPRAGMA (unused, (apih,cname,ftprog,textlim,srtbsiz,flags,msgint,ih))
#endif
	FTWHO	who = (FTWHO)1206;

	ftentry();

	ftreterr(-1,FTENOSRV);
}

#ifdef	FTLINT
#if	defined(__STDC__)
int	ftbiresm(FTAPIH		 /* apih */,
		 FTIH		 /* ih */,
		 long		 /* retafter */,
		 int		 /* cancel */,
		 FTIDATA       * /* idata */)
#else	/* defined(__STDC__) */
int	ftbiresm(FTAPIH apih, FTIH ih, long retafter, int cancel,
	    FTIDATA *idata)
#endif	/* defined(__STDC__) */
#else
int	ftbiresm(apih,ih,retafter,cancel,idata)
FTAPIH	apih;
FTIH	ih;
long	retafter;
int	cancel;
FTIDATA	*idata;
#endif
{
#ifdef	mac
FTPRAGMA (unused, (apih,ih,retafter,cancel,idata))
#endif
	FTWHO	who = (FTWHO)1202;

	ftentry();

	ftreterr(-1,FTENOSRV);
}

#ifndef	FTADSCUPD
/* catalog update functions are no-ops unless indexing enabled */
int	ftfcupd()
{
	return(0);
}

#ifdef	FTLINT
int	ftfcsf(FTFID /* fid */)
#else
int	ftfcsf(fid)
FTFID	fid;
#endif
{
#ifdef	mac
FTPRAGMA (unused, (fid))
#endif
	return(0);
}
#if	defined(__STDC__)
int	ftfcpc(int /* c */)
#else	/* defined(__STDC__) */
int	ftfcpc(c)
int	c;
#endif	/* defined(__STDC__) */
{
#ifdef	mac
FTPRAGMA (unused, (c))
#endif
	return(0);
}

int	ftfcef()
{
	return(0);
}
#endif	/*!FTADSCUPD*/

#ifdef	FTADSMSG	/* ftgmess */
#if	defined(__STDC__)
char	*ftgmess(unsigned /* messnum */)
#else	/* defined(__STDC__) */
char	*ftgmess(messnum)
unsigned messnum;
#endif	/* defined(__STDC__) */
{
	return("");
}
#if	defined(__STDC__)
int	ftgmopen(FTAPIH	/* apih */)
#else	/* defined(__STDC__) */
int	ftgmopen(apih)
FTAPIH	apih;
#endif	/* defined(__STDC__) */
{
	FTWHO		who = (FTWHO)1121;

	ftentry();

	ftreterr(-1,FTENOSRV);
}
#if	defined(__STDC__)
int	ftgmclos(FTAPIH	/* apih */)
#else	/* defined(__STDC__) */
int	ftgmclos(apih)
FTAPIH	apih;
#endif	/* defined(__STDC__) */
{
	return(0);
}
#if	defined(__STDC__)
char	*ftgmerno(unsigned /* erno */)
#else	/* defined(__STDC__) */
char	*ftgmerno(erno)
unsigned erno;
#endif	/* defined(__STDC__) */
{
	return("");
}
#if	defined(__STDC__)
char	*ftrmess(FTAPIH		 /* apih */,
		 unsigned	 /* messnum */,
		 char	       * /* msgbuf */)
#else	/* defined(__STDC__) */
char	*ftrmess(apih,messnum,msgbuf)
FTAPIH	apih;
unsigned messnum;
char	*msgbuf;
#endif	/* defined(__STDC__) */
{
	return("");
}
#if	defined(__STDC__)
char	*ftgnmess(unsigned /* mno */)
#else	/* defined(__STDC__) */
char	*ftgnmess(mno)
unsigned mno;
#endif	/* defined(__STDC__) */
{
	return("");
}

/*VARARGS2*/		/* variable argument list */
#ifdef SVR4
int		ftuprntf(FILE * /* fp */, char * /* f */  ...)
#else
#ifdef	FTLINT
int		ftuprntf(FILE *fp, char *f, char *ip, char *ip2, char *ip3,
			char *ip4, char *ip5, char *ip6, char *ip7, char *ip8)
#else
int		ftuprntf(fp,f,ip,ip2,ip3,ip4,ip5,ip6,ip7,ip8)
FILE		*fp;
char		*f;
char		*ip,*ip2,*ip3,*ip4,*ip5,*ip6,*ip7,*ip8;
#endif
#endif
{
	return(0);
}

#ifdef	FTHDOSSDM
/*VARARGS2*/		/* variable argument list */
int		ftufprtf(fp,f,ip,ip2,ip3,ip4,ip5,ip6,ip7,ip8)
FILE		*fp;
char		*f;
char	FAR	*ip;
char	FAR	*ip2,FAR *ip3,FAR *ip4,FAR *ip5,FAR *ip6,FAR *ip7,FAR *ip8;
{
	return(0);
}
#endif	/*FTHDOSSDM*/
#endif	/*FTADSMSG*/
#endif	/*FTADSINDX*/

#ifdef	FTHNET
	/* special section for async message handlers */
	/* these are stubbed if FTADSRNET is set, or if searching/indexing
	   is disabled respectively */
#ifdef	FTADSSI
int	ftnsinfo(nfh)
register FTNFH	nfh;
{
#ifdef	mac
FTPRAGMA (unused, (nfh))
#endif
	FTWHO		who = (FTWHO)1223;
	ftentry();

	ftreterr(-1,FTENOSRV);
}
#endif	/*FTADSSI*/

#ifdef	FTADSII
#if	defined(__STDC__)
int	ftniinfo(register FTNFH	/* nfh */)
#else	/* defined(__STDC__) */
int	ftniinfo(nfh)
register FTNFH	nfh;
#endif	/* defined(__STDC__) */
{
#ifdef	mac
FTPRAGMA (unused, (nfh))
#endif
	FTWHO		who = (FTWHO)1204;
	ftentry();

	ftreterr(-1,FTENOSRV);
}

/* KLUGE: this stub is necessary so that client applications can link */
#if	defined(__STDC__)
int	ftsvloop(FTNFH /* nfh */, int /* block */)
#else	/* defined(__STDC__) */
int	ftsvloop(nfh,block)
FTNFH	nfh;
int	block;
#endif	/* defined(__STDC__) */
{
#ifdef	mac
FTPRAGMA (unused, (nfh,block))
#endif
	FTWHO		who = (FTWHO)250;

	ftentry();

	ftreterr(-1,FTENOSRV);
}
#endif	/*FTADSII*/
#endif	/*FTHNET*/
