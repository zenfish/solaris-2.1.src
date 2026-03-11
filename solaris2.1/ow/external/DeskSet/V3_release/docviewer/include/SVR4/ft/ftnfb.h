/*static char *sccsid="@(#) ftnfb.h (1.2)  10:13:36 13 Oct 1992";

   ftnfb.h -- type declarations for network filter layer

  | Who Rel  Date     | Comment
  |-------------------|---------------------------------
  | bf  5.0D 90/08/21 | add vcrecno
  | bf  5.0D 90/08/10 | prefix FTNVCIRC element names with vc
  | bf  5.0D 90/08/07 | add FTNVCIRC
  | bf  5.0D 90/07/25 | add n_proto, n_flags; change n_data to long--alignment
  | bf  5.0C 90/03/16 | add n_list to FTNFILTT
  | bf  5.0A 89/12/05 | drop n_ebuf
  | bf  5.0  89/11/07 | include fthandle.h instead of ftgtypes.h
  | bf  4.6  89/02/09 | rename to ftnfb.h; split out ftnfuncs.h
  |-------------------|---------------------------------

  | Fulcrum Ful/Text Copyright (c) Fulcrum Technologies Inc. 1984 - 1990.
  | All rights strictly reserved.
  | This is an unpublished work; reproduction, disclosure, or re-creation
  | of embodied computer programs or algorithms is prohibited.    */

#ifndef	ftnfb_h
#define ftnfb_h	1

#ifndef	fthndl_h
#include "fthandle.h"	/* FTNFH */
#endif
#ifndef	ftgcon_h
#include "ftgconst.h"	/* FTGNODESZ, FTGMXFILT */
#endif

	/* network filter stream macros */
#define ftnfbcls(nfb)		((*(nfb)->n_close)(nfb))
#define ftnfbrd(nfb,b,l)	((*(nfb)->n_read)(nfb,b,l))
#define ftnfbwrt(nfb,b,l)	((*(nfb)->n_write)(nfb,b,l))

	/* ftnfb -- control block used by network filters */
typedef struct ftnfb {
	int		(*n_close)();	/* set of network i/o functions */
	int		(*n_read)();
	int		(*n_write)();
	int		n_packsz;	/* optimal packet size */
	unsigned	n_flags;	/* flag bits */
	char		*n_buf;		/* ftnprntf/scanf buffer */
	char		*n_ptr;		/* current buffer position */
	char		*n_epkt;	/* end-of-packet for ftnscanf */
	FTNFH		n_next;		/* next filter in chain or NULL */
	USHORT		n_proto;	/* protocol version in use */
	long		n_data[1];	/* private data kept by functions */
} FTNFB;

	/* ftnfiltt -- network filter table entry */
typedef struct ftnfiltt {
	char		*n_nfid;	/* network filter-id string */
	FTNFB		*(*n_open)();	/* client open */
	FTNFB		*(*n_serve)();	/* server open */
	int		(*n_find)();	/* directory services: find */
	int		(*n_list)();	/* directory services: list */
} FTNFILTT;

	/* ftnvcirc - maintain a virtual circuit with use count */
typedef struct ftnvcirc {
	FTNFH	vcnfh;
	int	vcusecnt;
	char	vcrecno;
	char	vcnode[FTGNODESZ];
	char	vcnfid[FTGMXFILT];
} FTNVCIRC;

#include "ftnfuncs.h"

#endif	/*!ftnfb_h*/
