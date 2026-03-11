#ident "@(#)property.c	24.19 92/01/27 LIBX11DIX SMI"

/*
 *   ----------------------------------------------------------------- 
 *          Copyright (C) 1986,1991  Sun Microsystems, Inc
 *                      All rights reserved. 
 *            Notice of copyright on this source code 
 *            product does not indicate publication. 
 *   
 *                    RESTRICTED RIGHTS LEGEND: 
 *   Use, duplication, or disclosure by the Government is subject 
 *   to restrictions as set forth in subparagraph (c)(1)(ii) of 
 *   the Rights in Technical Data and Computer Software clause at 
 *   DFARS 52.227-7013 and in similar clauses in the FAR and NASA 
 *   FAR Supplement. 
 *   ----------------------------------------------------------------- 
 */


/***********************************************************
Copyright 1987 by Digital Equipment Corporation, Maynard, Massachusetts,
and the Massachusetts Institute of Technology, Cambridge, Massachusetts.

                        All Rights Reserved

Permission to use, copy, modify, and distribute this software and its
documentation for any purpose and without fee is hereby granted,
provided that the above copyright notice appear in all copies and that
both that copyright notice and this permission notice appear in
supporting documentation, and that the names of Digital or MIT not be
used in advertising or publicity pertaining to distribution of the
software without specific, written prior permission.

DIGITAL DISCLAIMS ALL WARRANTIES WITH REGARD TO THIS SOFTWARE, INCLUDING
ALL IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS, IN NO EVENT SHALL
DIGITAL BE LIABLE FOR ANY SPECIAL, INDIRECT OR CONSEQUENTIAL DAMAGES OR
ANY DAMAGES WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS,
WHETHER IN AN ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION,
ARISING OUT OF OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS
SOFTWARE.

******************************************************************/

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>  

#include <X11/X.h>
#define NEED_REPLIES
#define NEED_EVENTS
#include <X11/Xproto.h>
#include <X11server/windowstr.h>
#include <X11server/propertyst.h>
#include <X11server/dixstruct.h>
#include <X11server/input.h>

#include	<palloc/palloc.h>
#include	<X11server/cache.h>

#include	<nucleus/account.h>

extern void (* ReplySwapVector[256]) ();

static struct object Replace;
static struct object Append;
static struct object Prepend;

int
ProcRotateProperties(client)
    ClientPtr   client;
{
    int         i,
                j,
                delta;

    REQUEST(xRotatePropertiesReq);
    REF         cv;
    register Atom *atoms;
    PropertyPtr *props;		/* array of pointer */
    PropertyPtr pProp;
    xEvent      event;

    REQUEST_FIXED_SIZE(xRotatePropertiesReq, stuff->nAtoms << 2);

    cv = LookupWindow(stuff->window, client);
    if (is_ref_zero(cv))
	return (BadWindow);
    if (!stuff->nAtoms)
	return (Success);
    atoms = (Atom *) & stuff[1];
    props = (PropertyPtr *) ALLOCATE_LOCAL(stuff->nAtoms * sizeof(PropertyPtr));
    if (!props)
	return (BadAlloc);
    for (i = 0; i < (int)stuff->nAtoms; i++) {
	if (!ValidAtom(atoms[i])) {
	    DEALLOCATE_LOCAL(props);
	    client->errorValue = atoms[i];
	    return BadAtom;
	}
	for (j = i + 1; j < (int)stuff->nAtoms; j++)
	    if (atoms[j] == atoms[i]) {
		DEALLOCATE_LOCAL(props);
		return BadMatch;
	    }
	pProp = xcs_x(cv) ? xcs_properties(cv) : (PropertyPtr) NULL;
	while (pProp) {
	    if (pProp->propertyName == atoms[i])
		goto found;
	    pProp = pProp->next;
	}
	DEALLOCATE_LOCAL(props);
	return BadMatch;
found:
	props[i] = pProp;
    }
    delta = stuff->nPositions;

    /*
     * If the rotation is a complete 360 degrees, then moving the properties
     * around and generating PropertyNotify events should be skipped.
     */

    if ((stuff->nAtoms != 0) && (abs(delta) % (int)stuff->nAtoms) != 0) {
	while (delta < 0)	/* faster if abs value is small */
	    delta += stuff->nAtoms;
	for (i = 0; i < (int)stuff->nAtoms; i++) {
	    /*
	     * Generate a PropertyNotify event for each property whose value
	     * is changed in the order in which they appear in the request.
	     */

	    event.u.u.type = PropertyNotify;
	    event.u.property.window = xcs_wid(cv);
	    event.u.property.state = PropertyNewValue;
	    event.u.property.atom = props[i]->propertyName;
	    DeliverEvents(cv, &event, 1, NULLREF);

	    props[i]->propertyName = atoms[(i + delta) % (int)stuff->nAtoms];
	}
    }
    DEALLOCATE_LOCAL(props);
    return Success;
}

