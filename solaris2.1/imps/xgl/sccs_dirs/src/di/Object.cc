/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Object.cc	1.20	92/10/23 SMI"

#include "xgli/Object.h"


//
// Constructors
//

XglObject::XglObject(XglSysState* sys_state)
{
    sysState = sys_state;
    userList = (XglUser*) NULL;
    destroyed = FALSE;
}


XglObject::~XglObject()
{
    // Note: this virtual function is here so that derived class
    //       destructors get called.
}


void XglObject::destroy()
{
     if (userList) 
         destroyed = TRUE;
     else
         delete this;
}

//
// Registration mechanism
//
    
void XglObject::addUser(XglObject* obj, Xgl_boolean notify_interest)
{
    XglUser* user = userList;

    while (user) {
        if (user->object == obj) {
	    user->refCount++;
	    user->interest = user->interest || notify_interest;
	    return;
	}
        user = user->next;
    }

    // Create the user (lifo style: stack)
    user = new XglUser(obj,notify_interest);
    user->next = userList;
    userList = user;
}

void XglObject::removeUser(XglObject* obj)
{
    XglUser* user, *prev_user;

    if (userList) {
        for ( user=userList, prev_user=user; user; 
	      prev_user=user, user=user->next) {
            if (user->object == obj) {
                if (--(user->refCount)==0) {
                    if (user == userList) // obj is in the first node
                        userList = user->next;
                    else 
                        prev_user->next = user->next;
                    delete user;
                    if (destroyed && (userList == NULL))
                        delete this;
                }
                return;
             }
        }
        
    }

   TRACE("Error: Can't locate user to remove; did you addUser to start with?");

    // TODO : error processing : there is no guarantee that a system state
    // exists at this point. So XGLI_DI_ERROR((XglSysState *)NULL, ...) can't
    // be called 
}

//
// Message passing mechanism
//

void XglObject::receive(XglObject* , const XglMsg&)
{
    // Note: this is here such that object which don't
    //       need a *receive* function don't have to
    //       redefine it
}


void XglObject::send(const XglMsg& msg)
{
    XglUser* user = userList;

    while (user) {
        if (user->interest) {
            user->object->receive(this, msg);
        }
        user = user->next;
    }
}


Xgl_boolean XglObject::exchange(XglObject* new_obj, XglObject** current_obj)
{
    if (new_obj != *current_obj) {
        if (*current_obj) {
            (*current_obj)->removeUser(this);
        }
        *current_obj = new_obj;
        if (new_obj) {
            new_obj->addUser(this, TRUE);
        }
        return TRUE;
    }
    return FALSE;
}
