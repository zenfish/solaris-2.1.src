/*static char *sccsid="@(#) ftftypes.h (1.2)  10:13:33 13 Oct 1992";

   ftftypes.h  - include file for filters

  | Who Rel  Date     | Comment
  |-------------------|---------------------------------
  | AH	5.0A 89/12/29 | Added FTF_CACHE
  | DG	5.0  89/10/05 | ftffpeek()
  | DG	4.6  88/12/22 | move translation tables symbols to pi/fttrtget.c
  |-------------------|---------------------------------

  | Fulcrum Ful/Text Copyright (c) Fulcrum Technologies Inc. 1984 - 1990.
  | All rights strictly reserved.
  | This is an unpublished work; reproduction, disclosure, or re-creation
  | of embodied computer programs or algorithms is prohibited.    */

#ifndef fthio_h
#include "fthio.h"
#endif
#ifndef ftfb_h
#include "ftfb.h"
#endif

#ifdef FTHUCHAR
#define ftfctint(c)	((int)(c))
#define ftfpctint(p)	((int)(*(p)))
#define ftfgetint(p)	((int)(*(p)++))
#define ftfugtint(p,c)	((int)(*--(p)=(c)))
#ifdef	mc68k	/* mightyframe compiler bug work-around */
#define ftfputint(p,c)	(*(p)++=(c))
#else
#ifdef	m68k	/* targon 31 compiler bug work-around */
#define ftfputint(p,c)	(*(p)++=(c))
#else
#ifdef	MOT2000 /* Motorola 2000 compiler bug work-around */
#define ftfputint(p,c)	(*(p)++=(c))
#else
#define ftfputint(p,c)	((int)(*(p)++=(c)))
#endif
#endif
#endif
#else	/* !FTHUCHAR */
#define ftfctint(c)	((c)&0xff)
#define ftfpctint(p)	(*(p)&0xff)
#define ftfgetint(p)	(*(p)++&0xff)
#define ftfugtint(p,c)	(0xff&(*--(p)=(c)))
#define ftfputint(p,c)	(0xff&(*(p)++=(c)))
#endif	/* FTHUCHAR  */

#define ftfgetc(p)	(--(p)->ftfb_cnt>=0 ? ftfgetint((p)->ftfb_ptr) \
					  : (*(p)->ftfb_fbuf)(p))
#define ftfungetc(c,p)	((p)->ftfb_flag |= FTF_IOUGC, ++(p)->ftfb_cnt, \
				ftfugtint((p)->ftfb_ptr,(c)))
#define ftfputc(c,p)	(((p)->ftfb_ptr<(p)->ftfb_base+(p)->ftfb_bsiz)? \
  ((p)->ftfb_flag |= FTF_UPD, (p)->ftfb_cnt--, \
  ftfputint((p)->ftfb_ptr,(unsigned)(c))): \
  (*(p)->ftfb_pbuf)((unsigned)(c),(p)))
#define ftfpeek(p)   ((p)->ftfb_cnt>0 ? (int)(*(p)->ftfb_ptr&0377) : ftfpbuf(p))
#define ftffpeek(p) ((p)->ftfb_cnt>0 ? (int)(*(p)->ftfb_ptr&0377) : ftffpbuf(p))
#define ftfeof(p)	((p)->ftfb_flag & FTF_IOEOF)
#define ftferror(p)	((p)->ftfb_flag & FTF_IOERR)
#define ftfrfd(p)	((int)((p)->ftfb_file))
#define ftfileno(p)	(ftfrtofd(ftfrfd(p)))
#define ftfclerr(p)	((p)->ftfb_flag &= ~FTF_IOEOF & ~FTF_IOERR)

	/* ftf versions of C-library file I/O macros */
#define ftfclose(p)	((*(p)->ftfb_close)(p))
#define ftftell(p,o)	((*(p)->ftfb_tell)(p,o))
#define ftfseek(p,o)	((*(p)->ftfb_seek)(p,o))
#define ftftsize(p)	((p)->ftfb_tsize)
	/* macro to return default editor name */
#define ftfedit(p)	((p)->ftfb_edit)

	/* flags used in FTFB ftfb_flag */
	/* opened for read */
#define FTF_IOR 	1
	/* ungetc has been performed in current buffer (must re-read if seek) */
#define FTF_IOUGC	2
	/* must re-seek for every read (used by ftisrt) */
#define FTF_IOSK	4
#define FTF_IOVE	8
	/* at EOF */
#define FTF_IOEOF	0x10
	/* error encountered */
#define FTF_IOERR	0x20
	/* opened for write */
#define FTF_IOW 	0x40
	/* buffer updated */
#define FTF_UPD 	0x80
	/* buffer malloc'd, must be freed or cached at close */
#define FTF_MBF 	0x100
	/* file is a library file */
#define FTF_ISLIB	0x200
	/* file is located on another node */
#define FTF_RMT 	0x400
	/* current buffer is last in file */
#define FTF_LAST	0x800
	/* Don't free ftfb on ftfclose.  It will be cached */
	/* Used in catalog read streams where immediate reuse of */
	/* ftfb is likely */
#define FTF_CACHE	0x1000

	/* separator char used between filters in the filter list */
#define FTFLSEP ':'
	/* separator between lib expansion filter list and model filter list*/
#define FTFLBSEP '!'
	/* marker for location info of a library's model filter list */
#define FTFLLOC  '@'
	/* separator char used to separate parameters of a filter */
#define FTFPSEP  '/'