/*
 * Internal routine used to update the value of a property.
 * This code used to be a part of ProcChangeProperty, but
 * it was broken out so clients internal to the server could
 * create properties.
 *
 * Note: len is the number of quantities of the size specified by
 * format, not the number of bytes.
 *
 * This function is called by:
 *	ProcChangeProperty(), xsetproperty_prim()
 *	and by the svenv and standard colormap stuff in X11.c
 */

#define ERR_RETURN(code) { *error = (code); return 0; }

int
change_property(cv, property, type, format, mode, len, stuff, error)
    REF         cv;
    Atom        property;
    Atom        type;
    char        format;
    char        mode;
    unsigned long len;
    char       *stuff;
    int        *error;
{

    PropertyPtr pProp;
    xEvent      event;
    pointer     data;
    int         sizeInBytes = format / 8;

    /* first see if property is already there  */
    pProp = xcs_properties(cv);

    while (pProp) {
	if (pProp->propertyName == property)
	    break;
	pProp = pProp->next;
    }

    if (!pProp) {
	/* if it is not there simply add to the list */
	if (!xcs_optional(cv) && !MakeWindowOptional(cv))
	    ERR_RETURN(BadAlloc);

	pProp = (PropertyPtr) palloc(NO_POOL, sizeof(PropertyRec));
	if (!pProp)
	    ERR_RETURN(BadAlloc);

	data = (pointer) palloc(NO_POOL, sizeInBytes * len);
	if (!data && len) {
	    pfree(pProp);
	    ERR_RETURN(BadAlloc);
	}
	MA_create(interpreter_family, x_property,
		  sizeof(PropertyRec) + sizeInBytes * len);

	pProp->propertyName = property;
	pProp->type = type;
	pProp->format = format;
	pProp->data = data;

	if (len)
	    xnewscopy((char *) data, stuff, (int) (len * sizeInBytes));
	pProp->size = len;

	pProp->next = xcs_properties(cv);
	xcs_setproperties(cv, pProp);
    } else {

	/*
	 * To append or prepend to a property the request format and type must
	 * match those of the already defined property.  The existing format
	 * and type are irrelevant when using the mode "PropModeReplace" since
	 * they will be written over.
	 */

	if ((format != pProp->format) && (mode != PropModeReplace))
	    ERR_RETURN(BadMatch);

	if ((pProp->type != type) && (mode != PropModeReplace))
	    ERR_RETURN(BadMatch);

	switch (mode) {

	case PropModeReplace:
	    data = (pointer) prealloc(pProp->data, sizeInBytes * len);
	    if (!data && len)
		ERR_RETURN(BadAlloc);
	    MA_adjust(interpreter_family, x_property,
		      (len - pProp->size) * sizeInBytes);
	    pProp->data = data;

	    if (len)
		xnewscopy((char *) data, stuff, (int) (len * sizeInBytes));
	    pProp->size = len;
	    pProp->type = type;
	    pProp->format = format;
	    break;

	case PropModeAppend:
	    if (len == 0)
		break;
	    data = (pointer) prealloc(pProp->data,
				      sizeInBytes * (len + pProp->size));
	    if (!data)
		ERR_RETURN(BadAlloc);

	    MA_adjust(interpreter_family, x_property, len * sizeInBytes);
	    pProp->data = data;
	    xnewscopy(&((char *) data)[pProp->size * sizeInBytes], stuff,
		   (int) (len * sizeInBytes));
	    pProp->size += len;
	    break;

	case PropModePrepend:
	    if (len == 0)
		break;
	    data = (pointer) palloc(NO_POOL,
				    sizeInBytes * (len + pProp->size));
	    if (!data)
		ERR_RETURN(BadAlloc);

	    xnewscopy(&((char *) data)[len * sizeInBytes],
		   (char *) pProp->data, (int) (pProp->size * sizeInBytes));
	    xnewscopy((char *) data, stuff, (int) (len * sizeInBytes));

	    pfree(pProp->data);
	    MA_adjust(interpreter_family, x_property, len * sizeInBytes);
	    pProp->data = data;
	    pProp->size += len;
	}
    }

    event.u.u.type = PropertyNotify;
    event.u.property.window = xcs_wid(cv);
    event.u.property.state = PropertyNewValue;
    event.u.property.atom = pProp->propertyName;

    DeliverEvents(cv, &event, 1, NULLREF);

    return 1;
}


