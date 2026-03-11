/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */


#ifndef _XGLI_SYSSTATE_H
#define _XGLI_SYSSTATE_H

#pragma ident	"@(#)SysState.h	1.36	92/10/23 SMI"

#include "xgli/Context.h"
#include "xgli/Error.h"
#include "xgli/ErrorMacros.h"


class XglCmap;
class XglContext2d;
class XglContext3d;
class XglDmapTexture;
class XglGcache;
class XglGlobalState;
class XglLight;
class XglLinePattern;
class XglMarker;
class XglMipMapTexture;
class XglRasterMem;
class XglRasterWin;
class XglSfont;
class XglTransform;


class XglSysState : public XglApiObject {
    friend XglError;
public:

  ////////////////////////////////////
  // External Functions: Map to API //
  ////////////////////////////////////

  //~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

    ////////////////////////////////////////
    // creation and destruction functions //
    ////////////////////////////////////////

    static XglSysState*    xglOpen();
    static void            xglClose(XglSysState*);

    Xgl_inquire*           inquire(Xgl_obj_desc*);

    XglCmap*               createCmap();
    XglContext3d*          createContext3d(); 
    XglContext2d*          createContext2d(); 
    XglDmapTexture*        createDmapTexture();
    XglGcache*             createGcache(); 
    XglLight*              createLight();
    XglLinePattern*        createLinePattern();
    XglMarker*             createMarker();
    XglRasterMem*          createRasterMem(Xgl_obj_desc* bkstore_desc = NULL);
    XglRasterWin*          createRasterWin(Xgl_obj_desc*);
    XglSfont*              createSfont(Xgl_obj_desc*);
    XglMipMapTexture*      createMipMapTexture();
    XglTransform*          createTransform();

    void		   objectDestroy(XglObject*);

    /////////////////////
    // Get() functions //
    /////////////////////

    Xgl_boolean		   getErrorDetection() const;
    Xgl_sgn32		   (*getErrorNotificationFunc())(Xgl_sys_state);
    void		   getErrorInfo(Xgl_error_info&) const;
    char*		   getSfontDirectory() const;
    char*		   getVersion() const;
    // Note: this is here because it is different than the one in XglObject
    // Note: const is not possible since the caller will most often
    // use it to set something in the sys state
    XglSysState*	   getSysState();

    const Xgl_operator     getCurOp() const;	// get current operator

    /////////////////////
    // Set() functions //
    /////////////////////

    void		setErrorDetection(Xgl_boolean);
    void                setErrorNotificationFunc(Xgl_sgn32(*)(Xgl_sys_state));
    void		setSfontDirectory(char*);

#ifdef XGL_INTERNAL

  ////////////////////////
  // Internal Functions //
  ////////////////////////

    void		setCurOp(Xgl_operator);

  //
  // Top-level error reporting functions -- these are the ones
  // that the developer will call
  //
    void		reportError(char*, int, Xgl_error_type,
                                    Xgl_error_category, char*,
                                    Xgl_obj_type, char*, char*);

    void		reportDiError(char*, int, char*,
                                      Xgl_obj_type, char*, char*);
#endif

  //~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifdef XGL_CORE

  // 
  // Internal Functions
  // 
    static XglGlobalState*        getGlobalState() { return globalState; }
    XglError*                     getCurError() { return curError;}

    inline
    XglContext*			    getCurCtx(){	//for shortcuts
					return curCtx;
				    }
    inline
    void			    setCurCtx(XglContext* ctx){	//for shortcuts
					curCtx = ctx;
				    }

    //shortcuts save current point and facet types here
    inline
    Xgl_pt_type		      getCurPtType() {
				return curPtType;
			      }
    inline
    void		      setCurPtType(Xgl_pt_type t){
				curPtType = t;
			      }
    inline
    Xgl_facet_type	      getCurFacetType() {
				return curFacetType;
			      }
    inline
    void		      setCurFacetType(Xgl_facet_type t){
				curFacetType = t;
			      }

#endif

private:
    XglSysState();
    virtual ~XglSysState();

#ifdef XGL_INTERNAL

  //
  // Utilities used by reportError, reportDiError, etc. 
  //
    char*               createObjName(Xgl_obj_type);
    void                createErrorFilename(char*, char*);
    Xgl_error_category  createDiErrorCategory(char*);
    Xgl_error_type      createDiErrorType(char*);

#endif
 
#ifdef XGL_CORE

    Xgl_boolean createPredefinedObjects();

    friend XglContext::~XglContext();

    class XglObjectList {
        friend XglSysState;
    private:
        XglObjectList(XglObject* obj) : object(obj), next(NULL) {}
        ~XglObjectList();

        XglObject* object;
        XglObjectList* next;
    };

    void addObject(XglObject*);
    void removeObject(XglObjectList*&,XglObject*&);
    void rmCtxItf(XglContext*);

#else

    class XglObjectList;

#endif

  //
  // API Attributes
  //
    Xgl_boolean            errorDetection;
    char*                  sfontDirectory;
    char*                  version;               // gettable-only

  //
  // Cached Data
  //
    static XglGlobalState* globalState;
    Xgl_boolean            cleaningUp;

    // For error reporting
    Xgl_operator           curOp;    // current operator
    XglError*              curError; // error object assoc with sys state
 
    // Objects lists
    XglObjectList* 	   deviceList;
    XglObjectList* 	   nonDevList;

    //for shortcuts
    XglContext*		   curCtx;
    Xgl_pt_type		   curPtType;
    Xgl_facet_type	   curFacetType;
};


// Inline functions

inline Xgl_boolean XglSysState::getErrorDetection() const
{
    return errorDetection;
}


inline Xgl_sgn32 (*XglSysState::getErrorNotificationFunc())(Xgl_sys_state)
{
    return(curError->getErrorNotificationFunc());
}


inline char* XglSysState::getSfontDirectory() const
{
    return sfontDirectory;
}


inline char* XglSysState::getVersion() const
{
    return version;
}


inline XglSysState* XglSysState::getSysState()
{
    return this;
}


inline const Xgl_operator XglSysState::getCurOp() const
{
    return curOp;
}
 

inline void XglSysState::setErrorDetection(Xgl_boolean yes_or_no)
{
    errorDetection = yes_or_no;
}


#ifdef XGL_INTERNAL

inline void XglSysState::setCurOp(Xgl_operator op)
{
    curOp = op;  
}

#endif /* XGL_INTERNAL */


#endif  /* _XGLI_SYSSTATE_H */
