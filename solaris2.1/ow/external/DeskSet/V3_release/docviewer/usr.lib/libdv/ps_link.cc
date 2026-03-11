#ident "@(#)ps_link.cc	1.1 07 May 1991 Copyright 1991 Sun Microsystems, Inc."

#include <doc/ps_link.h>

/*
 * Given a string, parse it, extract the link information and fill out a
 * PSLINK element
 */
STATUS
PSLINK::Init(register char *strPtr)
{
	const char     *link = strPtr;

	DbgFunc("PSLINK::SetLink: entered" << endl);

	if (!strPtr)
		return (STATUS_FAILED);

	// Find the ":" before the version number
	if (!(strPtr = strchr(strPtr, COLON))) {
		return (STATUS_FAILED);
	}

	strPtr++;

	// Find the ":" before the LinkAttrs (used to be LinkId)
	if (!(strPtr = strchr(strPtr, COLON))) {
		return (STATUS_FAILED);
	}

	strPtr++;

	// Get the link attributes (a hexadecimal number)
	SetAttrs(strPtr);

	// Find the ":" before the PostScript Bounding Box
	// Get the bounding box of the link
	if (!(strPtr = strchr(strPtr, COLON)) ||
	    SetBBox(strPtr) != STATUS_OK) {
		attrs = NULL;
		return (STATUS_FAILED);
	}

	++strPtr;

	// Find the ":" before the link cookie
	if (!(strPtr = strchr(strPtr, COLON))) {
		DbgHigh("PSLINK::SetLink: badly formed link \""
			<< link << "\"" << endl);
		attrs = NULL;
		delete(bbox);
		bbox = NULL;
		return (STATUS_FAILED);
	}

	++strPtr;

	cookie = strPtr;

	return (STATUS_OK);
}

STATUS
PSLINK::SetAttrs(register char *buf)
{
	DbgFunc("PSLINK::SetAttrs: entered\n");

	if (sscanf(buf, "%x:", &attrs)  != 1 ||
	    sscanf(buf, " %x:", &attrs) != 1 ||
	    attrs == 0) {
		attrs = DOUBLE_CLICK;
		return(STATUS_FAILED);
	}

	return(STATUS_OK);
}

STATUS
PSLINK::SetBBox(register char *vbuf)
{
	int	ll_x, ll_y, ur_x, ur_y;	// bbox coordinates

	DbgFunc("PSLINK::SetBBox: " << vbuf << endl);

	// Get the vubox into a vubox structure
	if (sscanf(vbuf, ":%d %d %d %d", &ll_x, &ll_y, &ur_x, &ur_y)  !=  4 &&
	    sscanf(vbuf, ": %d %d %d %d", &ll_x, &ll_y, &ur_x, &ur_y)  !=  4) {
		DbgHigh("PSLINK::SetBBox: bad bbox comment" << endl);
		bbox = NULL;
		return(STATUS_FAILED);
	}

	DbgLow("PSLINK::SetBBox:"
	       << " ll_x = " << ll_x
	       << " ll_y = " << ll_y
	       << " ur_x = " << ur_x
	       << " ur_y = " << ur_y
	       << endl);


	// Fill in the PostScript BoundingBox
	if (!bbox) {
		bbox = new(BBox);
	}

	bbox->ll_x = ll_x;
	bbox->ll_y = ll_y;
	bbox->ur_x = ur_x;
	bbox->ur_y = ur_y;

	return(STATUS_OK);
}
#ifdef	DEBUG
ostream &
operator << (ostream &ostr, PSLINK &link)
{
	if (link.bbox) {
		return(ostr
		       << "attrs=" << link.attrs << " "
		       << "bbox="
		       << link.bbox->ll_x << " "
		       << link.bbox->ll_y << " "
		       << link.bbox->ur_x << " "
		       << link.bbox->ur_y << " "
		       << "cookie=\"" << link.cookie << "\"");
	}
	else {
		return(ostr
		       << "attrs=" << link.attrs << " "
		       << "bbox=NULL "
		       << "cookie=\"" << link.cookie << "\"");
	}
}	

ostream &
operator << (ostream &ostr, PSLINK *link)
{
	if (link->bbox) {
		return(ostr
		       << "attrs=" << link->attrs << " "
		       << "bbox="
		       << link->bbox->ll_x << " "
		       << link->bbox->ll_y << " "
		       << link->bbox->ur_x << " "
		       << link->bbox->ur_y << " "
		       << "cookie=\"" << link->cookie << "\"");
	}
	else {
		return(ostr
		       << "attrs=" << link->attrs << " "
		       << "bbox=NULL "
		       << "cookie=\"" << link->cookie << "\"");
	}
}	
#endif	/* DEBUG */