int
ProcChangeProperty(client)
    ClientPtr   client;
{
    REF         cv;
    char        format,
                mode;
    unsigned long len;
    int         sizeInBytes;
    int         error;
    unsigned long dataSizeInBytes; 

    REQUEST(xChangePropertyReq);

    REQUEST_AT_LEAST_SIZE(xChangePropertyReq);

    format = stuff->format;
    mode = stuff->mode;
    if ((mode != PropModeReplace) && (mode != PropModeAppend) &&
	    (mode != PropModePrepend)) {
	client->errorValue = mode;
	return BadValue;
    }
    if ((format != 8) && (format != 16) && (format != 32)) {
	client->errorValue = format;
	return BadValue;
    }
    len = stuff->nUnits;
    sizeInBytes = format / 8;
    /* sanity check to make sure that nUnits has a legal value */
    dataSizeInBytes = (stuff->length*4) - sz_xChangePropertyReq;
    if (len > dataSizeInBytes / sizeInBytes) {
	client->errorValue = len;
	return BadValue;
    }
    REQUEST_FIXED_SIZE(xChangePropertyReq, len * sizeInBytes);

    cv = LookupWindow(stuff->window, client);
    if (is_ref_zero(cv))
	return (BadWindow);
    /* noop on NeWS windows */
    if (!xcs_x(cv))
	return (client->noClientException);
    if (!ValidAtom(stuff->property)) {
	client->errorValue = stuff->property;
	return (BadAtom);
    }
    if (!ValidAtom(stuff->type)) {
	client->errorValue = stuff->type;
	return (BadAtom);
    }
    if (change_property(cv, stuff->property, stuff->type, format,
			mode, len, (char *) &stuff[1], &error))
	return (client->noClientException);
    else
	return (error);
}


int
DeleteProperty(cv, propName)
    REF         cv;
    Atom        propName;
{
    PropertyPtr pProp,
                prevProp;
    xEvent      event;

    if (!xcs_x(cv) || !(pProp = xcs_properties(cv)))
	return Success;
    prevProp = (PropertyPtr) NULL;
    while (pProp) {
	if (pProp->propertyName == propName)
	    break;
	prevProp = pProp;
	pProp = pProp->next;
    }
    if (pProp) {
	if (prevProp == (PropertyPtr) NULL) {	/* takes care of head */
	    xcs_setproperties(cv, pProp->next);
	    if (!pProp->next)
		CheckWindowOptionalNeed(cv);
	} else {
	    prevProp->next = pProp->next;
	}
	pfree(pProp->data);

	event.u.u.type = PropertyNotify;
	event.u.property.window = xcs_wid(cv);
	event.u.property.state = PropertyDelete;
	event.u.property.atom = pProp->propertyName;
	DeliverEvents(cv, &event, 1, NULLREF);
	MA_destroy(interpreter_family, x_property,
		   sizeof(PropertyRec) + pProp->size * (pProp->format / 8));
	pfree(pProp);
    }
    return Success;
}


void
DeleteAllWindowProperties(cv)
    REF         cv;
{
    PropertyPtr pProp,
                pNextProp;
    xEvent      event;

    pProp = xcs_properties(cv);
    while (pProp) {
	event.u.u.type = PropertyNotify;
	event.u.property.window = xcs_wid(cv);
	event.u.property.state = PropertyDelete;
	event.u.property.atom = pProp->propertyName;
	DeliverEvents(cv, &event, 1, NULLREF);
	pNextProp = pProp->next;
	MA_destroy(interpreter_family, x_property,
		   sizeof(PropertyRec) + pProp->size * (pProp->format / 8));
	pfree(pProp->data);
	pfree(pProp);
	pProp = pNextProp;
    }
    xcs_setproperties(cv, NULL);
    CheckWindowOptionalNeed(cv);
}


/*****************
 * GetProperty
 *    If type Any is specified, returns the property from the specified
 *    window regardless of its type.  If a type is specified, returns the
 *    property only if its type equals the specified type.
 *    If delete is True and a property is returned, the property is also
 *    deleted from the window and a PropertyNotify event is generated on the
 *    window.
 *****************/

