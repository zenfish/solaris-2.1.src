/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Light.cc 1.15     92/10/23 SMI"             

#include <math.h>
#include "xgli/utils.h"
#include "xgli/Light.h"
#include "xgli/SysState.h"


// This guy was so pretty in 2.0 that it deserved to be kept !-)

/****
 *
 *	@       @@@    @@@   @   @  @@@@@
 *	@        @    @   @  @   @    @  
 *	@        @    @      @@@@@    @  
 *	@        @    @  @@  @   @    @  
 *	@@@@@   @@@    @@ @  @   @    @  
 *
*****/

//
// Constructors
//

XglLight::XglLight(XglSysState* sys_state) : XglObject(sys_state)
{
    //
    // Initialize objType
    //
    objType = XGL_LIGHT;

    //
    // Initialize Light specific attributes
    //
    attenuation1 = 1.0;
    attenuation2 = 0.0;
    XGLI_WHITE_RGB(color);
    direction.x = 0.0;
    direction.y = 0.0;
    direction.z = 1.0;
    position.x = 0.0;
    position.y = 0.0;
    position.z = 0.0;
    spotAngle = M_PI;
    spotExponent = 1.0;
    type = XGL_LIGHT_AMBIENT;

    //
    // Initialize Light specific Cached data
    //
    negDirection.x = - direction.x;
    negDirection.y = - direction.y;
    negDirection.z = - direction.z;
    cosAngle2 = cos(spotAngle/2.0);
}


//
// Destructor
//

XglLight::~XglLight()
{
}


//
// External Functions: Map to API
//

// Copies attributes of source light source to destination
void XglLight::copy(XglLight* src)
{
    // Assume that src is non NULL. The null case is caught in the wrapper
    // as an error

    if (src != this) {
        attenuation1 = src->attenuation1;
        attenuation2 = src->attenuation2;
        color        = src->color;
        direction    = src->direction;
        position     = src->position;
        spotAngle    = src->spotAngle;
        spotExponent = src->spotExponent;
        type         = src->type;

        negDirection = src->negDirection;
        cosAngle2    = src->cosAngle2;

        XglMsg msg;
        msg.flag = XGLI_MSG_STANDARD;
        send(msg);
    }
}


    //
    // Get functions
    // 

float XglLight::getAttenuation1() const
{
    switch (type) {
        case XGL_LIGHT_AMBIENT:
        case XGL_LIGHT_DIRECTIONAL:
	    if (sysState->getErrorDetection()) {
	        XGLI_DI_ERROR(sysState, "di-123", XGL_LIGHT, 
			      " XGL_LIGHT_ATTENUATION_1", NULL);
	    }
            break;
        case XGL_LIGHT_POSITIONAL:
        case XGL_LIGHT_SPOT:
            break;
    }
    return attenuation1; // Note: if wrong type ... we return garbage
}


float XglLight::getAttenuation2() const
{
    switch (type) {
        case XGL_LIGHT_AMBIENT:
        case XGL_LIGHT_DIRECTIONAL:
            if (sysState->getErrorDetection()) {
	        XGLI_DI_ERROR(sysState, "di-123", XGL_LIGHT, 
			      " XGL_LIGHT_ATTENUATION_2", NULL);
	    }
            break;
        case XGL_LIGHT_POSITIONAL:
        case XGL_LIGHT_SPOT:
            break;
    }
    return attenuation2; // Note: if wrong type ... we return garbage
}


const Xgl_pt_f3d& XglLight::getDirection() const
{
    switch (type) {
        case XGL_LIGHT_AMBIENT:
        case XGL_LIGHT_POSITIONAL:
            if (sysState->getErrorDetection()) {
	        XGLI_DI_ERROR(sysState, "di-123", XGL_LIGHT, 
			      " XGL_LIGHT_DIRECTION", NULL);
	    }
            break;
        case XGL_LIGHT_DIRECTIONAL:
        case XGL_LIGHT_SPOT:
            break;
    }
    return direction; // Note: if wrong type ... we return garbage
}


