#ident "@(#)string.cc	1.39 91/09/17 Copyright 1990 Sun Microsystems, Inc."

#include <doc/common.h>
#include <doc/string.h>


/*
 * Debugging support.
 */
#ifdef	DEBUG
/*
 * Conditionally print STRING status info
 * for debugging purposes.  Uses C++ 'stream' package.
 */
#undef	DbgPrint(x)
#define	DbgPrint(s)	DbgNit(s << ": " << r->string		\
				     << " (" << r->refcount << ")\n")
#endif	DEBUG


STRING	NULL_STRING(BOOL_TRUE);	// generically useful


/*
 * STRING_REP constructor.
 */
STRING_REP::STRING_REP(char *s)
{
	if (s == NULL) {
		string = NULL;
	} else {
		string = new char[strlen(s) + 1];
		strcpy(string, s);
	}
	
	refcount = 1;
}

/*
 * STRING_REP constructor (two strings).
 */
STRING_REP::STRING_REP(char *s1, char *s2)
{
	if (s1 == NULL  &&  s2 == NULL) {
		string = NULL;

	} else if (s1 == NULL) {
		string = new char[strlen(s2) + 1];
		strcpy(string, s2);

	} else if (s2 == NULL) {
		string = new char[strlen(s1) + 1];
		strcpy(string, s1);

	} else {
		string = new char[strlen(s1) + strlen(s2) + 1];
		strcpy(string, s1);
		strcat(string, s2);
	}
	
	refcount = 1;
}

/*
 * STRING_REP destructor.
 */
STRING_REP::~STRING_REP()
{
	assert(refcount == 0);

	if (string != NULL)
		delete(string);
}

STRING::STRING()
{
	r =  new STRING_REP(NULL);
	worm = BOOL_FALSE;
	DbgPrint("STRING constructor()");
}

STRING::STRING(BOOL worm_protected)
{
	r =  new STRING_REP(NULL);
        worm = worm_protected;
	DbgPrint("STRING constructor()");
}

STRING::STRING(char *s)
{
	r = new(STRING_REP)(s);
	worm = BOOL_FALSE;
	DbgPrint("STRING constructor(char*)");
}

STRING::STRING(char *s, BOOL worm_protected)
{
	r = new(STRING_REP)(s);
        worm = worm_protected;
	DbgPrint("STRING constructor(char*)");
}

STRING::STRING(char *s1, char *s2)
{
	r = new(STRING_REP)(s1, s2);
	worm = BOOL_FALSE;
	DbgPrint("STRING constructor(char*,char*)");
}

STRING::STRING(char *s1, char *s2, BOOL worm_protected)
{
	r = new(STRING_REP)(s1, s2);
        worm = worm_protected;
	DbgPrint("STRING constructor(char*,char*)");
}

STRING::STRING(STRING &s)
{
	r = s.r;
	r->refcount++;
	worm = BOOL_FALSE;
	DbgPrint("STRING constructor(STRING&)");
}

STRING::STRING(STRING &s, BOOL worm_protected)
{
	r = s.r;
	r->refcount++;
        worm = worm_protected;
	DbgPrint("STRING constructor(STRING&)");
}

STRING::~STRING()
{
	DbgPrint("STRING destructor");

	if (this != &NULL_STRING) {
		if (--r->refcount == 0)
			delete(r);
	}
}

STRING::operator char *()
{
	DbgPrint("STRING operator char*()");
	return(r->string);
}

/*
 * STRING assignment operator: STRING = STRING
 * Returns reference to lhs STRING.
 */
STRING &
STRING::operator =(STRING &s)
{
	assert( !this->worm );
	if (--r->refcount == 0)
		delete(r);
	r = s.r;
	r->refcount++;

	DbgPrint("STRING operator = STRING&");

	return(*this);
}

/*
 * STRING assignment operator: STRING = char*
 * Returns reference to lhs STRING.
 */
STRING &
STRING::operator =(char *s)
{
	assert( !this->worm );
	if (--r->refcount == 0)
		delete(r);

	r = new(STRING_REP)(s);

	DbgPrint("STRING operator = char*");

	return(*this);
}

/*
 * STRING assignment operator: STRING += STRING
 * Returns reference to lhs STRING.
 */
STRING &
STRING::operator +=(STRING &s)
{
	STRING_REP	*new_r;
	
	assert( !this->worm );

	/*
	 * Create new string_rep that is is a concatenation of the two strings
	 */
	new_r = new(STRING_REP)(r->string, s());

	/*
	 * Replace our old string_rep with the new one,
	 * deleting the old one if we're the last reference to it.
	 */
	if (--r->refcount == 0)
		delete(r);
	r = new_r;

	DbgPrint("STRING operator += STRING&");

	return(*this);
}

/*
 * STRING assignment operator: STRING += char*
 * Returns reference to lhs STRING.
 */
