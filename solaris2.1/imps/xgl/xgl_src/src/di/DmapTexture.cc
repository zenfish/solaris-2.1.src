/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)sccs_it	1.4	92/07/08 SMI"	/* SOURCE	*/

#include "xgli/DmapTexture.h"
#include "xgli/SysState.h"
#include "xgli/Utils3d.h"
#include "xgli/Texture.h"


XglDmapTexture::XglDmapTexture(XglSysState* sys_state):XglDataMap(sys_state)
{
    //
    // Initialize objType
    //
    objType = XGL_DMAP_TEXTURE;



    paramType = XGL_TEXTURE_PARAM_EXPLICIT;
    uIndex = 0;
    vIndex = 1;

    orientMatrix[0][0] = 1.0;
    orientMatrix[0][1] = 0.0;
    orientMatrix[1][0] = 0.0;
    orientMatrix[1][1] = 1.0;
    orientMatrix[2][0] = 0.0;
    orientMatrix[2][1] = 0.0;

    numDesc = 0;
    textureDesc = NULL;
}



XglDmapTexture::~XglDmapTexture()
{
    // De-register as a user before deleting the array
    for (Xgl_usgn32 i = 0; i < numDesc; i++) {
        XglObject* obj = NULL;
        if (obj = (XglObject*)textureDesc[i].info.mipmap.texture_map) {
            obj->removeUser(this);
        }
    }
    XGLI_DELETE_ARRAY(textureDesc);
}

    /////////////////////
    // Get() functions //
    /////////////////////

void XglDmapTexture::getOrientMatrix(Xgl_matrix_f2d& var) const
{
    var[0][0] = orientMatrix[0][0];
    var[0][1] = orientMatrix[0][1];
    var[1][0] = orientMatrix[1][0];
    var[1][1] = orientMatrix[1][1];
    var[2][0] = orientMatrix[2][0];
    var[2][1] = orientMatrix[2][1];

}

void XglDmapTexture::getDescriptors(Xgl_texture_desc var[]) const
{
    for (Xgl_usgn32 i = 0; i < numDesc; i++) {
        var[i] = textureDesc[i];
    }
}


    /////////////////////
    // Set() functions //
    /////////////////////


void XglDmapTexture::setParamType(Xgl_texture_param_type var)
{
    if (sysState->getErrorDetection()) {
        if (var != XGL_TEXTURE_PARAM_EXPLICIT) {
	    XGLI_DI_ERROR(sysState, "di-102", XGL_DMAP_TEXTURE, 
			"XGL_DMAP_TEXTURE_PARAM_TYPE", NULL);
        }
    }
    if (paramType != var) {
        paramType = var;

        // Send a message to it users
        XglMsg msg;
        msg.flag = XGLI_MSG_STANDARD;
        send(msg);    
    }
}

void XglDmapTexture::setUIndex(Xgl_usgn32 var)
{
    if (uIndex != var) {
        uIndex = var;

        // Send a message to it users
        XglMsg msg;
        msg.flag = XGLI_MSG_STANDARD;
        send(msg);       
    }
}

void XglDmapTexture::setVindex(Xgl_usgn32 var)
{
    if (vIndex != var) {
        vIndex = var;

        // Send a message to it users
        XglMsg msg;
        msg.flag = XGLI_MSG_STANDARD;
        send(msg);        
    }
}

void XglDmapTexture::setOrientMatrix(const Xgl_matrix_f2d& var)
{
    orientMatrix[0][0] = var[0][0];
    orientMatrix[0][1] = var[0][1];
    orientMatrix[1][0] = var[1][0];
    orientMatrix[1][1] = var[1][1];
    orientMatrix[2][0] = var[2][0];
    orientMatrix[2][1] = var[2][1];

}


//
// This functions retains the first "var" texture descriptors, if the
// "var" is less than numDesc. Otherwise, it deletes the list of texture
//  descriptiors.
//

void XglDmapTexture::setNumDesc(Xgl_usgn32 var)
{
    if (numDesc != var) {
        Xgl_usgn32 i;
        if (var < numDesc) {
            Xgl_texture_desc* new_desc =  NULL;
            if (var) {
                new_desc = new Xgl_texture_desc[var];        
                for (i = 0; i < var; i++) {
                    new_desc[i] = textureDesc[i];
                }
            }
            // Deregister the unused texture maps
           for (i = var; i < numDesc; i++) {
               XglObject* obj = NULL;
               if (obj = (XglObject*)textureDesc[i].info.mipmap.texture_map) {
                   obj->removeUser(this);
               }
            }
            XGLI_DELETE_ARRAY(textureDesc);
            textureDesc = new_desc;
        }   
        else {  // new_num_desc > numDesc
            // Application should set the descriptor next
            for (i = 0; i < numDesc; i++) {
                XglObject* obj = NULL;
                if (obj = (XglObject*)textureDesc[i].info.mipmap.texture_map) {
                    obj->removeUser(this);
                }
            }

            // Delete the whole array
            XGLI_DELETE_ARRAY(textureDesc);

            textureDesc = NULL;
        }
        numDesc = var;

        // Send a message to it users
        XglMsg msg;
        msg.flag = XGLI_MSG_STANDARD;
        send(msg);        

    }
}

void XglDmapTexture::setDescriptors(const Xgl_texture_desc var[])
{
    if (numDesc != 0) {
        Xgl_usgn32 i;
        if (textureDesc != NULL) {
            for (i = 0; i < numDesc; i++) {
                XglObject* obj = NULL;
                if (obj = (XglObject*)textureDesc[i].info.mipmap.texture_map) {
                    obj->removeUser(this);
                }
            }
            XGLI_DELETE_ARRAY(textureDesc);
            textureDesc = NULL;
        }
        Xgl_texture_desc* new_desc = new Xgl_texture_desc[numDesc];
        if (new_desc != NULL) {

            for (i = 0; i < numDesc; i++) {
                new_desc[i] = var[i];
                XglObject* obj = NULL;
                if (obj = (XglObject*)new_desc[i].info.mipmap.texture_map) {
                    obj->addUser(this, TRUE);
                }
            }                
            textureDesc = new_desc;

            // Send a message to it users
            XglMsg msg;
            msg.flag = XGLI_MSG_STANDARD;
            send(msg);        
        }
        else {
            XGLI_DI_ERROR(sysState, "di-1", XGL_DMAP_TEXTURE,
                         "XGL_DMAP_TEXTURE_DESCRIPTORS", NULL);
            return;
        }
    }
}

 


//
// The XglContext3d is using many other Device Independent Objects
// to which changes it registered itself as interested.
// Therefore when a used object changes, it should call this
// function which mainly marks the relevant update table(s).
//

void XglDmapTexture::receive(XglObject* obj, const XglMsg& msg)
{
    TRACE("XglDmapTexture::receive");

    switch (obj->getObjType()) {
	case XGL_MIPMAP_TEXTURE:
        {
            Xgl_usgn32 i;
            Xgl_boolean object_changed = FALSE;

            for (i = 0; i < numDesc; i++) {
                if (obj == textureDesc[i].info.mipmap.texture_map) {
                    // Should the dmap_texture object do anything?
                    object_changed = TRUE;
                }
            }
            if (object_changed) {
                // Pass a message to its users (context)
                XglMsg msg;
                msg.flag = XGLI_MSG_STANDARD;
                send(msg);
            }                                   
	    break;
        }
    }

    // Forward to Parent class
    XglObject::receive(obj, msg);
}

