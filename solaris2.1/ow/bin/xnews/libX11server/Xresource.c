#ident "@(#)Xresource.c	24.11 91/07/26 LIBX11SERVER SMI"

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


/************************************************************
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

********************************************************/

/* $XConsortium: resource.c,v 1.79 89/10/08 15:16:32 rws Exp $ */

/*	Routines to manage various kinds of resources:
 *
 *	CreateNewResourceType, CreateNewResourceClass, InitClientResources,
 *	FakeClientID, AddResource, FreeResource, FreeClientResources,
 *	FreeAllResources, LookupIDByType, LookupIDByClass
 */

/* 
 *      a resource is a 32 bit quantity.  the upper 12 bits are client id.  
 *      client provides a 19 bit resource id. this is "hashed" by me by
 *      taking the 10 lower bits and xor'ing with the mid 10 bits.
 *
 *      It is sometimes necessary for the server to create an ID that looks
 *      like it belongs to a client.  This ID, however,  must not be one
 *      the client actually can create, or we have the potential for conflict.
 *      The 20th bit of the ID is resevered for the server's use for this
 *      purpose.  By setting CLIENT_ID(id) to the client, the SERVER_BIT to
 *      1, and an otherwise unused ID in the low 19 bits, we can create a
 *      resource "owned" by the client.
 *      
 *      The following IDs are currently reserved for siccing on the client:
 *      1 - allocated color to be freed when the client dies
 *
 *	For X11/NeWS, all resource types that are reference counted
 *	are added through the AddREFResource() interface and looked up
 *	with REFLookupIdByType() and REFLookupIDByClass(). These types
 *	must be of class RC_ENTITY so they can be handled correctly.
 *	Internally, we store the REF as the opaque "pointer" type.
 */

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>

#include <X11/X.h>
#include <X11server/misc.h>
#include <X11server/os.h>
#include <X11server/resource.h>
#include <X11server/dixstruct.h> 
#include <X11server/opaque.h>

#include <X11server/cache.h>
#include <nucleus/account.h>

extern void HandleSaveSet();
extern void FlushClientCaches();
static void RebuildTable();

#define INITBUCKETS 64
#define INITHASHSIZE 6
#define MAXHASHSIZE 11

typedef struct _Resource {
    struct _Resource	*next;
    XID			id;
    RESTYPE		type;
    pointer		value;
} ResourceRec, *ResourcePtr;
#define NullResource ((ResourcePtr)NULL)

typedef struct _ClientResource {
    ResourcePtr *resources;
    int		elements;
    int		buckets;
    int		hashsize;	/* log(2)(buckets) */
    XID		fakeID;
    XID		expectID;
    int         (* hash)();     /* Pointer to hash func to use */
} ClientResourceRec;

static RESTYPE lastResourceType;
static RESTYPE lastResourceClass;
static RESTYPE TypeMask;

/*
 * This table is used to determine which NeWS object types
 * can be given X resource ids and also whether an XID
 * can be used to gain a reference to the equivalent NeWS object.
 * For the moment, only canvases are supported. Other types
 * might be added in the future. More details in initialize_xresource();
 */
RESTYPE object_rtype_table[maximum_type];

typedef int (*DeleteType)();

static DeleteType *DeleteFuncs = (DeleteType *)NULL;

static int
Hash6(id)
    register unsigned id;
{
    return ((int)(0x03F & (id ^ (id>>6) ^ (id>>12))));
}

static int
Hash7(id)
    register unsigned id;
{
    return ((int)(0x07F & (id ^ (id>>7) ^ (id>>13))));
}

static int
Hash8(id)
    register unsigned id;
{
    return ((int)(0x0FF & (id ^ (id>>8) ^ (id>>16))));
}

Hash9(id)
    register unsigned id;
{
    return ((int)(0x1FF & (id ^ (id>>9))));
}

static int
Hash10(id)
    register unsigned id;
{
    return ((int)(0x3FF & (id ^ (id>>10))));
}

