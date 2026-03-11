#ifndef _SEARCHDOC_H
#define _SEARCHDOC_H

#ident "@(#)searchdoc.h	1.12 91/10/03 Copyright 1990 Sun Microsystems, Inc."

#include	"common.h"

#define FTLINT
#define FTHANSIC
extern "C" {
#include <ft/ftdefs.h>
}

#define	FIELD_OBJECTID	(65)
#define	FIELD_TITLE	(66)

class SEARCHDOC{
	STRING		object_id;
	STRING		title;
	long		weight;
	int		cid;

public:
	SEARCHDOC()			;
	~SEARCHDOC()			;

	void	SetFields( FTCINFO & )  	;
	void	SetHitInfo(long w)  	{ weight = w ; }; 

	STRING	&ObjectId() 		{ return object_id; } ;
	STRING	&Title() 		{ return title; } ;
	STRING	*Weight() 		;

	int	GetWeight() 		{ return weight; } ;
	int	GetCid() 		{ return cid; } ;

        friend          ostream & operator <<  (ostream &, SEARCHDOC &) ;
};
#endif