const Xgl_pt_d3d& XglLight::getPosition() const
{
    switch (type) {
        case XGL_LIGHT_AMBIENT:
        case XGL_LIGHT_DIRECTIONAL:
            if (sysState->getErrorDetection()) {
	        XGLI_DI_ERROR(sysState, "di-123", XGL_LIGHT, 
			      " XGL_LIGHT_POSITION", NULL);
	    }
            break;
        case XGL_LIGHT_POSITIONAL:
        case XGL_LIGHT_SPOT:
            break;
    }
    return position; // Note: if wrong type ... we return garbage
}


float XglLight::getSpotAngle() const
{
    switch (type) {
        case XGL_LIGHT_AMBIENT:
        case XGL_LIGHT_DIRECTIONAL:
        case XGL_LIGHT_POSITIONAL:
            if (sysState->getErrorDetection()) {
	        XGLI_DI_ERROR(sysState, "di-123", XGL_LIGHT, 
			      " XGL_LIGHT_SPOT_ANGLE", NULL);
	    }
            break;
        case XGL_LIGHT_SPOT:
            break;
    }
    return spotAngle; // Note: if wrong type ... we return garbage
}


float XglLight::getSpotExponent() const
{
    switch (type) {
        case XGL_LIGHT_AMBIENT:
        case XGL_LIGHT_DIRECTIONAL:
        case XGL_LIGHT_POSITIONAL:
            if (sysState->getErrorDetection()) {
	        XGLI_DI_ERROR(sysState, "di-123", XGL_LIGHT, 
			      " XGL_LIGHT_SPOT_EXPONENT", NULL);
	    }
            break;
        case XGL_LIGHT_SPOT:
            break;
    }
    return spotExponent; // Note: if wrong type ... we return garbage
}


    //
    // Set functions
    //

//
// The generic format of a set() functions is the following
//
// void XglLight::setAttribute(attributeType new_attribute) {
//     if (new_attribute is not allowed) {
//         // error processing
//         return;
//     }
//
//     if (attribute != new_attribute) {
//         attribute = new_attribute;
//         send a message to the user(s)
//     }
// }
//
// But of course, life being what it is, the rules have always
// exceptions.
//

void XglLight::setAttenuation1(float var)
{
    if (attenuation1 != var) {
        switch (type) {
            case XGL_LIGHT_AMBIENT:
            case XGL_LIGHT_DIRECTIONAL:
	        if (sysState->getErrorDetection()) {
		    XGLI_DI_ERROR(sysState, "di-123", XGL_LIGHT, 
				  " XGL_LIGHT_ATTENUATION_1", NULL);
		}
                break;
            case XGL_LIGHT_POSITIONAL:
            case XGL_LIGHT_SPOT:
                attenuation1 = var;
                XglMsg msg;
                msg.flag = XGLI_MSG_STANDARD;
                send(msg);
                break;
        }
    }
}


void XglLight::setAttenuation2(float var)
{
    if (attenuation2 != var) {
        switch (type) {
            case XGL_LIGHT_AMBIENT:
            case XGL_LIGHT_DIRECTIONAL:
		if (sysState->getErrorDetection()) {
		    XGLI_DI_ERROR(sysState, "di-123", XGL_LIGHT, 
				  " XGL_LIGHT_ATTENUATION_2", NULL);
		}
                break;
            case XGL_LIGHT_POSITIONAL:
            case XGL_LIGHT_SPOT:
                attenuation2 = var;
                XglMsg msg;
                msg.flag = XGLI_MSG_STANDARD;
                send(msg);
                break;
        }
    }
}


void XglLight::setColor(const Xgl_color& var)
{
    // Note: we always compare in RGB, even if it is actually
    // gray.
    if (XGLI_RGB_NOT_EQUAL(color.rgb, var.rgb)) {
        color = var;
        XglMsg msg;
        msg.flag = XGLI_MSG_STANDARD;
        send(msg);
    }
}


