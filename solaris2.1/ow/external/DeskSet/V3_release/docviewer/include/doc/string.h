#ifndef	_AB_STRING_H
#define	_AB_STRING_H

#ident	"@(#)string.h	1.43 92/04/22 Copyright 1990 Sun Microsystems, Inc."

#include <string.h>
#include <rpc/rpc.h>


inline int	StrCmp(char *a, char *b)
{
	if (!a && !b)
		return(0);
	else if (!a)
		return(-1);
	else if (!b)
		return(1);
	else
		return(strcmp (a, b));
}

inline int	StrLen(char *s)
{
	return((s) ? strlen(s) : 0);
}


class	STRING_REP 
{
	char		*string;
	int		refcount;

	STRING_REP(char *);
	STRING_REP(char *, char *);
	~STRING_REP();

	friend class	STRING;
};


class	STRING {

    private:

	STRING_REP	*r;			// internal representation
	char		*operator () ()		// convenience rtn
		{ return(r->string); }
	BOOL		worm;			// Write Once Read Many

	bool_t		XdrEncode(XDR *);	// private XDR encoding routine
	bool_t		XdrDecode(XDR *);	// private XDR decoding routine


    public:

	STRING();
	STRING(BOOL);
	STRING(char *);
	STRING(char *, BOOL);
	STRING(STRING &);
	STRING(STRING &, BOOL);
	STRING(char *, char *);
	STRING(char *, char *, BOOL);
	~STRING();


	int		Length()			// string length
		{ return(StrLen(r->string)); }

	friend bool_t	xdr_STRING(XDR *, STRING *);	// XDR conversion



	// "assignment" operators of various types

	STRING		&operator  = (STRING &);	// STRING  = STRING;
	STRING		&operator  = (char *);		// STRING  = char *;

	STRING		&operator += (STRING &);	// STRING += STRING;
	STRING		&operator += (char *);		// STRING += char *;


	// "cast" operators

	operator	char *();	// (char *)STRING

	// Handy shortcut for getting the "char *" value of a STRING.
	// Returns STRING value, or "(null)" if value is NULL.
	// Particularly useful for passing STRING as argument to routines
	// such as printf() that choke when passed a NULL pointer:
	//	STRING foo;
	//	printf("value of foo is %s", ~foo);
	// And yes, I know that overloading the "~" operator like this
	// is a hack, but what the hey.
	//
	char	*operator ~ ()
		{ return(r->string ? r->string : "(null)"); }

	// "plus" (concatenate) operator with various operand combinations

	friend STRING
	operator + (STRING &s1, STRING &s2)	// STRING + STRING
		{ STRING tmp(s1(), s2()); return(tmp); }

	friend STRING
	operator + (STRING &s1, char *s2)	// STRING + char*
		{ STRING tmp(s1(), s2); return(tmp); }

	friend STRING
	operator + (char *s1, STRING &s2)	// char* + STRING
		{ STRING tmp(s1, s2()); return(tmp); }

	//XXX need to support "char* + char*" also.  Same for other operators



	// "less than" operator with various operand combinations

	friend int
	operator <  (STRING &s1, STRING &s2)
		{ return(StrCmp(s1(), s2())  <  0); }

	friend int
	operator <  (char *s1, STRING s2)
		{ return(StrCmp(s1, s2())  <  0); }

	friend int
	operator <  (STRING &s1, char *s2)
		{ return(StrCmp(s1(), s2)  <  0); }



	// "greater than" operator with various operand combinations

	friend int
	operator >  (STRING &s1, STRING &s2)
		{ return(StrCmp(s1(), s2())  >  0); }

	friend int
	operator >  (char *s1, STRING &s2)
		{ return(StrCmp(s1, s2())  >  0); }

	friend int
	operator >  (STRING &s1, char *s2)
		{ return(StrCmp(s1(), s2)  >  0); }



	// "greater than or equal to" operator with various operand combos

	friend int
	operator >=  (STRING &s1, STRING &s2)
		{ return(StrCmp(s1(), s2())  >=  0); }

	friend int
	operator >=  (char *s1, STRING &s2)
		{ return(StrCmp(s1, s2())  >=  0); }

	friend int
	operator >=  (STRING &s1, char *s2)
		{ return(StrCmp(s1(), s2)  >=  0); }



	// "less than or equal to" operator with various operand combos

	friend int
	operator <=  (STRING &s1, STRING &s2)
		{ return(StrCmp(s1(), s2())  <=  0); }

	friend int
	operator <=  (char *s1, STRING &s2)
		{ return(StrCmp(s1, s2())  <=  0); }

	friend int
	operator <=  (STRING &s1, char *s2)
		{ return(StrCmp(s1(), s2)  <=  0); }



	// "equal to" operator with various operand combos

	friend int
	operator ==  (STRING &s1, STRING &s2)
		{ return(StrCmp(s1(), s2())  ==  0); }

	friend int
	operator ==  (char *s1, STRING &s2)
		{ return(StrCmp(s1, s2())  ==  0); }

	friend int
	operator ==  (STRING &s1, char *s2)
		{ return(StrCmp(s1(), s2)  ==  0); }

	friend int
	IsBlank (STRING &) ;

	// "not equal to" operator with various operand combos

	friend int
	operator !=  (STRING &s1, STRING &s2)
		{ return(StrCmp(s1(), s2())  !=  0); }

	friend int
	operator !=  (char *s1, STRING &s2)
		{ return(StrCmp(s1, s2())  !=  0); }

	friend int
	operator !=  (STRING &s1, char *s2)
		{ return(StrCmp(s1(), s2)  !=  0); }

	// Find the first/last occurence of a character in a STRING.
	// Returns index of character, or -1 if not character not in string.
	// These routines serve the same function as index()/rindex() and
	// strchr()/strrchr().
	//
	int	Index(char);
	int	RightIndex(char);

	// Return the substring defined by the range <first_char, last_char>.
	// If last_char exceeds the string length, substring just extends
	// to the end of the string.
	//
	// NOTE: return value is static and will be overwritten
	//	on subsequent calls to this routine.
	//
	STRING	&SubString(int first_char, int last_char);
#define	END_OF_STRING	MAXINT


	// Get character from string.
	//
	char	operator [] (int index)
		{
			assert(r->string != NULL);
			assert(index >= 0  &&  index < Length());
			return(r->string[index]);
		}


	// Print string value.
	//
	friend ostream	&
	operator <<  (ostream &ostr, STRING &s)
		{ return(ostr << s()); }
};


/*
 * NULL string - generically useful (and usable) by anyone
 * as return value, etc.
 *
 * WARNING: assigning a value to NULL_STRING will really hose things up -
 * don't do it!
 */
extern STRING	NULL_STRING;

#endif	_AB_STRING_H