STRING &
STRING::operator +=(char *s)
{
	STRING_REP	*new_r;
	
	assert( !this->worm );

	/*
	 * Create new string_rep that is is a concatenation of the two strings
	 */
	new_r = new(STRING_REP)(r->string, s);

	/*
	 * Replace our old string_rep with the new one,
	 * deleting the old one if we're the last reference to it.
	 */
	if (--r->refcount == 0)
		delete(r);
	r = new_r;

	DbgPrint("STRING operator += char*");

	return(*this);
}

// Find the first occurence of a character in a STRING.
// Returns index of character, or -1 if not character not in string.
// This routine serves the same function as index()/strchr().
//
int
STRING::Index(char c)
{
	char	*s = this->r->string;	// internal string representation
	char	*cp;

	if ((cp = strchr(s, c))  ==  NULL)
		return(-1);

	DbgLow("STRING::Index: "
		<< *this	<< " "
		<< c		<< " "
		<< (int)(cp - s)
		<< endl);

	return(cp - s);
}

// Find the last occurence of a character in a STRING.
// Returns index of character, or -1 if not character not in string.
// This routine serves the same function as rindex()/strrchr().
//
int
STRING::RightIndex(char c)
{
	char	*s = this->r->string;	// internal string representation
	char	*cp;

	if ((cp = strrchr(s, c))  ==  NULL)
		return(-1);

	DbgLow("STRING::RightIndex: "
		<< *this	<< " "
		<< c		<< " "
		<< (int)(cp - s)
		<< endl);

	return(cp - s);
}

// Return the substring defined by the range <first_char, last_char>.
// If last_char exceeds the string length, substring just extends
// to the end of the string.
//
// NOTE: return value is static and will be overwritten on subsequent calls
//	to this routine.  XXX - should remove this restriction.
//
STRING	&
STRING::SubString(int first_char, int last_char)
{
	char		*s = this->r->string;	// internal string rep.
	int		len = Length();		// length of internal string
	int		substring_len;		// substring length
	static STRING	substring;		// static substring itself

	// Handle boundary conditions.
	//
	if (first_char >= len	||
	    first_char <  0	||
	    first_char >  last_char)
		return(NULL_STRING);

	if (last_char > len-1)
		last_char = len-1;
	substring_len = last_char - first_char + 1;


	// Create substring.
	//
	substring = &s[first_char];
	substring.r->string[substring_len] = '\0';

	DbgLow("STRING::SubString: "
		<< *this	<< "("
		<< first_char	<< ","
		<< last_char	<< ") = "
		<< substring
		<< endl);

	return(substring);
}

/*
 * Convert STRING to XDR stream.
 * See XDR section in "Network Programming" manual for details.
 */
bool_t
STRING::XdrEncode(XDR *xdrs)
{
	int	len;
	
	DbgPrint("xdr_STRING: encode");
	
	assert(xdrs->x_op == XDR_ENCODE);
	
	len = (r->string  ?  Length() + 1  :  0);

	if ( ! xdr_int(xdrs, &len))
		return(FALSE);
	if (len > 0  &&  !xdr_string(xdrs, &r->string, len))
		return(FALSE);

	return(TRUE);
}


/*
 * Convert XDR stream to STRING.
 * See XDR section in "Network Programming" manual for details.
 */
bool_t
STRING::XdrDecode(XDR *xdrs)
{
	STRING_REP	*new_r;
	int		len;
	
	assert(xdrs->x_op == XDR_DECODE);
	
		
	/*
	 * Create new (empty) string_rep.
	 * Replace the old string_rep with the new one,
	 * deleting the old one if we're the last reference to it.
	 */
	if ((new_r = new STRING_REP(NULL))  ==  NULL)
		return(FALSE);
	if (--r->refcount == 0)
		delete(r);
	r = new_r;

	/*
	 * Get the string length from the xdr stream.
	 * if non-zero (string is not NULL), allocate
	 * memory for the new string and get it from
	 * the xdr stream.
	 */
	if ( ! xdr_int(xdrs, &len))
		return(FALSE);

	if (len > 0) {
		if ((r->string = new char[len])  ==  NULL)
			return(FALSE);
		if ( ! xdr_string(xdrs, &r->string, len))
			return(FALSE);
	}


	DbgPrint("STRING: xdr decode");
	return(TRUE);
}

/*
 * XDR filter for STRINGs
 */
bool_t
xdr_STRING(XDR *xdrs, STRING *s)
{
	switch (xdrs->x_op) {

	case XDR_ENCODE:
		return(s->XdrEncode(xdrs));

	case XDR_DECODE:
		return(s->XdrDecode(xdrs));

	case XDR_FREE:
		break;
	}

	return(TRUE);
}

int 
IsBlank(STRING& s)
{
char	blank=' ';
char	*c;

	if (((c =(char*)s) != NULL) &&
	    (*c != '\0' )){
	    do {
		if (*c != blank) return 0;
	    } while (*c++);
	}
    	return 1;
}