void XglLight::setDirection(const Xgl_pt_f3d& new_dir)
{
    Xgl_pt_f3d norm_new_dir;

    switch (type) {
        case XGL_LIGHT_AMBIENT:
        case XGL_LIGHT_POSITIONAL:
	    if (sysState->getErrorDetection()) {
	        XGLI_DI_ERROR(sysState, "di-123", XGL_LIGHT, 
			      " XGL_LIGHT_DIRECTION", NULL);
	    }
            break;
        case XGL_LIGHT_DIRECTIONAL:
        {
            float length = sqrt( new_dir.x * new_dir.x +
			         new_dir.y * new_dir.y +
			         new_dir.z * new_dir.z );
            norm_new_dir.x  = new_dir.x / length;
            norm_new_dir.y  = new_dir.y / length;
            norm_new_dir.z  = new_dir.z / length;
            if (direction.x != norm_new_dir.x ||
                direction.y != norm_new_dir.y ||
                direction.z != norm_new_dir.z) {

                direction      =   norm_new_dir;

                negDirection.x = - direction.x;
                negDirection.y = - direction.y;
                negDirection.z = - direction.z;

                XglMsg msg;
                msg.flag = XGLI_MSG_STANDARD;
                send(msg);
            }
            break;
        }
        case XGL_LIGHT_SPOT:
        {
            float length = sqrt( new_dir.x * new_dir.x +
			         new_dir.y * new_dir.y +
			         new_dir.z * new_dir.z );
            norm_new_dir.x  = new_dir.x / length;
            norm_new_dir.y  = new_dir.y / length;
            norm_new_dir.z  = new_dir.z / length;
            if (direction.x != norm_new_dir.x ||
                direction.y != norm_new_dir.y ||
                direction.z != norm_new_dir.z) {

                direction = norm_new_dir;

                XglMsg msg;
                msg.flag = XGLI_MSG_STANDARD;
                send(msg);
            }
            break;
        }
    }
}


void XglLight::setPosition(const Xgl_pt_d3d& var)
{
    switch (type) {
        case XGL_LIGHT_AMBIENT:
        case XGL_LIGHT_DIRECTIONAL:
	    if (sysState->getErrorDetection()) {
	        XGLI_DI_ERROR(sysState, "di-123", XGL_LIGHT, 
			      " XGL_LIGHT_POSITION", NULL);
	    }
            break;
        case XGL_LIGHT_POSITIONAL:
        case XGL_LIGHT_SPOT:
            if (position.x != var.x ||
                position.y != var.y ||
                position.z != var.z) {

                position = var;

                XglMsg msg;
                msg.flag = XGLI_MSG_STANDARD;
                send(msg);
            }
            break;
    }
}


void XglLight::setSpotAngle(float var)
{
    if (spotAngle != var) {
        switch (type) {
            case XGL_LIGHT_AMBIENT:
            case XGL_LIGHT_DIRECTIONAL:
            case XGL_LIGHT_POSITIONAL:
		if (sysState->getErrorDetection()) {
		    XGLI_DI_ERROR(sysState, "di-123", XGL_LIGHT, 
				  " XGL_LIGHT_SPOT_ANGLE", NULL);
		}
                break;
            case XGL_LIGHT_SPOT:
                spotAngle = var;
                cosAngle2 = cos(spotAngle/2.0); 

                XglMsg msg;
                msg.flag = XGLI_MSG_STANDARD;
                send(msg);
                break;
        }
    }
}


void XglLight::setSpotExponent(float var)
{
    if (spotExponent != var) {
        switch (type) {
            case XGL_LIGHT_AMBIENT:
            case XGL_LIGHT_DIRECTIONAL:
            case XGL_LIGHT_POSITIONAL:
		if (sysState->getErrorDetection()) {
		    XGLI_DI_ERROR(sysState, "di-123", XGL_LIGHT, 
				  " XGL_LIGHT_SPOT_EXPONENT", NULL);
		}
                break;
            case XGL_LIGHT_SPOT:
                spotExponent = var;
                XglMsg msg;
                msg.flag = XGLI_MSG_STANDARD;
                send(msg);
                break;
        }
    }
}


void XglLight::setType(Xgl_light_type light_type)
{
    if (sysState->getErrorDetection()) {
        if (light_type != XGL_LIGHT_AMBIENT     &&
	    light_type != XGL_LIGHT_DIRECTIONAL &&
	    light_type != XGL_LIGHT_POSITIONAL  &&
	    light_type != XGL_LIGHT_SPOT) {
	    XGLI_DI_ERROR(sysState, "di-102", XGL_LIGHT, 
			  " XGL_LIGHT_TYPE", NULL);
	    return;
	}
    }
    if (type != light_type) {
        type = light_type;
        // Note: 2.0 was resetting all the data depending on the type
        // In 3.0 we decided to keep whatever was there.
        XglMsg msg;
        msg.flag = XGLI_MSG_STANDARD;
        send(msg);
    }
}

