/* @(#)aud_playlist.h 1.6 89/08/23 Copyright 1988 Sun Microsystems	 */

#ifndef	_nmw_aud_playlist_h
#define	_nmw_aud_playlist_h


#include "c_varieties.h"

/*
 * This header describes the structures for manipulating audio extents.
 */

typedef struct aud_playlist {
	double			starttime;	/* start time of data */
	struct aud_extent	*extpos;	/* current extent */
	off_t			pos;		/* current pos in extent */
	struct aud_extent	*ext;		/* ptr to extent list */
} Aud_playlist;

typedef struct aud_extent {
	struct aud_extent	*next;		/* ptr to next in list */
	struct aud_extent	*prev;		/* ptr to previous in list */
	MM_FILE			*fp;		/* file ref for this extent */
	Aud_subhdr		shdr;		/* audio subheader */
	off_t			start;		/* data offset of start */
	off_t			end;		/* data offset of end */
	double			time_constant;	/* offset<->seconds constant */
} Aud_extent;


/* declare functions */
/* Need mmerrno.h for Mm_user_err_func typedef */
#include "mmerrno.h"
EXTERN_FUNCTION( int	aud_build_playlist,	(Mm_extlist *, Mm_property **, 
	Aud_playlist **, Mm_user_err_func));
EXTERN_FUNCTION( int	aud_add_playlist,	(MM_FILE *, Aud_playlist **));
EXTERN_FUNCTION( void	aud_free_playlist,	(Aud_playlist *));
EXTERN_FUNCTION( void	aud_remove_start_time,	(DOTDOTDOT));
EXTERN_FUNCTION( void	aud_adjust_prop_time,	(DOTDOTDOT));
EXTERN_FUNCTION( void	aud_seek_playlist,	(Aud_playlist *, double *, int));
EXTERN_FUNCTION( int	aud_read_playlist,	(Aud_playlist *, char *, int));
EXTERN_FUNCTION( int	aud_write_playlist,	(Aud_playlist *, char *, int));

#endif /*!_nmw_aud_playlist_h*/
