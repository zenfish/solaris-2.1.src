#ifndef	_SEARCHKEY_H
#define	_SEARCHKEY_H

#ident "@(#)searchkey.h	1.1 91/10/29 Copyright 1990 Sun Microsystems, Inc."

#include	"common.h"

// SEARCH_KEY implements the a search scoping key object.
//
class	SEARCH_KEY {

    private:

	STRING	key;
	STRING	title;
	BOOL	is_enabled;

    public:

	SEARCH_KEY()			{ is_enabled = BOOL_FALSE; }
	void	Init(STRING &k, STRING &t)	{ key = k; title = t; }

	STRING	&GetKey()		{ return(key); }
	STRING	&GetTitle()		{ return(title); }
	BOOL	IsEnabled()		{ return(is_enabled); }
	void	Enable()		{ is_enabled = BOOL_TRUE; }
	void	Disable()		{ is_enabled = BOOL_FALSE; }

	static SEARCH_KEY	*ReadKeysFile(STRING &keyfile, int *num_keys);
};


// The zone weight structure holds query weighting information.
//
typedef struct {
	int	zone;
	int	weight;
	char	*name;
} ZONEWEIGHTS;

#endif	_SEARCHKEY_H