int
ProcGetProperty(client)
    ClientPtr   client;
{
    PropertyPtr pProp,
                prevProp;
    unsigned long n,
                len,
                ind;
    REF         cv;
    xGetPropertyReply *reply;
    xGetPropertyReq stuff1;    /* to prevent Reply overwriting request data */
    REQUEST(xGetPropertyReq);

    REQUEST_SIZE_MATCH(xGetPropertyReq);

    /*
     * This is here for shared memory transport mechanism
    /* to prevent Reply overwriting request data
     */
    xnewscopy((char *)&stuff1, (char *)stuff, sizeof(xGetPropertyReq));

    cv = LookupWindow(stuff1.window, client);
    if (is_ref_zero(cv))
	return BadWindow;
    if (!ValidAtom(stuff1.property)) {
	client->errorValue = stuff1.property;
	return (BadAtom);
    }
    if ((stuff1.delete != xTrue) && (stuff1.delete != xFalse)) {
	client->errorValue = stuff1.delete;
	return (BadValue);
    }
    if ((stuff1.type == AnyPropertyType) || ValidAtom(stuff1.type)) {
	pProp = xcs_x(cv) ? xcs_properties(cv) : (PropertyPtr) NULL;
	prevProp = (PropertyPtr) NULL;
	while (pProp) {
	    if (pProp->propertyName == stuff1.property)
		break;
	    prevProp = pProp;
	    pProp = pProp->next;
	}
	if (pProp) {
	    pointer data;

	    /*
	     * If the request type and actual type don't match. Return the
	     * property information, but not the data.
	     */

	    if ((stuff1.type != pProp->type) &&
		    (stuff1.type != AnyPropertyType)) {
		GetReply(GetProperty, reply);
		reply->type = X_Reply;
		reply->sequenceNumber = client->sequence;
		reply->bytesAfter = pProp->size;
		reply->format = pProp->format;
		reply->length = 0;
		reply->nItems = 0;
		reply->propertyType = pProp->type;
		SwapReply(GetProperty, reply);
		return (client->noClientException);
	    }
	    /*
	     * Return type, format, value to client
	     */
	    /* n == size (in bytes) of property */
	    n = (pProp->format / 8) * pProp->size;
	    ind = stuff1.longOffset << 2;

	    /*
	     * If longOffset is invalid such that it causes "len" to be
	     * negative, it's a value error.
	     */

	    if (n < ind) {
		client->errorValue = stuff1.longOffset;
		return BadValue;
	    }
	    len = min(n - ind, 4 * stuff1.longLength);

	    /*
	     * Check to see if we are going to delete the property.  If
	     * so, send a PropertyNotify event.
	     */
	    if (stuff1.delete && (n - (ind + len) == 0)) {
		xEvent      event;

		event.u.u.type = PropertyNotify;
		event.u.property.window = xcs_wid(cv);
		event.u.property.state = PropertyDelete;
		event.u.property.atom = pProp->propertyName;
		DeliverEvents(cv, &event, 1, NULLREF);
		reply = (xGetPropertyReply *)
			ALLOCATE_LOCAL(SIZEOF(xGetPropertyReply) + len);
		data = (pointer) reply + SIZEOF(xGetPropertyReply);
	    } else {
		GetReplyWithData(GetProperty, reply, len, data);
	    }

	    reply->type = X_Reply;
	    reply->sequenceNumber = client->sequence;
	    reply->bytesAfter = n - (ind + len);
	    reply->format = pProp->format;
	    reply->length = (len + 3) / 4;
	    reply->nItems = len / (pProp->format / 8);
	    reply->propertyType = pProp->type;
	    SwapReply(GetProperty, reply);
	    xnewscopy(data, pProp->data + ind, len);
	    if (len && client->swapped) {
		switch (reply->format) {
		case 32:
		    Swap32(client, len, data);
		    break;
		case 16:
		    Swap16(client, len, data);
		    break;
		}
	    }

	    /*
	     * Now actually delete the property memory if so requested
	     * Also write out the reply (different type of write depending
	     * on whether or not delete was selected).
	     */
	    if (stuff1.delete && (n - (ind + len) == 0)) {
		WriteReplyToClientViaEvent(client,
			SIZEOF(xGetPropertyReply) + len, reply);
		DEALLOCATE_LOCAL(reply);
		if (prevProp == (PropertyPtr) NULL) {	/* takes care of head */
		    xcs_setproperties(cv, pProp->next);
		    if (!pProp->next)
			CheckWindowOptionalNeed(cv);
		} else
		    prevProp->next = pProp->next;
		MA_destroy(interpreter_family, x_property,
		   sizeof(PropertyRec) + pProp->size * (pProp->format / 8));
		pfree(pProp->data);
		pfree(pProp);
	    }
	} else {
	    GetReply(GetProperty, reply);
	    reply->type = X_Reply;
	    reply->sequenceNumber = client->sequence;
	    reply->nItems = 0;
	    reply->length = 0;
	    reply->bytesAfter = 0;
	    reply->propertyType = None;
	    reply->format = 0;
	    SwapReply(GetProperty, reply);
	}
	return (client->noClientException);

    } else {
	client->errorValue = stuff1.type;
	return (BadAtom);
    }
}