static int
Hash11(id)
    register unsigned id;
{
    return ((int)(0x7FF & (id ^ (id>>11))));
}

#define Hash(client, cid)\
    clientTable[client].hash (cid & RESOURCE_ID_MASK)

RESTYPE
CreateNewResourceType(deleteFunc)
    DeleteType deleteFunc;
{
    RESTYPE next = lastResourceType + 1;
    DeleteType *funcs;

    if (next & lastResourceClass)
	return 0;
    funcs = (DeleteType *)xrealloc(DeleteFuncs,
				   (next + 1) * sizeof(DeleteType));
    if (!funcs)
	return 0;
    lastResourceType = next;
    DeleteFuncs = funcs;
    DeleteFuncs[next] = deleteFunc;
    return next;
}

RESTYPE
CreateNewResourceClass()
{
    RESTYPE next = lastResourceClass >> 1;

    if (next & lastResourceType)
	return 0;
    lastResourceClass = next;
    TypeMask = next - 1;
    return next;
}

ClientResourceRec clientTable[MAXCLIENTS];

/*****************
 * InitClientResources
 *    When a new client is created, call this to allocate space
 *    in resource table
 *****************/

Bool
InitClientResources(client)
    ClientPtr client;
{
    register int i, j;
 
    if (client == serverClient)
    {
	extern int DeleteWindow();
	extern int FreeColormap();
	extern int FreeClientPixels();
	extern int OtherClientGone();
	extern int NullREFDeleteFunc();

	TypeMask = RC_LASTPREDEF - 1;
	lastResourceType = RT_LASTPREDEF & TypeMask;
	lastResourceClass = RC_LASTPREDEF;
	if (DeleteFuncs)
	    xfree(DeleteFuncs);
	DeleteFuncs = (DeleteType *)xalloc((lastResourceType + 1) *
					   sizeof(DeleteType));
	if (!DeleteFuncs)
	    return FALSE;
	DeleteFuncs[RT_WINDOW & TypeMask] = DeleteWindow;
	DeleteFuncs[RT_PIXMAP & TypeMask] = NullREFDeleteFunc;
	DeleteFuncs[RT_GC & TypeMask] = NullREFDeleteFunc;
	DeleteFuncs[RT_FONT & TypeMask] = NullREFDeleteFunc;
	DeleteFuncs[RT_CURSOR & TypeMask] = NullREFDeleteFunc;
	DeleteFuncs[RT_COLORMAP & TypeMask] = FreeColormap;
	DeleteFuncs[RT_CMAPENTRY & TypeMask] = FreeClientPixels;
	DeleteFuncs[RT_OTHERCLIENT & TypeMask] = OtherClientGone;
    }
    clientTable[i = client->index].resources =
	(ResourcePtr *)xalloc(INITBUCKETS*sizeof(ResourcePtr));
    if (!clientTable[i].resources)
	return FALSE;
    clientTable[i].buckets = INITBUCKETS;
    clientTable[i].elements = 0;
    clientTable[i].hashsize = INITHASHSIZE;
    clientTable[i].fakeID = 100;
    clientTable[i].expectID = client->clientAsMask;
    clientTable[i].hash = Hash6;
    for (j=0; j<INITBUCKETS; j++) 
    {
        clientTable[i].resources[j] = NullResource;
    }
    return TRUE;
}

/*
 * This is used by the X listener to allocate and initialize
 * an server X ClientRec for the new client.
 */
static int
xinitclientresources_prim(ee)
    register struct execution_environment *ee;
{
    ClientPtr client, NewClient();
    unsigned long index;

    /* - => xcid */

    check_ostackoverflow(1);

    if ((index = NextAvailableClient()) < 0) {
        declare_error(limitcheck);
    }
    if ((client = NewClient(ee->private_pool, index)) == NULL) {
	declare_error(VMerror);
    }

    if (!InitClientResources(client)) {
	pfree(client);
	declare_error(VMerror);
    }

    ee->xcid = index;
    assign_ref(client->input_agent, ee);

    /* return uniq client index */

    set_integer_object(ee->ostack_ptr, index);

    adj_ostack(1);
    JUMP_OLD;
}


