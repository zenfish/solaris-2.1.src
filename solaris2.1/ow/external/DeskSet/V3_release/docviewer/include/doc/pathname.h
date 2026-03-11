#ifndef	_PATHNAME_H
#define	_PATHNAME_H

#ident "@(#)pathname.h	1.2 91/09/18 Copyright 1991 Sun Microsystems, Inc."


#include <doc/common.h>


// Standard unix pathname object.
// PATHNAME derived from the STRING class.
//
class	PATHNAME : public STRING {

    private:

    public:

	// Various flavors of PATHNAME constructors.
	//
	PATHNAME()					{ }
	PATHNAME(STRING &path) : STRING(path)		{ }
	PATHNAME(char *path) : STRING(path)		{ }
	~PATHNAME()					{ }

	// Extract path components.
	// BaseName() and DirName() are equivalent to the shell 'basename'
	// and 'dirname' commands.  DirName() returns all but the
	// last component of a path name.  BaseName() delivers the rest.
	//
	// Here's what it does:
	//	pathname	BaseName()	DirName()
	//	========	==========	=========
	//	/foo/bar/zot	/foo/bar	zot
	//	/foo/bar	/foo		bar
	//	/foo		/		foo
	//	/		/		<empty>
	//	foo/bar		foo		bar
	//	foo		.		foo
	//	<empty>		.		<empty>
	//	. (dot)		.		.
	//	.. (dotdot)	.		..
	//
	// Both methods return a reference to a static PATHNAME
	// that will get overwritten on subsequent calls.
	//
	PATHNAME	&DirName();
	STRING		&BaseName();

	// Get the suffix for this path (e.g., ".c").
	//
//	STRING		&Suffix();	// XXX TBD

	// Determine whether path is absolute (starts with "/") or
	// relative.  "dot relative" means relative to current or parent
	// directory ("./" or "../").
	//
	BOOL	IsRelativePath();
	BOOL	IsDotRelativePath();
	BOOL	IsAbsolutePath();

	// Various flavors of PATHNAME assignment operators.
	// XXX - I don't understand why PATHNAME doesn't simply
	//	inherit the existing STRING versions of these operators.
	//	Why do I need to explicitly define PATHNAME versions
	//	of these operators that are simply redirectors
	//	to the STRING versions?
	//
	PATHNAME	&operator = (STRING &path)	// PATHNAME = STRING
			{	this->STRING::operator=(path);
				return(*this);
			}
	PATHNAME	&operator = (char *path)	// PATHNAME = char *
			{	this->STRING::operator=(path);
				return(*this);
			}
	PATHNAME	&operator += (STRING &path)	// PATHNAME += STRING
			{	this->STRING::operator+=(path);
				return(*this);
			}
	PATHNAME	&operator += (char *path)	// PATHNAME += char *
			{	this->STRING::operator+=(path);
				return(*this);
			}
};

// Useful standard paths.
//
extern PATHNAME	ROOT_PATHNAME;
extern PATHNAME	DOT_PATHNAME;
extern PATHNAME	DOTDOT_PATHNAME;
extern PATHNAME	NULL_PATHNAME;

#endif	_PATHNAME_H