int
ProcListProperties(client)
    ClientPtr   client;
{
    pointer     data;
    Atom       *pAtoms,
               *temppAtoms;
    xListPropertiesReply *xlpr;
    int         numProps = 0;
    REF         cv;
    PropertyPtr pProp;

    REQUEST(xResourceReq);

    REQUEST_SIZE_MATCH(xResourceReq);
    cv = LookupWindow(stuff->id, client);
    if (is_ref_zero(cv))
	return (BadWindow);

    pProp = xcs_x(cv) ? xcs_properties(cv) : (PropertyPtr) NULL;
    while (pProp) {
	pProp = pProp->next;
	numProps++;
    }

    GetReplyWithData(ListProperties, xlpr, numProps * sizeof(Atom), data);
    pAtoms = (Atom *) data;

    xlpr->type = X_Reply;
    xlpr->nProperties = numProps;
    xlpr->length = (numProps * sizeof(Atom)) / 4;
    xlpr->sequenceNumber = client->sequence;
    pProp = xcs_x(cv) ? xcs_properties(cv) : (PropertyPtr) NULL;
    temppAtoms = pAtoms;
    while (pProp) {
	*temppAtoms++ = pProp->propertyName;
	pProp = pProp->next;
    }
    if (numProps && client->swapped) {
	Swap32(client, numProps * sizeof(Atom), pAtoms);
    }
    SwapReply(ListProperties, xlpr);
    return (client->noClientException);
}

/*
 * get_property - given cv, property, long_offset, long_length, and type
 *                return actual_type, actual_format, nitems, bytes_after
 *                and a pointer to the property data
 *
 * This function was constructed so that get_property could be called from
 * within the server (e.g., from NeWS C code).
 * It is not being called from ProcGetProperty since, to support the delete
 * option, the window property list would need to be searched twice.
 */

get_property(cv, property, long_offset, long_length, type,
	     actual_type, actual_format, nitems, bytes_after, data)
    REF           cv;
    Atom          property;
    unsigned long long_offset;
    unsigned long long_length;
    Atom          type;
    Atom          *actual_type;
    char          *actual_format;
    unsigned long *nitems;
    unsigned long *bytes_after;
    unsigned char **data;
{
    PropertyPtr   pProp;
    PropertyPtr   prevProp;
    unsigned long propbytes;
    unsigned long offsetbytes;
    unsigned long lengthbytes;

    *data = NULL;

    if (is_ref_zero(cv))
	return BadWindow;
    if (! ValidAtom(property))
	return BadAtom;
    if ((type != AnyPropertyType) && ! ValidAtom(type))
	return BadAtom;

    pProp = xcs_x(cv) ? xcs_properties(cv) : (PropertyPtr) NULL;
    prevProp = (PropertyPtr) NULL;

    while (pProp) {
	if (pProp->propertyName == property)
	    break;
	prevProp = pProp;
	pProp = pProp->next;
    }

    /*
     * If the property doesn't exist on this window...
     */
    if (! pProp) {
	*actual_type = None;
	*actual_format = 0;
	*nitems = 0;
	*bytes_after = 0;
	return Success;
    }

    /*
     * If the request type and actual type don't match. Return the
     * property information, but not the data.
     */

    if ((type != pProp->type) && (type != AnyPropertyType)) {
	*actual_type = pProp->type;
	*actual_format = pProp->format;
	*nitems = 0;
	*bytes_after = (pProp->format / 8) * pProp->size;
	return (Success);
    }

    /*
     * Convert to bytes...
     */
    propbytes = (pProp->format / 8) * pProp->size;
    offsetbytes = long_offset << 2;

    /*
     * if offsetbytes comes after the end of the property,
     * it's a value error.
     */

    if (propbytes < offsetbytes)
	return BadValue;

    /*
     * If the requested length is longer than the remaining length,
     * just truncate to the remaining length.
     */
    lengthbytes = min(propbytes - offsetbytes, long_length << 2);

    *data          = pProp->data + offsetbytes;
    *actual_type   = pProp->type;
    *actual_format = pProp->format;
    *nitems        = lengthbytes / (pProp->format / 8);
    *bytes_after   = propbytes - (offsetbytes + lengthbytes);

    return Success;
}


