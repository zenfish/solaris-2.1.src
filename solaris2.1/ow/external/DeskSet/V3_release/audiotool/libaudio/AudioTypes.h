/* Copyright (c) 1990 by Sun Microsystems, Inc. */

#ifndef _MULTIMEDIA_AUDIOTYPES_H
#define	_MULTIMEDIA_AUDIOTYPES_H

#ident	"@(#)AudioTypes.h	1.9	92/05/29 SMI"

#include <limits.h>
#include <math.h>
#include <float.h>
#include <fcntl.h>
#include <sys/types.h>

#include "audio_hdr.h"

// Types used in the audio API

// Size of buffers, length of audio read/write (could be larger than SSIZE_MAX)
// XXX - would be size_t, if it was properly declared in <sys/types.h>
//typedef unsigned long AudioBuflen;

// Length of audio extents (could be larger than a AudioBuflen)
// XXX - is this needed???
// XXX - would be off_t, if it was unsigned
//typedef unsigned long AudioLength;

// Values used for indeterminate size (e.g., data passed through a pipe)
const double		AUDIO_UNKNOWN_TIME = DBL_MAX;
// XXX - this should be a size_t (C++ bug)
// XXX - already in audio_hdr.h ...
// const unsigned long	AUDIO_UNKNOWN_SIZE = ~0;

// Error severity
enum AudioSeverity {
	InitMessage,			// debugging message from constructor
	InitFatal,			// fatal error from constructor
	Message,			// debugging message
	Warning,			// non-fatal error
	Error,				// potentially severe error
	Consistency,			// internal consistency warning
	Fatal,				// fatal internal error
};


// XXX - types and values that ought to be defined elsewhere
// POSIX read/write return value
#ifndef SVR4			/* defined in sys/types.h */
typedef long ssize_t;
#endif

// Used in SetPosition methods
enum Whence { Absolute = 0, Relative = 1, Relative_eof = 2};

// Size of the largest read()/write() system call
#ifndef SSIZE_MAX
const unsigned long SSIZE_MAX = INT_MAX;
#endif

// XXX - classes that ought to be defined elsewhere

// A Boolean 'primitive type' with values TRUE and FALSE

#ifdef SVR4			/* already in sys/types.h */
# undef	 FALSE
# define FALSE	B_FALSE
# undef  TRUE
# define TRUE	B_TRUE
#else
enum boolean_t { FALSE = 0, TRUE = 1};
#endif

class Boolean {
private:
	boolean_t	value;		// value is TRUE or FALSE
public:
	inline Boolean (boolean_t x = FALSE): value(x)	// Constructor
	    { }
	inline Boolean (int x)				// Constructor from int
	    { value = (x == 0) ? FALSE : TRUE; }
	inline Boolean operator=(int x)			// Assignment from int
	    { return (value = (x == 0) ? FALSE : TRUE); }
	inline operator int()				// Cast to integer
	    { return ((value == TRUE) ? 1 : 0); }
	inline Boolean operator!()			// Logical not
	    { return ((value == TRUE) ? FALSE : TRUE); }
};

// A 'primitive type' for file access modes
enum fileaccess_t {
    None = 0, ReadOnly = 1, WriteOnly = 2, ReadWrite = 3,
    AppendOnly = 6, ReadAppend = 7,
};
class FileAccess {
private:
	fileaccess_t	mode;		// combined mode
public:
	FileAccess (fileaccess_t x = None): mode(x) { }	// Constructor
	inline operator fileaccess_t()			// Cast to enum
	    { return (mode); }
	inline operator int() {				// Cast to integer
	    switch (mode) {
	    case None: return (-1);
	    case ReadOnly: return (O_RDONLY);
	    case WriteOnly: return (O_WRONLY);
	    case ReadWrite: return (O_RDWR);
	    case AppendOnly: return (O_WRONLY | O_APPEND);
	    case ReadAppend: return (O_RDWR | O_APPEND);
	    }
	}
	// These tests depend on the actual enum values
	inline Boolean Readable() const			// TRUE if readable
	    { return ((int)mode & 1); }
	inline Boolean Writeable() const		// TRUE if writeable
	    { return ((int)mode & 2); }
	inline Boolean Append() const			// TRUE if append only
	    { return ((int)mode & 4); }
};


