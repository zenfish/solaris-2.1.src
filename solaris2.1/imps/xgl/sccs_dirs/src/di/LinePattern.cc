/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)LinePattern.cc	1.19	92/10/23 SMI"             

#include <math.h>

#ifdef _SOLARIS1
#include <stdio.h>
#endif

#include "xgli/LinePattern.h"
#include "xgli/SysState.h"
#include "xgli/utils.h"


/****
 *                ___    ___        _______ _______ ___  ____ 
 * |     | |\   | |      |  \   /\     |       |    |    |   | |\   |
 * |     | | \  | |__    |__/  /  \    |       |    |__  |___| | \  |
 * |     | |  \ | |      |    /----\   |       |    |    |  \  |  \ |
 * |____ | |   \| |___   |   /      \  |       |    |___ |   \ |   \|
 *
 ****/


//
// Constructors
//

XglLinePattern::XglLinePattern(XglSysState* sys_state) : XglObject(sys_state)
{
    //
    // Initialize objType
    //
    objType = XGL_LPAT;

    //
    // Initialize Line Pattern Attributes
    //
    balancedDash = XGL_LPAT_BAL_DASH_0;
    coordSys = XGL_LPAT_DC;
    data = NULL;
    dataSize = 0;
    dataType = XGL_DATA_FLT;
    offset = 0.0;
    style = XGL_LPAT_FIXED_OFFSET;

    //
    // Initialize Line Pattern Cached Data
    //
    readOnly = FALSE;
    actualDataSize = dataSize;
    actualData = data;
    actualOffset = offset;
    length = 0.0;
    startSeg = 0;
    startSegRemain = 0.0;
}


//
// Destructor
//

XglLinePattern::~XglLinePattern()
{
    XGLI_DELETE_ARRAY(data);
    XGLI_DELETE_ARRAY(actualData);
}


//
// External Functions: Map to API
//

//
// Get functions
//

// Those are mostly (only ?) inlined


//
// Set functions
//

// TODO : error processing : read only : should error be reported even when 
// error detection is off when an attempt is made to set a read-only 
// attributes

void XglLinePattern::setBalancedDash(Xgl_lpat_bal_dash balanced_dash)
{
    if (sysState->getErrorDetection()) {
        if (readOnly) {
	    XGLI_DI_ERROR(sysState, "di-129", XGL_LPAT, 
			  "XGL_XGL_LPAT_BALANCED_DASH", NULL);
	    return;
	}
	if (balanced_dash != XGL_LPAT_BAL_DASH_0 &&
	    balanced_dash != XGL_LPAT_BAL_DASH_1) {
	    XGLI_DI_ERROR(sysState, "di-102", XGL_LPAT, 
			  "XGL_XGL_LPAT_BALANCED_DASH", NULL);	    
	    return;
	}
    }

    if (readOnly)
        return;

    if (balancedDash != balanced_dash) {
        balancedDash = balanced_dash;
        XglMsg msg;
        msg.flag = XGLI_MSG_STANDARD;
        send(msg);
    }
}

void XglLinePattern::setCoordSys(Xgl_lpat_coord_sys coord_sys)
{
    if (sysState->getErrorDetection()) {
        if (readOnly) {
	    XGLI_DI_ERROR(sysState, "di-129", XGL_LPAT, 
			  "XGL_LPAT_COORD_SYS", NULL);
	    return;
	}
	if (coord_sys != XGL_LPAT_DC) {
	    XGLI_DI_ERROR(sysState, "di-102", XGL_LPAT, 
			  "XGL_LPAT_COORD_SYS", NULL); 
	    return;
	}
    }

    if (readOnly)
        return;

    if (coordSys != coord_sys) {
        coordSys = coord_sys;
        XglMsg msg;
        msg.flag = XGLI_MSG_STANDARD;
        send(msg);
    }
}

void XglLinePattern::setData(const void* user_data)
{
    if (sysState->getErrorDetection()) {
        if (readOnly) {
	    XGLI_DI_ERROR(sysState, "di-129", XGL_LPAT, 
			  "XGL_LPAT_DATA", NULL); 
	    return;
	}

	// TODO: error detection should we really forbid a NULL lpat ???
	if (user_data == NULL) {
	    XGLI_DI_ERROR(sysState, "di-102", XGL_LPAT, 
			  "XGL_LPAT_DATA", NULL); 
	    return;
	}

	if (dataSize == 0) {
	    // need to specify size before data
	    XGLI_DI_ERROR(sysState, "di-102", XGL_LPAT, "XGL_LPAT_DATA", 
			  "XGL_LPAT_DATA_SIZE");	  
	    return;
	}
    }

    if (readOnly)
        return;

    // Allocate the new arrays if necessary
    if (data == NULL) {
        if ( (data = new float[dataSize]) == NULL) {
	    XGLI_DI_ERROR(sysState, "di-1", XGL_LPAT, "XGL_LPAT_DATA", NULL); 
            return;
        }

        if ( (actualData = new float[actualDataSize]) == NULL) {
            XGLI_DELETE_ARRAY(data);
	    XGLI_DI_ERROR(sysState, "di-1", XGL_LPAT, 
			  "XGL_LPAT_DATA", NULL); 
            return;
        }
    }

    Xgl_usgn32 index;

    // User is passing a pointer to either float or int data
    if (dataType == XGL_DATA_INT) {
        const Xgl_sgn32*    int_data = (const Xgl_sgn32*)user_data;

        for (index=0; index<dataSize; index++) {
            data[index] = (float)int_data[index];
        }
    }
    else {
        const float*        float_data = (const float*)user_data;

        for (index=0; index<dataSize; index++) {
            data[index] = float_data[index];
        }
    }

    // now build new pattern and total length
    for (index=0; index<dataSize; index++) {
        if ( (actualData[index] = data[index]) <= 0) {
            // zero or negative length dashes not allowed
	    if (sysState->getErrorDetection()) {
	        XGLI_DI_ERROR(sysState, "di-102", XGL_LPAT, "XGL_LPAT_DATA", 
			      NULL);
		return;
	    }
        }
        length += actualData[index];
    }
    for (index=dataSize; index<actualDataSize; index++) {
        actualData[index] = actualData[index-dataSize];
        length += actualData[index];
    }

    // calculate pattern starting position
    calcStartDash();

    XglMsg msg;
    msg.flag = XGLI_MSG_STANDARD;
    send(msg);
}