/*
 * Utility proc used to convert strings, names and integers into Atoms
 */
static enum error_type
ObjectToAtom(name, atom)
    struct object *name;
    Atom *atom;
{
    Atom a;

    if (name->type == integer_type) {
	a = name->value.integer;
    } else if (name->type == name_type) {
	struct name_data *kwd;
	kwd = (struct name_data *) entity_addr(*name);
	a = MakeAtom(kwd->name, kwd->namelen, TRUE);
    } else if (is_string_type(name->type) && is_readable(name)) {
	a = MakeAtom(
		(char *) (corpus_of(*name)->corpus.string.chars +
			name->value.substring.start),
		(int) name->value.substring.length,
		TRUE);
    } else {
	return typecheck_error_code;
    }

    if (a == None) {
	return rangecheck_error_code;
    }

    *atom = a;
    return no_error_code;
}


static int
xlistproperties_prim(ee)
    struct execution_environment *ee;
{
    struct object *optop;
    int len;
    PropertyPtr pProp;
    REF cv;
    struct corpus *arr;
    struct object *obj;
    char *name;

    /* canvas array => array */

    check_ostackunderflow(2);
    optop = ee->ostack_ptr - 1;

    if (optop[-1].type != xn_canvas_type) {
	declare_error(typecheck);
    }
    if (!is_array_type(optop[0].type)) {
	declare_error(typecheck);
    }
    if (!is_writeable(optop)) {
	declare_error(invalidaccess);
    }

    cv = getref(optop - 1);
    pProp = xcs_x(cv) ? xcs_properties(cv) : (PropertyPtr) NULL;
    arr = corpus_of(optop[0]);
    obj = arr->corpus.array.objects + optop[0].value.subarray.start;
    len = optop[0].value.subarray.length;
    /*
     * It is somewhat suboptimal to be putting these strings into
     * the name hash table, but they really should be names and
     * not strings (this is to be consistent with the atom interface).
     */
    while (pProp && len) {
	/* lookup the name string */
	name = (char *) NameForAtom(pProp->propertyName);
	assert(name);
	/* decref the old object that we are clobbering */
	object_decref(obj);
	*obj = new_name_from_str(name);
	object_incref(obj);
	obj++; len--;
	pProp = pProp->next;
    }
    /* only return the interval of the array that contains interesting data */
    optop[0].value.subarray.length -= len;

    object_decref(optop - 1);
    optop[-1] = optop[0];
    adj_ostack(-1);
    JUMP_OLD;
}


static int
xchangeproperty_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *optop = ee->ostack_ptr;
    REF         cvref;
    Atom        propName;
    Atom        type;
    register unsigned char *str_data;
    register int len;		/* In NeWS the len is in Bytes */
    register int format;
    int         sizeInBytes;
    int         error;
    int		mode;
    enum error_type err;

    /* cv atom data type format mode => - */

    check_ostackunderflow(6);

    if (optop[-2].type != integer_type ||
	    !is_string_type(optop[-4].type) ||
	    optop[-6].type != xn_canvas_type ||
	    optop[-1].type != name_type) {
	declare_error(typecheck);
    }

    if (equal_object(optop - 1, &Replace))
	mode = PropModeReplace;
    else if (equal_object(optop - 1, &Append))
	mode = PropModeAppend;
    else if (equal_object(optop - 1, &Prepend))
	mode = PropModePrepend;
    else {
	declare_error(rangecheck);
    }
	
    err = ObjectToAtom(optop - 5, &propName);
    if (err != no_error_code) {
	handle_error(ee, err);
	JUMP_NEW;
    }
    if (!ValidAtom(propName)) {
	declare_error(rangecheck);
    }

    err = ObjectToAtom(optop - 3, &type);
    if (err != no_error_code) {
	handle_error(ee, err);
	JUMP_NEW;
    }
    if (!ValidAtom(type)) {
	declare_error(rangecheck);
    }

    /* make sure cv is an X11 canvas. */
    cvref = getref(optop - 6);
    if (!xcs_x(cvref)) {
	declare_error(invalidaccess);
    }

    /* get a pointer to the string value */

    str_data = corpus_of(optop[-4])->corpus.string.chars +
	optop[-4].value.substring.start;
    len = optop[-4].value.substring.length;

    format = optop[-2].value.integer;
    if ((format != 8) && (format != 16) && (format != 32)) {
	declare_error(rangecheck);
    }
    sizeInBytes = format / 8;	/* format is in bits */

    len = len / sizeInBytes;

    if (change_property(cvref, propName, type, format,
			mode, len, str_data, &error)) {
	object_decref(optop - 6);	/* cv */
	object_decref(optop - 5);	/* atom */
	object_decref(optop - 4);	/* data */
	object_decref(optop - 3);	/* type */
	adj_ostack(-6);
	JUMP_OLD;
    } else
	declare_error(VMerror);
}


