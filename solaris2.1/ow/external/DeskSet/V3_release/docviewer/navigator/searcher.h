#ifndef	_SEARCHER_H
#define	_SEARCHER_H

#ident "@(#)searcher.h	1.49 92/01/15 Copyright 1990 Sun Microsystems, Inc."

// This file contains the interface definition for the SEARCHER class.
// Searcher manages the application interface to the Ful/Text
// search and retrieval API.  The current Ful/Text API is restricted to
// a single thread (session) per application due to low level operations
// that are currently not implemented in a reentrant fashion.
// There should be one and only one SEARCHER active per application at a time.
//

#include "searchdoc.h"
#include "searchkey.h"

// Forward references.
//
class	QUERY;
class	SEARCHER;


// Fulcrum Ful/Text collection.
//
class	FTCOLL {

    private:

	FTFIG		config;
	FTBH		collection;
	FTCH		catalog;
	STRING		name;
	SEARCH_KEY	*key_list;
	int		num_keys;
	ZONEWEIGHTS	*weight_list;
	int		num_weights;

	BOOL		is_inited;	// has 'Init()' been called?

	void		InitWeights();


    public:

	FTCOLL();
	~FTCOLL();

	// Initialize collection whose path is 'cpath'.
	//
	STATUS		Init(STRING &cpath);
	BOOL		IsInited()		{ return(is_inited); }

	// Get collection's list of search keys.
	//
	SEARCH_KEY	*GetSearchKeys()	{ return(key_list); }
	int		GetNumKeys()		{ return(num_keys); }

	// Get collection's list of zone weights.
	//
	ZONEWEIGHTS	*GetZoneWeights()	{ return(weight_list); }
	int		GetNumWeights()		{ return(num_weights); }

	// Get collection's FTBH handle.
	//
	FTBH		GetCollectionHandle()	{ return(collection); }

	// Get collection's path name.
	//
	STRING		&GetName()		{ return(name); }

	// Read record from collection's catalog.
	// Returns static FTCINFO that is overwritten on subsequent calls.
	//
	FTCINFO		*GetCatalogEntry(FTCID cid);

	friend		SEARCHER;

#ifdef	DEBUG
	friend ostream	& operator << (ostream &, FTCOLL *);
#endif	/*DEBUG*/
};

class	SEARCHER {

    private:

	// Each thread of Ful/Text api processing requires a separate
	// handle for tracking non-reentrant data structures.
	//
	FTAPIH		api;

	// List of collections we're currently dealing with.
	//
	FTCOLL		**collection_list;
	FTBH		*collection_handles;
	int		current_collection;
	int		num_collections;

	// Initialize the Ful/Text search engine.
	//
	STATUS		InitFT();

	// Construct the path name of the Primary Language index
	// corresponding to the English index 'pathstr'.
	//
	STRING		&GetLanguagePath(STRING &pathstr);

	// Determine whether a given search hit should be masked out
	// because it occurs in an English book that is not visible
	// in the "language translucency" scheme.
	//
	BOOL		LanguageMask(FTCOLL *collection, SEARCHDOC *hit);

	// Has 'Init()' been called?
	//
	BOOL		is_inited;


    public:

	SEARCHER();
	~SEARCHER();

	// Initialize searcher with list of collections
	// that we'll be searching.
	//
	STATUS	Init(STRING &collections);
	BOOL	IsInited()		{ return(is_inited); }

	// Perform search operation on all open collections.
	//
	STATUS	DoSearch(QUERY *);

	// Get handle for one of the open collectins.
	//
	FTCOLL	*GetCollection(int which);
	int	NumCollections()	{ return(num_collections); }

#ifdef	DEBUG
	friend ostream	&operator << (ostream &, SEARCHER *);
#endif	/*DEBUG*/
};

#endif	_SEARCHER_H
