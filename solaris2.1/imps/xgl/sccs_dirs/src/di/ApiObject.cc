/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)ApiObject.cc	1.10	92/10/23 SMI"

#include "xgli/ApiObject.h"


//
// Constructors
//

XglApiObject::XglApiObject() : applicationData(NULL)
{
    TRACE("XglApiObject::XglApiObject");

    // objType = DEFAULT??? ;
}


//
// Set and Get functions corresponding to Attributes
//


// They are all inline so far ...
