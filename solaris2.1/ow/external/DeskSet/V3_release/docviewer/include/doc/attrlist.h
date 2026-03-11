#ifndef	_ATTRLIST_H
#define	_ATTRLIST_H

#ident "@(#)attrlist.h	1.12 91/08/13 Copyright 1990 Sun Microsystems, Inc."


#include <doc/common.h>
#include <rpc/rpc.h>
#include <doc/list.h>

class	ATTR : public LIST {
	
    private:

	STRING		name;
	STRING		value;

	ATTR(STRING &n, STRING &v)	{ name = n; value = v; }
	ATTR(STRING &n)			{ name = n; }

	/*
	 * We must have the non-parameterized constructor because
	 *  without this, parent constructors won't get called.
	 */
	ATTR()		{}
	~ATTR()		{}

	/*
	 * When getting next attr in list, we must explicitly convert
	 * from list item to attr.
	 */
	ATTR		*Next()		{ return((ATTR *)this->LIST::Next()); }

	friend ostream	&operator << (ostream &ostr, ATTR &a)
		{ ostr << a.name << " = " << a.value << "\n"; return(ostr); }

	friend class	ATTRLIST;
};


/*
 * Class ATTRLIST manages variable-length lists of <name,value> string pairs.
 */
class	ATTRLIST {

    private:

	ATTR	*first_attr;		// first attribute in list
	ATTR	*next_attr;		// next attribute in list
	int	num_attrs;		// current attribute count

	bool_t	XdrEncode(XDR *);	// private XDR encoding routine
	bool_t	XdrDecode(XDR *);	// private XDR decoding routine
	

    public:

	ATTRLIST();		// construct empty attrlist
	~ATTRLIST();

	/*
	 * Assignop.  Allows us to do the right thing
	 * when assigning one ATTRLIST to another.
	 * Lhs list is cleared, then the attributes in the rhs list
	 * are copied into the lhs list.
	 * Returns reference to lhs list.
	 */
	ATTRLIST	&operator  = (ATTRLIST &);	// ATTRLIST = ATTRLIST

	/*
	 * Treat attribute list as an associative array XXX.
	 * Allow array-type operations using attribute name as index
	 * into the array, and attribute value as array element.
	 *
	 * XXX Describe semantics:
	 *	alist["foo"] = "bar";
	 *	bar = alist["foo"];
	 */
	STRING	&operator [] (STRING &);

	/*
	 * Get number of attributes in list.
	 */
	int	Size()		{ return(num_attrs); }	

	int	InList(STRING &);
	
	/*
	 * Get name of first, next attribute in list.
	 * Returns (STRING)NULL if no more attributes.
	 */
	STRING	FirstName();
	STRING	NextName();

	/*
	 * Delete all attributes in list.
	 */
	void	Clear();

	/*
	 * XDR conversion routine.
	 */
	friend bool_t	xdr_ATTRLIST(XDR *, ATTRLIST *);

	/*
	 * Print attribute list to output stream.
	 */
	friend ostream	&operator << (ostream &, ATTRLIST &);
};

#endif	_ATTRLIST_H