XID
FakeClientID(client)
    int client;
{
	return (
	    (client<<CLIENTOFFSET) + (SERVER_BIT) +
	    ((clientTable[client].fakeID++) & RESOURCE_ID_MASK));
}


Bool
AddResource(id, type, value)
    XID id;
    RESTYPE type;
    pointer value;
{
    int client;
    register ClientResourceRec *rrec;
    register ResourcePtr res, *head;
    	
    client = CLIENT_ID(id);
    rrec = &clientTable[client];
    if (!rrec->buckets)
    {
	osi_server_message(MESSAGE_ERROR, "AddResource(%x, %x, %x), client=%d",
		id, type, value, client);
        osi_server_shutdown(SHUTDOWN_ABORT, "client not in use", "Xresource.c:AddResource()");
    }
    if ((rrec->elements >= 4*rrec->buckets) &&
	(rrec->hashsize < MAXHASHSIZE))
	RebuildTable(client);
    head = &rrec->resources[Hash(client, id)];
    res = (ResourcePtr)xalloc(sizeof(ResourceRec));
    if (!res)
    {
	if (type & RC_ENTITY) {
	    REF tmp;

	    refword(&tmp) = (long)value;
	    (*DeleteFuncs[type & TypeMask])(tmp, id);
	    decref(tmp);
	} else
	    (*DeleteFuncs[type & TypeMask])(value, id);
	return FALSE;
    }
    res->next = *head;
    res->id = id;
    res->type = type;
    res->value = value;
    *head = res;
    rrec->elements++;
    if (!(id & SERVER_BIT) && (id >= rrec->expectID))
	rrec->expectID = id + 1;
    return TRUE;
}

Bool
AddREFResource(id, type, value)
    XID id;
    RESTYPE type;
    REF value;
{
    assert(type & RC_ENTITY);
    return AddResource(id, type, (pointer)refword(&value));
}

/*
 * Adds "value" as XID "id". The resource type is derived
 * from the NeWS object type of "value".
 */
static int
xaddresource_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *id;
    register struct object *value;
    RESTYPE rtype;
    REF ref;
    Bool ret;
    int client;

    /* id value => bool */

    check_ostackunderflow(2);

    id = &ee->ostack_ptr[-2];
    value = &ee->ostack_ptr[-1];

    if (id->type != integer_type) {
        declare_error(typecheck);
    }

    /*
     * Do a reality check on the XID.
     */
    client = CLIENT_ID(id->value.integer);
    if (client < 0 || client >= MAXCLIENTS || !clientTable[client].buckets) {
        declare_error(rangecheck);
    }

    /*
     * Make sure that this NeWS type is allowed in the
     * resource database. There is only a limited supply
     * of resource types and classes available, so only the
     * "core" types shared between X and NeWS are allowed.
     */
    rtype = object_rtype_table[value->type];
    if (rtype == RT_NONE) {
        declare_error(typecheck);
    }

    /*
     * We need to make sure that the resource doesn't already
     * exist.
     */
    ref = REFLookupIDByType((XID)id->value.integer, rtype);
    if (!is_ref_zero(ref)) {
        declare_error(rangecheck);
    }

    /*
     * Ok, it's not there yet so let's add it.
     * The reference count for "value" gets transferred
     * over to the resource database. If AddREFResource()
     * fails and returns FALSE, it will already have decref()'d
     * "value" for us.
     */

    ret = AddREFResource((XID)id->value.integer, rtype, getref(value));

    set_boolean_object(id, (ret != 0));
    adj_ostack(-1);
    JUMP_OLD;
}


