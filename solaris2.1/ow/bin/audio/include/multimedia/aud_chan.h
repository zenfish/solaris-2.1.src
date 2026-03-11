/* @(#)aud_chan.h 1.9 89/09/27 Copyright 1988 Sun Microsystems	 */

#ifndef	_nmw_aud_chan_h
#define	_nmw_aud_chan_h

#include "c_varieties.h"


/*
 * This header describes the structures for manipulating audio channels.
 */

typedef struct aud_chan {
	struct aud_chanlist	*list;		/* ptr to playlists */
	unsigned		nchan;		/* total number of channels */
	struct aud_subhdr	*subhdr;	/* ptr to 1st audio subhdr */
} Aud_chan;

typedef struct aud_chanlist {
	struct aud_chanlist	*next;		/* next structure in list */
	struct aud_playlist	*ap;		/* playlist for this entry */
	struct aud_chanbuf	*cp;		/* channel list for playlist */
} Aud_chanlist;

typedef struct aud_chanbuf {
	struct aud_chanbuf	*next;		/* ptr to next chanbuf */
	unsigned		chan;		/* channel number */
	unsigned		buf;		/* buffer number */
} Aud_chanbuf;

#define AUD_CHAN_ALL	((unsigned)-1)


/* declare functions */
/* Need mmerrno.h for Mm_user_err_func typedef */
#include "mmerrno.h"
EXTERN_FUNCTION( int	aud_add_chan,	(Aud_playlist *, unsigned, Aud_chan **,
					Mm_user_err_func));
EXTERN_FUNCTION( int	aud_make_chanbuf,	(Aud_chan *, unsigned, void ***));
EXTERN_FUNCTION( void	aud_seek_chan,	(Aud_chan *, double *, int));
EXTERN_FUNCTION( void	aud_close_chan,	(Aud_chan *, void **));
EXTERN_FUNCTION( int	aud_chan_dataframes,	(Aud_chan *));
EXTERN_FUNCTION( int	aud_read_bytepcm,	(Aud_chan *cp, char *bufs[], int));
EXTERN_FUNCTION( int	aud_read_ulawpcm,	(Aud_chan *cp, char *bufs[], int));
EXTERN_FUNCTION( int	aud_read_shortpcm,	(Aud_chan *cp, char *bufs[], int));
EXTERN_FUNCTION( int	aud_read_longpcm,	(Aud_chan *cp, char *bufs[], int));
EXTERN_FUNCTION( int	aud_read_dblpcm,	(Aud_chan *cp, char *bufs[], int));
EXTERN_FUNCTION( int	aud_read_adpcm,	(Aud_chan *cp, char *bufs[], int));
EXTERN_FUNCTION( int	aud_write_bytepcm,	(Aud_chan *cp, char *bufs[], int));
EXTERN_FUNCTION( int	aud_write_ulawpcm,	(Aud_chan *cp, char *bufs[], int));
EXTERN_FUNCTION( int	aud_write_shortpcm,	(Aud_chan *cp, char *bufs[], int));
EXTERN_FUNCTION( int	aud_write_longpcm,	(Aud_chan *cp, char *bufs[], int));
EXTERN_FUNCTION( int	aud_write_dblpcm,	(Aud_chan *cp, char *bufs[], int));
EXTERN_FUNCTION( int	aud_write_adpcm,	(Aud_chan *cp, char *bufs[], int));

#endif /*!_nmw_aud_chan_h*/