void XglLinePattern::setDataSize(Xgl_usgn32 data_size)
{
    if (sysState->getErrorDetection()) {
        if (readOnly) {
	    XGLI_DI_ERROR(sysState, "di-129", XGL_LPAT, 
			  "XGL_LPAT_DATA_SIZE", NULL); 
	    return;
	}
	// return failure if len is odd AND too large
	if ((data_size & 1) && ((data_size << 1) < data_size)) {
	    XGLI_DI_ERROR(sysState, "di-102", XGL_LPAT, 
			  "XGL_LPAT_DATA_SIZE", NULL); 
	    return;
	}
    }

    if (readOnly)
        return;

    if (dataSize != data_size) {
        XGLI_DELETE_ARRAY(data);
        XGLI_DELETE_ARRAY(actualData);
        dataSize = data_size;
        // if odd user size, the actual size will be twice
        actualDataSize = (dataSize & 1) ? (dataSize << 1) : dataSize;
        length = 0.0;

        XglMsg msg;
        msg.flag = XGLI_MSG_STANDARD;
        send(msg);
    }
}

void XglLinePattern::setDataType(Xgl_data_type data_type)
{
    if (sysState->getErrorDetection()) {
        if (readOnly) {
	    XGLI_DI_ERROR(sysState, "di-129", XGL_LPAT, 
			  "XGL_LPAT_DATA_TYPE", NULL); 
	    return;
	}

	if (data_type != XGL_DATA_INT &&
	    data_type != XGL_DATA_FLT) {
	    XGLI_DI_ERROR(sysState, "di-102", XGL_LPAT, 
			  "XGL_LPAT_DATA_TYPE", NULL); 
	    return;
	}
    }

    if (readOnly)
        return;

    if (dataType != data_type) {
        dataType = data_type;

        XglMsg msg;
        msg.flag = XGLI_MSG_STANDARD;
        send(msg);
    }
}

void XglLinePattern::setOffset(float lpat_offset)
{
    if (sysState->getErrorDetection()) {
        if (readOnly) {
	    XGLI_DI_ERROR(sysState, "di-129", XGL_LPAT, 
			  "XGL_LPAT_OFFSET", NULL); 
	    return;
	}
	
	if (lpat_offset < 0.0) {
	    XGLI_DI_ERROR(sysState, "di-102", XGL_LPAT, 
			  "XGL_LPAT_OFFSET", NULL); 
	    return;
	}
    }

    if (readOnly)
        return;

    if (offset != lpat_offset) {
        offset = lpat_offset;
        calcStartDash();

        XglMsg msg;
        msg.flag = XGLI_MSG_STANDARD;
        send(msg);
    }
}

void XglLinePattern::setStyle(Xgl_lpat_style lpat_style)
{
    if (sysState->getErrorDetection()) {
        if (readOnly) {
	    XGLI_DI_ERROR(sysState, "di-129", XGL_LPAT, 
			  "XGL_LPAT_STYLE", NULL); 
	    return;
	}
	
	if (lpat_style != XGL_LPAT_FIXED_OFFSET &&
	    lpat_style != XGL_LPAT_BALANCED_SEGMENT) {
	    XGLI_DI_ERROR(sysState, "di-102", XGL_LPAT, 
			  "XGL_LPAT_STYLE", NULL); 
	    return;
	}
    }

    if (readOnly)
        return;

    if (style != lpat_style) {
        style = lpat_style;

        XglMsg msg;
        msg.flag = XGLI_MSG_STANDARD;
        send(msg);
    }
}


//
// Private Internal Functions
//

void XglLinePattern::calcStartDash()
{
    float          incr_len = 0.0;
    Xgl_usgn32     index;

    if (length == 0.0) return;

    // get signed offset modulo the length
    actualOffset = fmod(offset, length);

    // make sure it's positive (in case of negative offset)
    if (actualOffset < 0.0) actualOffset += length;

    // find the dash the offset is now in
    for (index=0; index<actualDataSize; index++) {
        incr_len += actualData[index];
        if (incr_len > actualOffset) break;
    }

    if (index < actualDataSize) {
        startSeg       = index;
        startSegRemain = incr_len - actualOffset;
    }
    else {
        // fmod roundoff error, probably
        startSeg       = 0;
        startSegRemain = actualData[0];
    }
}