static void
RebuildTable(client)
    int client;
{
    register int j;
    register ResourcePtr res, next;
    register int (* p)();
    ResourcePtr **tails, *resources;
    register ResourcePtr **tptr, *rptr;

    /*
     * For now, preserve insertion order, since some ddx layers depend
     * on resources being free in the opposite order they are added.
     */

    j = 2 * clientTable[client].buckets;
    tails = (ResourcePtr **)ALLOCATE_LOCAL(j * sizeof(ResourcePtr *));
    if (!tails)
	return;
    resources = (ResourcePtr *)xalloc(j * sizeof(ResourcePtr));
    if (!resources)
    {
	DEALLOCATE_LOCAL(tails);
	return;
    }
    for (rptr = resources, tptr = tails; --j >= 0; rptr++, tptr++)
    {
	*rptr = NullResource;
	*tptr = rptr;
    }
    switch (++clientTable[client].hashsize){
	case  7:  p =  Hash7; break;
	case  8:  p =  Hash8; break;
	case  9:  p =  Hash9; break;
	case 10:  p = Hash10; break;
	case 11:  p = Hash11; break;
        default:  p = 0;      break;
    }
    assert(p != 0);
    clientTable[client].hash = p;
    for (j = clientTable[client].buckets,
	 rptr = clientTable[client].resources;
	 --j >= 0;
	 rptr++)
    {
	for (res = *rptr; res; res = next)
	{
	    next = res->next;
	    res->next = NullResource;
	    tptr = &tails[Hash(client, res->id)];
	    **tptr = res;
	    *tptr = &res->next;
	}
    }
    DEALLOCATE_LOCAL(tails);
    clientTable[client].buckets *= 2;
    xfree(clientTable[client].resources);
    clientTable[client].resources = resources;
}

/*
 * REMINDJDN
 * Is our window hierarchy code still generating multiple
 * FreeResource() calls on the same id? If not then
 * we should turn the multiple free checking code from R4
 * below.
 */
void
FreeResource(id, skipDeleteFuncType)
    XID id;
    RESTYPE skipDeleteFuncType;
{
    int		cid;
    register    ResourcePtr res;
    register	ResourcePtr *prev, *head;
    register	int *eltptr;
    int		elements;
#ifdef notdef
    Bool	gotOne = FALSE;
#endif

    if (((cid = CLIENT_ID(id)) < MAXCLIENTS) && clientTable[cid].buckets)
    {
	head = &clientTable[cid].resources[Hash(cid, id)];
	eltptr = &clientTable[cid].elements;

	prev = head;
	while (res = *prev)
	{
	    if (res->id == id)
	    {
		RESTYPE rtype = res->type;
		*prev = res->next;
		elements = --*eltptr;
		if (rtype & RC_CACHED)
		    FlushClientCaches(res->id);
		if (rtype != skipDeleteFuncType) {
		    if (rtype & RC_ENTITY) {
			REF tmp;

			refword(&tmp) = (long)res->value;
		        (*DeleteFuncs[rtype & TypeMask])(tmp, res->id);
		    } else
		        (*DeleteFuncs[rtype & TypeMask])(res->value, res->id);
		}
		if (rtype & RC_ENTITY) {
		    REF tmp;

		    refword(&tmp) = (long)res->value;
		    decref(tmp);
		}
		xfree(res);
		if (*eltptr != elements)
		    prev = head; /* prev may no longer be valid */
#ifdef notdef
		gotOne = TRUE;
#endif
	    }
	    else
		prev = &res->next;
        }

	/*
	 * REMINDJDN
	 * Do we really want to do this?
	 */
	if(clients[cid] && (id == clients[cid]->lastDrawableID))
	{
	    clients[cid]->lastDrawable = NULLREF;
	    clients[cid]->lastDrawableID = INVALID;
	}
    }
#ifdef notdef
    if (!gotOne) {
	osi_server_message(MESSAGE_ERROR, "Freeing resource id=%X which isn't there", id);
	osi_server_shutdown(SHUTDOWN_ABORT, "Invalid resource ID", "Xresource.c:FreeResource()");
    }
#endif
}

/*
 * Free the resource for XID "id".
 */
