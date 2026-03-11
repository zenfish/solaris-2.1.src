
#ifndef	_COMPOSITE_H
#define	_COMPOSITE_H

#ident	"@(#)composite.h	1.3 91/05/23 Copyright 1990 Sun Microsystems, Inc."

#include <stdarg.h>
#include <malloc.h>

					/* This class defines an object to be
					   used in composing strings into
					   phrases in a manner that supports
					   Internationalization.  The
					   arguments to the constructor or
					   "compose" member function should
					   be strings retrieved via gettext.
					   Tke "format" argument (first) should
					   be a format string for (v)(s)printf
					   that uses the N$ feature	      */

class	COMPOSITE_STRING {

    private:

	static	int	number_of_active_composites;

	char	*composed_string;

    public:

	COMPOSITE_STRING() { composed_string = (char *) NULL;
			     DbgHigh("COMPOSTE_STRING::constructor()\n");
			     number_of_active_composites++; }
	COMPOSITE_STRING(char *format ...);

	void compose(char *format ...);

	char *get_string( void ) { return( composed_string ); }

	int  get_count( void ) { return( number_of_active_composites ); }

	void release( void ) { DbgHigh( "release \"" );
			       DbgHigh( composed_string );
			       DbgHigh( "\"\n" );
			       number_of_active_composites--;
			       if (composed_string != (char *) NULL)
			       free( composed_string ); }

#ifndef	GOTOS_USED_HERE
					/* Destructor cannot be used because
					   of following compiler error
					   "sorry, not implemented: label in
					    block with destructors"	     */
	~COMPOSITE_STRING() { DbgHigh( "Destructor \"" );
			      DbgHigh( composed_string );
			      DbgHigh( "\"\n" );
			      number_of_active_composites--;
			      if (composed_string != (char *) NULL)
			      free( composed_string ); }

#endif

};


#endif	_COMPOSITE_H