// Define a small number corresponding to minor floating-point bit errors
const double		AUDIO_MINFLOAT = .00000001;

// Define a 'double' class that allows some leeway in magnitude checking
// to try to correct for small errors due to floating-point imprecision
class Double {
private:
	double	val;
public:
	Double(double x = 0.): val(x) { }
	Double(const Double &x): val(x.val) { }
	inline int Undefined() const
	    { return (val == AUDIO_UNKNOWN_TIME); }
	inline operator double() const
	    { return (val); }
	inline Double& operator+=(double y)
	    { val += y; return (*this); }
	inline Double& operator-=(double y)
	    { val -= y; return (*this); }
};

inline double fabs(double x)
    { return ((x >= 0.) ? x : -x); }

inline double min(const Double& x, const Double& y)
    { return (((double)x <  (double)y) ? (double)x : (double)y); }
inline double min(const Double& x, double y)
    { return (((double)x <  (double)y) ? (double)x : (double)y); }
inline double min(double x, const Double& y)
    { return (((double)x <  (double)y) ? (double)x : (double)y); }

inline double max(const Double& x, const Double& y)
    { return (((double)x >  (double)y) ? (double)x : (double)y); }
inline double max(const Double& x, double y)
    { return (((double)x >  (double)y) ? (double)x : (double)y); }
inline double max(double x, const Double& y)
    { return (((double)x >  (double)y) ? (double)x : (double)y); }

inline int operator==(const Double &x, const Double &y)
    { return (fabs((double)x - (double)y) <= AUDIO_MINFLOAT); }
inline int operator==(const Double &x, double y)
    { return (fabs((double)x - (double)y) <= AUDIO_MINFLOAT); }
inline int operator==(double x, const Double &y)
    { return (fabs((double)x - (double)y) <= AUDIO_MINFLOAT); }

inline int operator!=(const Double &x, const Double &y)
    { return (!(x == y)); }
inline int operator!=(const Double &x, double y)
    { return (!(x == y)); }
inline int operator!=(double x, const Double &y)
    { return (!(x == y)); }

inline int operator<=(const Double &x, const Double &y)
    { return (((double)x < (double)y) || (x == y)); }
inline int operator<=(const Double &x, double y)
    { return (((double)x < (double)y) || (x == y)); }
inline int operator<=(double x, const Double &y)
    { return (((double)x < (double)y) || (x == y)); }

inline int operator>=(const Double &x, const Double &y)
    { return (((double)x > (double)y) || (x == y)); }
inline int operator>=(const Double &x, double y)
    { return (((double)x > (double)y) || (x == y)); }
inline int operator>=(double x, const Double &y)
    { return (((double)x > (double)y) || (x == y)); }

inline int operator<(const Double &x, const Double &y)
    { return (!(x >= y)); }
inline int operator<(const Double &x, double y)
    { return (!(x >= y)); }
inline int operator<(double x, const Double &y)
    { return (!(x >= y)); }

inline int operator>(const Double &x, const Double &y)
    { return (!(x <= y)); }
inline int operator>(const Double &x, double y)
    { return (!(x <= y)); }
inline int operator>(double x, const Double &y)
    { return (!(x <= y)); }

inline Double& operator+=(Double &x, const Double &y)
    { return (x += (double)y); }
inline double operator+=(double &x, const Double &y)
    { return (x += (double)y); }
inline Double& operator-=(Double &x, const Double &y)
    { return (x -= (double)y); }
inline double operator-=(double &x, const Double &y)
    { return (x -= (double)y); }

inline int Undefined(const Double &x)
    { return (x.Undefined()); }
inline int Undefined(double x)
    { return (x == AUDIO_UNKNOWN_TIME); }


#endif /* !_MULTIMEDIA_AUDIOTYPES_H */
