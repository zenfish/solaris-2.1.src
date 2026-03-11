#ifndef _PS_LINK_H_
#define _PS_LINK_H_

#ident "@(#)ps_link.h	1.3 91/05/07 Copyright 1989 Sun Microsystems, Inc."

#include <doc/common.h>
#include <doc/list.h>
#include <doc/string.h>

// Miscellaneous defines
#define		COLON		(char) 0x3a
#define		MAXBUFLEN	MAXPATHLEN+256
#define		NEWLINE		(char) 0x0a
#define		SLASH		(char) 0x2f
#define		SPACE		(char) 0x20

// Link Attributes
#define		SINGLE_CLICK	(LinkAttr) 0x00000001
#define		DOUBLE_CLICK	(LinkAttr) 0x00000002

#define	IsSet(a)		(attrs & (a))

#define psBBox_includespoint(b,x,y)			\
	((x) >= (b)->ll_x && (y) >= (b)->ll_y && 	\
	 (x)<(b)->ur_x && (y)<(b)->ur_y)		\

#define	strneq(s1,s2,n)		(strncmp((s1),(s2),(n))  ==  0)

typedef u_int	LinkAttr;

// Forward class declarations
class PSDOC;

class PSLINK : public LIST {
	private:

	LinkAttr	attrs;
	BBox	       *bbox;
	STRING		cookie;

	STATUS		SetAttrs(char *buf);
	STATUS		SetBBox(char *buf);

	public:

	PSLINK()
	{
		attrs	= DOUBLE_CLICK;
		bbox	= NULL;
		cookie	= NULL_STRING;
	}

	~PSLINK()
	{
		if (bbox)
			delete(bbox);
	}

	LinkAttr	GetAttrs()
	{
		return(attrs);
	}

	BBox	       *GetBBox()
	{
		return(bbox);
	}

	STRING	       &GetCookie()
	{
		return(cookie);
	}

	STATUS		Init(char *strPtr);

	BOOL		IsSingleClick()
	{
		return((IsSet(SINGLE_CLICK)) ? BOOL_TRUE : BOOL_FALSE);
	}

	operator	char *()
	{
		return((char *) cookie);
	}

	void	InsertAtEnd(PSLINK *last)
	{
		this->LIST::InsertAtEnd((LIST *) last);
	}
	
	PSLINK *Next()
	{
		return((PSLINK *)this->LIST::Next());
	}

#ifdef	DEBUG
	friend ostream &operator <<(ostream &ostr, PSLINK &link);
	friend ostream &operator <<(ostream &ostr, PSLINK *link);
#endif	/* DEBUG */
};

#endif /* _PS_LINK_H_ */
