/*static char *sccsid="@(#) ftfmt.h (1.2)  10:13:31 13 Oct 1992";

   ftfmt.h -- type definitions for word-wrap pseudo-filter

  | Who Rel  Date     | Comment
  |-------------------|---------------------------------
  | swr 5.0D 90/10/19 | 90101804: added FTVFMT to choose ftfmtcol or ftvfmtcol
  | bf  5.0  89/11/07 | include fthandle.h instead of ftgtypes.h
  | bf  4.6  89/04/04 | FTPL
  |-------------------|---------------------------------

  | Fulcrum Ful/Text Copyright (c) Fulcrum Technologies Inc. 1984 - 1990.
  | All rights strictly reserved.
  | This is an unpublished work; reproduction, disclosure, or re-creation
  | of embodied computer programs or algorithms is prohibited.    */

#ifndef	FTFMTCOL

#ifdef	FTHSDM
#ifndef	FTFUFILT
	/* old user interface */
#define FTMAXFMT	8		/* max number of unique format states */
#else
	/* u-filter */
#define FTMAXFMT	20
#endif
#define FTFMTCOL	132		/* columns in tab rack */
#else	/*FTHLDM*/
#define FTMAXFMT	50
#define FTFMTCOL	256
#endif	/*FTHLDM*/

#define FTFMTSIZ	FTMAXFMT + 2	/* size of format vector */
#define FTWRKFMT	FTMAXFMT	/* vector element for working format */
#define FTTMPFMT	FTMAXFMT + 1	/* element for temporary changes */
#define FTDFLFMT	0		/* element for defaults */

#ifdef	FTFMTGLB
#ifdef	FTVFMT		/* indicates api/ftvfmt (used by ft, ftpr) */
int	ftvfmtcol = FTFMTCOL;
#else			/* indicates bpi/ftfmt */
int	ftfmtcol = FTFMTCOL;		/* default right margin limit */
#endif
#else	/*!FTFMTGLB*/
#ifdef	FTVFMT		/* indicates api/ftvfmt (used by ft, ftpr) */
extern	int	ftvfmtcol;
#else			/* indicates bpi/ftfmt */
extern	int	ftfmtcol;
#endif
#endif	/*!FTFMTGLB*/

/*	NOTE: The following macros are not defined for column values greater
	than FTFMTCOL, even though the right margin may exceed this value.
*/

#ifdef	CLAN7			/* CLAN7 chokes on the tabtop macro */
#define ftfmtchk(rack, col)	fttbstp(rack, col)
#else
#define ftfmtchk(rack, col)	((rack[(col-1) / 8] >> ((col-1) % 8)) & 0x01)
#endif
#define ftfmtset(rack, col)	(rack[(col-1) / 8] |= (0x01 << ((col-1) % 8)))

	/* the FTVSTATE structure is used to remember document format
	   at frame boundaries */
typedef struct _FTVSTATE	{
	USHORT		lmargin,	/* column position of left margin */
			rmargin,	/* column of right margin */
			tindent,	/* column of temporary indent */
			scol,		/* centering; current col of text */
			cntr;		/* centering; col to center on */
	char		*stb;		/* centering; ptr to text to center */
	UCHAR		tabs[FTFMTCOL / 8 + 1];
} FTVSTATE;

/* The following defines map the zeroeth long from an FTFB into state info */

/* to obtain the values: */
#define ftvsvat(l) \
	(int)(l & 0xffff)		/* video attribute */
#define ftvsndx(l) \
	(int)(((l & 0x00ff0000)>>16)&0x00ff)   /* index into format vector */
#define ftvscol(l) \
	(int)(((l & 0xff000000)>>24)&0x00ff)   /* used only by ftvflout */

/* to set the values: */
#define ftvpvat(l, vat) (l = (l & 0xffff0000) | (vat & 0xffff))
#define ftvpndx(l, ndx) (l = (l & 0xff00ffff) | ((long)(ndx & 0xff) << 16))
#define ftvpcol(l, col) (l = (l & 0x00ffffff) | ((long)(col & 0xff) << 24))

#ifdef	FTLINT
	/* pull in some definitions required for function prototypes */
#ifndef ftfb_h
#include "ftfb.h"	/* FTFB */
#endif
#ifndef fthndl_h
#include "fthandle.h"	/* FTVCC */
#endif
#endif	/*FTLINT*/

extern int	ftfucseq FTPL((FTFB *, int *, int [], int, int, int *,
		    FTVSTATE [], int *, char [], FTVCC *, int, char *, int));
extern int	ftfminit FTPL((FTVSTATE [], int));
extern int	ftfmcopy FTPL((FTVSTATE [], int, int));
extern int	ftfmcmpr FTPL((FTVSTATE [], int, int));
extern int	ftfmgetx FTPL((FTVSTATE [], int *));
extern int	ftfucntr FTPL((FTVSTATE *, char *, char *, int *, int));

#endif	/*!FTFMTCOL*/