static int
xfreeresource_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *id;
    int client;

    /* id => - */

    check_ostackunderflow(1);

    id = &ee->ostack_ptr[-1];

    if (id->type != integer_type) {
        declare_error(typecheck);
    }

    /*
     * Do a reality check on the XID.
     */
    client = CLIENT_ID(id->value.integer);
    if (client < 0 || client >= MAXCLIENTS || !clientTable[client].buckets) {
        declare_error(rangecheck);
    }

    FreeResource((XID)id->value.integer, RT_NONE);

    adj_ostack(-1);
    JUMP_OLD;
}

void
FreeResourceByType(id, type, skipFree)
    XID id;
    RESTYPE type;
    Bool    skipFree;
{
    int		cid;
    register    ResourcePtr res;
    register	ResourcePtr *prev, *head;

    if (((cid = CLIENT_ID(id)) < MAXCLIENTS) && clientTable[cid].buckets)
    {
	head = &clientTable[cid].resources[Hash(cid, id)];

	prev = head;
	while (res = *prev)
	{
	    if (res->id == id && res->type == type)
	    {
		*prev = res->next;
		if (type & RC_CACHED)
		    FlushClientCaches(res->id);
		if (!skipFree) {
		    if (type & RC_ENTITY) {
			REF tmp;

			refword(&tmp) = (long)res->value;
		        (*DeleteFuncs[type & TypeMask])(tmp, res->id);
		    } else
		        (*DeleteFuncs[type & TypeMask])(res->value, res->id);
		}
		if (type & RC_ENTITY) {
		    REF tmp;

		    refword(&tmp) = (long)res->value;
		    decref(tmp);
		}
		xfree(res);
		break;
	    }
	    else
		prev = &res->next;
        }
	if(clients[cid] && (id == clients[cid]->lastDrawableID))
	{
	    clients[cid]->lastDrawable = NULLREF;
	    clients[cid]->lastDrawableID = INVALID;
	}
    }
}

/*
 * Change the value associated with a resource id.  Caller
 * is responsible for "doing the right thing" with the old
 * data
 */
Bool
ChangeResourceValue (id, rtype, value)
    XID	id;
    RESTYPE rtype;
    pointer value;
{
    int    cid;
    register    ResourcePtr res;

    /*
     * REMINDJDN
     * I haven't provided a REF front-end to this yet so
     * I'm not bothering to check for RC_ENTITY and
     * adjust the reference count.
     */
    assert(!(rtype & RC_ENTITY));

    if (((cid = CLIENT_ID(id)) < MAXCLIENTS) && clientTable[cid].buckets)
    {
	res = clientTable[cid].resources[Hash(cid, id)];

	for (; res; res = res->next)
	    if ((res->id == id) && (res->type == rtype))
	    {
		if (rtype & RC_CACHED)
		    FlushClientCaches(res->id);
		res->value = value;
		return TRUE;
	    }
    }
    return FALSE;
}

/*
 * Added in analogy to ChangeResourceValue (conal 5/8/90).  Probably, like
 * AddResource, this should instead be merged into ChangeResourceValue.
 * However, since I'm new at this, it seems safer for now to use a separate
 * function.  That way, if it doesn't work right, fewer clients get clobbered.
 */

Bool
ChangeResourceREF(id, rtype, ref)
    XID id;
    RESTYPE rtype;
    REF ref;
{
    int    cid;
    register    ResourcePtr res;
    assert(rtype & RC_ENTITY);

    if (((cid = CLIENT_ID(id)) < MAXCLIENTS) && clientTable[cid].buckets)
    {
	res = clientTable[cid].resources[Hash(cid, id)];

	for (; res; res = res->next)
	    if ((res->id == id) && (res->type == rtype))
	    {
		REF tmp;
		refword(&tmp) = (long) (res->value);
		/* Does this next thing belong here?
		  (*DeleteFuncs[type & TypeMask])(tmp, id);
		*/
		decref(tmp);

		if (rtype & RC_CACHED)
		    FlushClientCaches(res->id);
		res->value = (pointer)refword(&ref);
		incref(ref);
		return TRUE;
	    }
    }
    return FALSE;
}