static int
xgetproperty_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *optop = ee->ostack_ptr;
    REF         cvref;
    Atom        propName;
    register int start;
    struct corpus *str;
    register int str_start;
    register int str_length;
    PropertyPtr pProp;
    int         leftover;
    int         bytes;
    enum error_type err;

    /* cv atom start string => data type format remaining true */
    /* cv atom start string => false */

    check_ostackunderflow(4);

    if (!is_string_type(optop[-1].type)
	    || optop[-2].type != integer_type
	    || optop[-4].type != xn_canvas_type) {
	declare_error(typecheck);
    }

    err = ObjectToAtom(optop - 3, &propName);
    if (err != no_error_code) {
	handle_error(ee, err);
	JUMP_NEW;
    }
    if (!ValidAtom(propName)) {
	declare_error(rangecheck);
    }

    /* get cv, it'll be ok if it isn't an X canvas, we just return NULL */

    cvref = getref(optop - 4);

    start = optop[-2].value.integer;

    /* get a pointer to the string value */

    str = corpus_of(optop[-1]);
    str_start = optop[-1].value.substring.start;
    str_length = optop[-1].value.substring.length;

    /* Find the property */

    pProp = xcs_x(cvref) ? xcs_properties(cvref) : (PropertyPtr) NULL;
    while (pProp != NULL) {
	if (pProp->propertyName == propName)
	    break;
	pProp = pProp->next;
    }

    if (pProp != NULL) {
	register int sizeInBytes;
	register int len;

	check_ostackoverflow(1);
	optop = ee->ostack_ptr;

	sizeInBytes = pProp->format / 8;
	len = sizeInBytes * pProp->size;

	/* be sure we don't try to get past the end of the data */
	if (start < 0 || start > len) {
	    declare_error(rangecheck);
	}
	bytes = min(str_length, (len - start));
	xnewscopy((char *) (str->corpus.string.chars + str_start),
	       (char *) (pProp->data + start),
	       bytes);

	leftover = len - (start + bytes);
	assert(leftover >= 0);

	object_decref(optop - 4);
	object_decref(optop - 3);

	optop[-4] = optop[-1];
	optop[-4].value.substring.length = bytes;

	set_integer_object(optop - 3, pProp->type);
	set_integer_object(optop - 2, pProp->format);
	set_integer_object(optop - 1, leftover);
	set_boolean_object(optop, TRUE);
	adj_ostack(1);
    } else {
	object_decref(optop - 4);
	object_decref(optop - 3);
	object_decref(optop - 1);
	set_boolean_object(optop - 4, FALSE);
	adj_ostack(-3);
    }

    JUMP_OLD;
}



static int
xdeleteproperty_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *optop = ee->ostack_ptr;
    REF         cvref;
    PropertyPtr pProp,
                prevProp;
    Atom        propName;
    xEvent      event;
    enum error_type err;

    /* cv atom => - */
    /* cv name => - */
    /* cv string => - */

    check_ostackunderflow(2);

    if (optop[-2].type != xn_canvas_type) {
	declare_error(typecheck);
    }

    err = ObjectToAtom(optop - 1, &propName);
    if (err != no_error_code) {
	handle_error(ee, err);
	JUMP_NEW;
    }
    if (!ValidAtom(propName)) {
	declare_error(rangecheck);
    }

    cvref = getref(optop - 2);
    pProp = xcs_x(cvref) ? xcs_properties(cvref) : (PropertyPtr) NULL;
    if (!pProp)
	goto drop_out;
    prevProp = (PropertyPtr) NULL;
    while (pProp) {
	if (pProp->propertyName == propName)
	    break;
	prevProp = pProp;
	pProp = pProp->next;
    }
    if (pProp) {
	if (prevProp == (PropertyPtr) NULL) {
	    xcs_setproperties(cvref, pProp->next);
	    if (!pProp->next)
		CheckWindowOptionalNeed(cvref);
	} else {
	    prevProp->next = pProp->next;
	}
	pfree(pProp->data);

	/* send out the event */
	event.u.u.type = PropertyNotify;
	event.u.property.window = xcs_wid(cvref);
	event.u.property.state = PropertyDelete;
	event.u.property.atom = propName;
	DeliverEvents(cvref, &event, 1, NULLREF);
	MA_destroy(interpreter_family, x_property,
		   sizeof(PropertyRec) + pProp->size * (pProp->format / 8));
	pfree(pProp);
    }
