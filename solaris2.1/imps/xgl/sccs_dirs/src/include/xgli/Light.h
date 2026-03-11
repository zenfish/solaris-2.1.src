/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_LIGHT_H
#define _XGLI_LIGHT_H

#pragma ident	"@(#)Light.h 1.15     92/10/23 SMI"

/****
 *
 *  @       @@@    @@@   @   @  @@@@@
 *  @        @    @   @  @   @    @
 *  @        @    @      @@@@@    @
 *  @        @    @  @@  @   @    @
 *  @@@@@   @@@    @@ @  @   @    @
 *
*****/

//
// The class XglLight holds the device independent elements -attributes
// and operators- of an XGL light. This includes the XGL object elements
// found in the parent class XglObject.
//


#include "xgli/Object.h"

class XglLight : public XglObject {

    // XglSysState is a friend because it should be the only
    // creator of Light.
    friend XglSysState;

public:

  ////////////////////////////////////
  // External Functions: Map to API //
  ////////////////////////////////////

  //~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

    void 	       copy(XglLight* src);

    /////////////////////
    // Get() functions //
    /////////////////////

    float 	       getAttenuation1() const;
    float 	       getAttenuation2() const;
    const Xgl_color&   getColor() const;
    const Xgl_pt_f3d&  getDirection() const;
    const Xgl_pt_d3d&  getPosition() const;
    float 	       getSpotAngle() const;
    float              getSpotExponent() const;
    Xgl_light_type     getType() const;
    
    /////////////////////
    // Set() functions //
    /////////////////////

    void 	       setAttenuation1(float);
    void 	       setAttenuation2(float);
    void 	       setColor(const Xgl_color&);
    void 	       setDirection(const Xgl_pt_f3d&);
    void 	       setPosition(const Xgl_pt_d3d&);
    void 	       setSpotAngle(float);
    void 	       setSpotExponent(float);
    void 	       setType(Xgl_light_type);

  //~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifdef XGL_INTERNAL

  ////////////////////////
  // Internal Functions //
  ////////////////////////

    const Xgl_pt_f3d&  getNegDirection() const;
    float              getCosAngle2() const;

#endif XGL_INTERNAL

private:
    // The creation of a Light can be done only by the
    // friend XglSysState
    XglLight(XglSysState*);

    // The destruction can be done only by the object itself
    //     see XglObject::destroy()
    virtual ~XglLight();

  //
  // Light Attributes
  //
    float            attenuation1;
    float            attenuation2;
    Xgl_color        color;
    Xgl_pt_f3d       direction;
    Xgl_pt_d3d       position;
    float            spotAngle;
    float            spotExponent;
    Xgl_light_type   type;

  //
  // Cached Data
  //
    Xgl_pt_f3d       negDirection; // inverse of the direction
    float            cosAngle2;
};


//
// External Functions: Map to API
//

inline const Xgl_color& XglLight::getColor() const
{
    return color;
}


inline Xgl_light_type XglLight::getType() const
{
    return type;
}


#ifdef XGL_INTERNAL

//
// Public Internal Functions
//

inline const Xgl_pt_f3d& XglLight::getNegDirection() const
{
    return negDirection;
}

inline float XglLight::getCosAngle2() const
{
    return cosAngle2;
}

#endif XGL_INTERNAL


#endif  /* _XGLI_LIGHT_H */