void
FreeClientResources(client)
    ClientPtr client;
{
    register ResourcePtr *resources;
    register ResourcePtr this;
    int j;

    /* This routine shouldn't be called with a null client, but just in
	case ... */

    if (!client)
	return;

/*
 * REMINDJDN
 * Take a look and see why we aren't calling this.
 */
#ifdef notdef
    HandleSaveSet(client);
#endif

    resources = clientTable[client->index].resources;
    for (j=0; j < clientTable[client->index].buckets; j++) 
    {
        /* It may seem silly to update the head of this resource list as
	we delete the members, since the entire list will be deleted any way, 
	but there are some resource deletion functions "FreeClientPixels" for 
	one which do a LookupID on another resource id (a Colormap id in this
	case), so the resource list must be kept valid up to the point that
	it is deleted, so every time we delete a resource, we must update the
	head, just like in FreeResource. I hope that this doesn't slow down
	mass deletion appreciably. PRH */

	ResourcePtr *head;

	head = &resources[j];

        for (this = *head; this; this = *head)
	{
	    RESTYPE rtype = this->type;
	    *head = this->next;
	    if (rtype & RC_CACHED)
		FlushClientCaches(this->id);
	    if (rtype & RC_ENTITY) {
		REF tmp;

		refword(&tmp) = (long)this->value;
	        (*DeleteFuncs[rtype & TypeMask])(tmp, this->id);
		decref(tmp);
	    } else
	        (*DeleteFuncs[rtype & TypeMask])(this->value, this->id);
	    xfree(this);	    
	}
    }
    xfree(clientTable[client->index].resources);
    clientTable[client->index].buckets = 0;
}

/*
 * Free resources associated with this process
 */
static int
xfreeclientresources_prim(ee)
    register struct execution_environment *ee;
{
    int client;

    /* - => - */

    client = ee->xcid;

    if (!client || !clientTable[client].buckets) {
        declare_error(invalidaccess);
    }

    CloseDownConnection(clients[client]);
    ee->xcid = 0;

    JUMP_OLD;
}


/*
 * Apply func to each of the ref values in the x resource data base.
 */
walk_x_resources(refToFind, total, soft)
    REF refToFind;
    register int *total, *soft;
{
    register int i;
    register int j;

    for(i=0; i < MAXCLIENTS; ++i) {
        if (clientTable[i].buckets != 0) {
            for(j=0; j < clientTable[i].buckets; ++j) {
                register ResourcePtr head = clientTable[i].resources[j];
		REF ref;

                for(; head; head = head->next) {
		    if ((head->type & RC_ENTITY) == 0)
			continue;
		    refword(&ref) = (long)head->value;
                    if (equal_ref(ref, refToFind)) {
                        *total += 1;
                        if (ref.soft)
                            *soft += 1;
                    }
                }
            }
        }
    }
}


FreeAllResources()
{
    int	i;

    for (i=0; i<currentMaxClients; i++) 
    {
        if (clientTable[i].buckets) 
	    FreeClientResources(clients[i]);
    }
}

Bool
LegalNewID(id, client)
    XID id;
    register ClientPtr client;
{
    return ((client->clientAsMask == CLIENT_BITS(id)) && !(id & SERVER_BIT) &&
	    ((clientTable[client->index].expectID <= id) ||
	     !LookupIDByClass(id, RC_ANY)));
}

/*
 *  LookupIDByType returns the object with the given id and type, else NULL.
 */ 
pointer
LookupIDByType(id, rtype)
    XID id;
    RESTYPE rtype;
{
    int    cid;
    register    ResourcePtr res;

    if (((cid = CLIENT_ID(id)) < MAXCLIENTS) && clientTable[cid].buckets)
    {
	res = clientTable[cid].resources[Hash(cid, id)];

	for (; res; res = res->next)
	    if ((res->id == id) && (res->type == rtype))
		return res->value;
    }
    return (pointer)NULL;
}