drop_out:

    object_decref(optop - 2);
    object_decref(optop - 1);
    adj_ostack(-2);
    JUMP_OLD;
}


enum error_type
getPropFromArgs(name, cv, retProp)
    struct object *cv;
    struct object *name;
    PropertyPtr *retProp;
{
    Atom propName;
    REF cvref;
    PropertyPtr pProp;
    enum error_type err;

    err = ObjectToAtom(name, &propName);
    if (err != no_error_code)
	return err;

    if (cv->type != xn_canvas_type) {
	return typecheck_error_code;
    }
    cvref = getref(cv);

    pProp = NULL;
    if (ValidAtom(propName)) {
	pProp = xcs_x(cvref) ? xcs_properties(cvref) : (PropertyPtr) NULL;
	while (pProp) {
	    if (pProp->propertyName == propName)
		break;
	    pProp = pProp->next;
	}
    }

    *retProp = pProp;
    return no_error_code;
}


static int
xcheckproperty_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *optop = ee->ostack_ptr;
    PropertyPtr pProp;
    enum error_type err;

    /* cv atom => bool */
    /* cv name => bool */
    /* cv string => bool */

    check_ostackunderflow(2);

    err = getPropFromArgs(optop - 1, optop - 2, &pProp);
    if (err != no_error_code) {
	handle_error(ee, err);
	JUMP_NEW;
    }

    object_decref(optop - 1);
    object_decref(optop - 2);
    set_boolean_object(optop - 2, pProp != NULL);
    adj_ostack(-1);
    JUMP_OLD;
}


static int
xlengthofproperty_prim(ee)
    struct execution_environment *ee;
{
    struct object *optop = ee->ostack_ptr;
    PropertyPtr pProp;
    enum error_type err;

    /* cv atom => integer */
    /* cv name => integer */
    /* cv string => integer */

    err = getPropFromArgs(optop - 1, optop - 2, &pProp);
    if (err != no_error_code) {
	handle_error(ee, err);
	JUMP_NEW;
    }

    object_decref(optop - 1);
    object_decref(optop - 2);
    if (pProp)
	set_integer_object(optop - 2, pProp->size * (pProp->format / 8));
    else
	set_integer_object(optop - 2, 0);
    adj_ostack(-1);
    JUMP_OLD;
}


static int
xcountproperties_prim(ee)
    struct execution_environment *ee;
{
    PropertyPtr pProp;
    int numProps;
    struct object *optop;
    REF cv;

    /* canvas => integer */

    check_ostackunderflow(1);
    optop = ee->ostack_ptr - 1;

    if (optop->type != xn_canvas_type) {
	declare_error(typecheck);
    }

    cv = getref(optop);
    pProp = xcs_x(cv) ? xcs_properties(cv) : (PropertyPtr) NULL;
    numProps = 0;
    while (pProp) {
	pProp = pProp->next;
	numProps++;
    }
    object_decref(optop);
    set_integer_object(optop, numProps);
    JUMP_OLD;
}



void
InitProperties()
{
    Replace = new_name_from_str("Replace");
    Append  = new_name_from_str("Append");
    Prepend = new_name_from_str("Prepend");
    define_X_operator("xchangeproperty", xchangeproperty_prim);
    define_X_operator("xgetproperty", xgetproperty_prim);
    define_X_operator("xdeleteproperty", xdeleteproperty_prim);
    define_X_operator("xcheckproperty", xcheckproperty_prim);
    define_X_operator("xcountproperties", xcountproperties_prim);
    define_X_operator("xlistproperties", xlistproperties_prim);
    define_X_operator("xlengthofproperty", xlengthofproperty_prim);
}