REF
REFLookupIDByType(id, rtype)
    XID id;
    RESTYPE rtype;
{
    REF tmp;

    assert(rtype & RC_ENTITY);
    refword(&tmp) = (long)LookupIDByType(id, rtype);
    return tmp;
}



/*
 * Return a NeWS object that represents the resource "id".
 * If the XID is invalid then just return false rather
 * than generating a rangecheck error.
 */
static int
xlookupid_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *id;
    REF r;

    /* id => value true */
    /* id => false */

    check_ostackunderflow(1);
    check_ostackoverflow(1);

    id = &ee->ostack_ptr[-1];

    if (id->type != integer_type) {
        declare_error(typecheck);
    }

    r = REFLookupIDByClass((XID)id->value.integer, RC_ENTITY);

    if (is_ref_zero(r)) {
        set_boolean_object(id, FALSE);
        JUMP_OLD;
    }

    /*
     * Make sure that we want to expose this type
     * to NeWS from the resource database.
     */

    if (object_rtype_table[r.type] == RT_NONE) {
        declare_error(invalidaccess);
    }

    set_object_from_ref(id, r);
    object_incref(id);

    set_boolean_object(id+1, TRUE);

    adj_ostack(1);
    JUMP_OLD;
}

/*
 *  LookupIDByClass returns the object with the given id and any one of the
 *  given classes, else NULL.
 */ 
pointer
LookupIDByClass(id, classes)
    XID id;
    RESTYPE classes;
{
    int    cid;
    register    ResourcePtr res;

    if (((cid = CLIENT_ID(id)) < MAXCLIENTS) && clientTable[cid].buckets)
    {
	res = clientTable[cid].resources[Hash(cid, id)];

	for (; res; res = res->next)
	    if ((res->id == id) && (res->type & classes))
		return res->value;
    }
    return (pointer)NULL;
}


REF
REFLookupIDByClass(id, classes)
    XID id;
    RESTYPE classes;
{
    REF tmp;

    refword(&tmp) = (long)LookupIDByClass(id, classes);
    return tmp;
}

#define MA_set(fam, type, n, size) {                                    \
        family_list[fam].number[(unsigned) type] = n;                   \
        family_list[fam].memory[(unsigned) type] = size;                \
}

/*
 * Add space used by x resources on an object dump request
 */
add_x_resources()
{
    register unsigned i;
    register unsigned nbuckets=0, nresRecs=0, nclients=0;

    for(i=0; i < currentMaxClients; i++) {
        if (clientTable[i].buckets) {
            ++nclients;
            nresRecs += clientTable[i].elements;
            nbuckets += clientTable[i].buckets;
        }
    }
    MA_set(interpreter_family, x_resource, nresRecs,
                                nresRecs * sizeof(ResourceRec));
    MA_set(interpreter_family, x_resource_overhead, nclients,
                                nbuckets * sizeof(ResourcePtr));
}

initialize_xresource()
{

    register int i;

    /*
     * Set all members of rtype table to RT_NONE,
     * then assign non zero members
     */
    for(i=0; i < maximum_type; i++)
	object_rtype_table[i] = RT_NONE;
    object_rtype_table[(int)orphan_canvas_type] = RT_PIXMAP;
    object_rtype_table[(int)xn_canvas_type] =     RT_WINDOW;
}

init_Xresource()
{
    define_X_operator("xlookupid",            xlookupid_prim);
    define_X_operator("xaddresource",         xaddresource_prim);
    define_X_operator("xfreeresource",        xfreeresource_prim);
    define_X_operator("xinitclientresources", xinitclientresources_prim);
    define_X_operator("xfreeclientresources", xfreeclientresources_prim);
}

/*
 * Do nothing.
 */
int
NullREFDeleteFunc(value, id)
	REF value;
	XID id;
{
}

int
isClientResourceTaken(i)
    register int i;
{
    return(clientTable[i].buckets);
}
