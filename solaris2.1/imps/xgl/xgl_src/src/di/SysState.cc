/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident   "@(#)SysState.cc 1.58     92/10/27 SMI"

#include <locale.h>
#include <string.h>
#include <stdlib.h>

#include "xgli/utils.h"
#include "xgli/Cmap.h"
#include "xgli/Context2d.h"
#include "xgli/Context3d.h"
#include "xgli/DmapTexture.h"
#include "xgli/Gcache.h"
#include "xgli/GlobalState.h"
#include "xgli/Light.h"
#include "xgli/LinePattern.h"
#include "xgli/Marker.h"
#include "xgli/MipMapTexture.h"
#include "xgli/RasterMem.h"
#include "xgli/RasterWin.h"
#include "xgli/Sfont.h"
#include "xgli/Transform.h"
#include "xgli/SysState.h"

#define XGLI_VERSION "XGL 3.0\n"
#define XGLI_MAXSTRING 1023

  //
  // Put in our own I18N functions for non-SVR4 
  //
#ifdef _SOLARIS1

extern char * xgli_dgettext(char *, char *);
#define dgettext        xgli_dgettext

#endif

/////////////////////////////////////////////////////////////////////////////
// The following static variables are used by the error processing scheme. //
/////////////////////////////////////////////////////////////////////////////

  //
  // Error Categories corresponding to di errors.
  //
  // These are the error categories for all the errors
  // listed in the file xgl_errors_di.po
  //
static Xgl_mini_error_cat       diErrorCategories[] = {
    NONE,
/*  1 - 10 */
    RESOURCE, SYSTEM,   SYSTEM,   SYSTEM,   CONFIG,
    CONFIG,     SYSTEM,   RESOURCE, RESOURCE, SYSTEM,
/* 11 - 20 */
    SYSTEM,   SYSTEM,   CONFIG,   SYSTEM,   RESOURCE,
    RESOURCE, RESOURCE, SYSTEM,   RESOURCE, RESOURCE,
/* 21 - 30 */
    CONFIG,   SYSTEM,   SYSTEM,   SYSTEM,   RESOURCE,
    SYSTEM,   SYSTEM,   SYSTEM,     USER,     SYSTEM,
/* 31 - 40 */
    SYSTEM,   SYSTEM,   RESOURCE, SYSTEM,   SYSTEM,
    SYSTEM,   SYSTEM,   SYSTEM,   SYSTEM,   NONE,
/* 41 - 50 */
    NONE,     NONE,     NONE,     NONE,     NONE,
    NONE,     NONE,     NONE,     NONE,     NONE,
/* 51 - 60 */
    NONE,     NONE,     NONE,     NONE,     NONE,
    NONE,     NONE,     NONE,     NONE,     NONE,
/* 61 - 70 */
    NONE,     NONE,     NONE,     NONE,     NONE,
    NONE,     NONE,     NONE,     NONE,     NONE,
/* 71 - 80 */
    NONE,     NONE,     NONE,     NONE,     NONE,
    NONE,     NONE,     NONE,     NONE,     NONE,
/* 81 - 90 */
    NONE,     NONE,     NONE,     NONE,     NONE,
    NONE,     NONE,     NONE,     NONE,     NONE,
/* 91 - 100 */
    NONE,     NONE,     NONE,     NONE,     NONE,
    NONE,     NONE,     NONE,     NONE,     NONE,
/* 101 - 110 */
    SYSTEM,   USER,     USER,     USER,     NONE,
    USER,     NONE,     USER,     USER,     RESOURCE,
/* 111 - 120 */
    USER,     USER,     USER,     USER,     USER,
    NONE,     NONE,     NONE,     NONE,     USER,
/* 121 - 130 */
    USER,     USER,     USER,     NONE,     NONE,
    USER,     USER,     ARITH,    USER,     USER,
/* 131 - 140 */
    USER,     USER,     USER,     USER,     USER,
    USER,     USER,     USER,     USER,     NONE,
/* 141 - 150 */
    USER,     USER,     USER,     USER,     USER,
    NONE,     USER,     USER,     USER,     USER,
/* 151 - 160 */
    USER,     USER,     USER,     USER,     USER,
    NONE,     USER,     USER,     USER,     USER,
/* 161 - 170 */
    RESOURCE, RESOURCE, NONE,     NONE,     NONE,
    NONE,     USER,     USER,     USER,     USER,
/* 171 - 180 */
    USER,     USER,     USER,     USER,     USER,
    USER,     NONE,     USER,     USER,     USER,
/* 181 - 190 */
    USER,     NONE,     USER,     NONE,     NONE,
    USER,     NONE,     NONE,     NONE,     NONE,
/* 191 - 200 */
    NONE,     NONE,     NONE,     NONE,     NONE,
    NONE,     NONE,     USER,     NONE,     NONE,
/* 201 - 210 */
    USER,     USER,     USER,     USER,     NONE,
    USER,     USER,     USER,     USER,     USER,
/* 211 - 220 */
    NONE,     RESOURCE, USER,     NONE,     NONE,
    RESOURCE, USER,     USER,     USER,     USER,
/* 221 - 230 */
    NONE,     NONE,     NONE,     NONE,     NONE,
    NONE,     NONE,     NONE,     NONE,     NONE,
/* 231 - 240 */
    NONE,     NONE,     NONE,     NONE,     NONE,
    NONE,     NONE,     NONE,     NONE,     NONE,
/* 241 - 250 */
    NONE,     NONE,     NONE,     NONE,     NONE,
    NONE,     NONE,     NONE,     NONE,     NONE
};
/////////////////////////////////////////////////////////////////////////////
 
  /////////////////////
  // Global Variables//
  /////////////////////

  // Global System State
XglGlobalState* XglSysState::globalState = (XglGlobalState*)0;

  // Predefined Line Patterns

Xgl_lpat        xgl_lpat_dashed          = NULL;
Xgl_lpat        xgl_lpat_dotted          = NULL; 
Xgl_lpat        xgl_lpat_dashed_dotted   = NULL;
Xgl_lpat        xgl_lpat_dash_dot_dotted = NULL; /* line patterns from cgm */
Xgl_lpat        xgl_lpat_long_dashed     = NULL;
Xgl_lpat        xgl_lpat_cgm_dotted      = NULL;
Xgl_lpat        xgl_lpat_cgm_dashed      = NULL;
Xgl_lpat        xgl_lpat_dash_dot        = NULL;
Xgl_lpat        xgl_lpat_center          = NULL;
Xgl_lpat        xgl_lpat_phantom         = NULL;


  // Predefined Markers

Xgl_marker      xgl_marker_dot           = NULL;
Xgl_marker      xgl_marker_plus          = NULL;
Xgl_marker      xgl_marker_asterisk      = NULL;
Xgl_marker      xgl_marker_circle        = NULL;
Xgl_marker      xgl_marker_cross         = NULL;
Xgl_marker      xgl_marker_square        = NULL;
Xgl_marker      xgl_marker_bowtie_ne     = NULL;
Xgl_marker      xgl_marker_bowtie_nw     = NULL;


  // Predefined Fill Patterns

Xgl_mem_ras     xgl_fpat_hatch_horiz        = NULL;
Xgl_mem_ras     xgl_fpat_hatch_vert         = NULL;
Xgl_mem_ras     xgl_fpat_hatch_diag_45      = NULL;
Xgl_mem_ras     xgl_fpat_hatch_diag_135     = NULL;
Xgl_mem_ras     xgl_fpat_hatch_grid_r       = NULL;
Xgl_mem_ras     xgl_fpat_hatch_grid_d       = NULL;
Xgl_mem_ras     xgl_fpat_hatch_horiz_dbl    = NULL;
Xgl_mem_ras     xgl_fpat_hatch_vert_dbl     = NULL;
Xgl_mem_ras     xgl_fpat_hatch_diag_45_dbl  = NULL;
Xgl_mem_ras     xgl_fpat_hatch_diag_135_dbl = NULL;
Xgl_mem_ras     xgl_fpat_hatch_grid_r_dbl   = NULL;
Xgl_mem_ras     xgl_fpat_hatch_grid_d_dbl   = NULL;


    // Transforms used for temporary calculations by the XglTransform code.

// TODO: those global variables should become member data of the
//       system state and be gotten by potential users thru a get
//       function (especially for multi-threading)
XglTransform*	Xgli_trans_temp_d2d = NULL;
XglTransform*	Xgli_trans_temp_d3d = NULL;


  ///////////////////////////////////
  // XglSysState class Constructor //
  ///////////////////////////////////

XglSysState::XglSysState() 
{ 
    const char*		xgl_home; 
    char		*font_dir;

    //
    // Initialize objType
    //
    objType = XGL_SYS_STATE;


    // Init shortcuts
    curPtType= (Xgl_pt_type) -1;
    curFacetType = (Xgl_facet_type) -1;
    curCtx = (XglContext*) -1;
    
    //
    // Error stuff
    //
    errorDetection = FALSE;
    if ((curError = new XglError) == NULL) {
	XGLI_DI_ERROR(this, "di-1", XGL_SYS_STATE, NULL, NULL);
	return;
    }
 
    curError->addErrorNotificationFunc((Xgl_sgn32 (*)(Xgl_sys_state))(XglError::defaultErrorNotification));
    curOp              = XGL_OP_LAST;

    //
    // Initialization of Attributes with XGL Default values
    //
    if ((version = new char[strlen(XGLI_VERSION)+1]) == NULL) {
	XGLI_DI_ERROR(this, "di-1", XGL_SYS_STATE, NULL, NULL);
	return;
    }
    strcpy(version, XGLI_VERSION);

    //
    // stroke font directory
    //
    sfontDirectory = NULL;   // make it NULL before calling setSfontDirectory
    xgl_home = XglGlobalState::getXglHome();

    if ((font_dir =
        new char[strlen(xgl_home)+sizeof("/lib/xglfonts/stroke")+1])
		== NULL) {
        XGLI_DI_ERROR(this, "di-1", XGL_SYS_STATE, NULL, NULL);
        return;
    }

    sprintf (font_dir, "%s/lib/xglfonts/stroke", xgl_home);

    setSfontDirectory (font_dir);

    //
    // Initialization of Cached Data
    //
    cleaningUp = FALSE;
    deviceList = NULL;
    nonDevList = NULL;
}; 


  //////////////////////////////////
  // XglSysState class Destructor //
  //////////////////////////////////

XglSysState::~XglSysState() 
{
    // free all objects created through this system state
    XglObjectList*    tmp;

    cleaningUp = TRUE;

    while (deviceList) {
        tmp = deviceList->next;
        delete deviceList;
        deviceList = tmp;
    }

    while (nonDevList) {
        tmp = nonDevList->next;
        delete nonDevList;
        nonDevList = tmp;
    }

    XGLI_DELETE(curError->errorInfo);
    XGLI_DELETE(curError);

    // free the strings
    XGLI_DELETE(sfontDirectory);
    XGLI_DELETE(version);
};


  /////////////////////////////////////
  // External Functions - Map to API //
  /////////////////////////////////////

  ////////////////
  // xgl_open() //
  ////////////////

XglSysState* XglSysState::xglOpen ()
{
    XglSysState*	sys_state;

    // loading of software pipeline happens here
    if (!globalState) {
        globalState = new XglGlobalState;
    }
    else {
	// trying to call xgl_open() twice...report error...
	XGLI_DI_ERROR((XglSysState*)NULL, "di-198", XGL_SYS_STATE, NULL, NULL);
        return NULL;
    }
    if (!globalState)
        return NULL;
    else {
	// TODO : the following accesses a private member data of globalState
	// (XglGlobalState is a friend of XglSysState). This is bad practice
	// but is being done to avoid modifying GlobalState.h at this stage
	// This is needed because the constructor might have failed because
	// it was unable to find the software library.
	// This code must be changed to using a systematic way to check if
	// if a constructor failed. 
	if (!globalState->swpLibNode) {
	   XGLI_DI_ERROR((XglSysState *)NULL, "di-2", XGL_SYS_STATE, 
		"XglSysState::xglOpen ()", NULL);
	   return NULL;
	}
    }	

    if ((sys_state = new XglSysState) == NULL) {
	//
	// Since no system state was created, must circumvent
	// regular error processing to report this error (regular
	// error processing is performed from within system state)
	//
	XGLI_DI_ERROR((XglSysState*)NULL, "di-36", XGL_SYS_STATE, NULL, NULL);

        XGLI_DELETE(globalState);
        return NULL;
    }

    globalState->addSysState(sys_state);

    // Creation of Predefined objects
    if (sys_state->createPredefinedObjects() == FALSE) {
	XGLI_DI_ERROR(sys_state, "di-37", XGL_SYS_STATE, NULL, NULL);
        XGLI_DELETE(globalState);
        return NULL;
    }

    return sys_state;
}


  /////////////////
  // xgl_close() //
  /////////////////

void XglSysState::xglClose (XglSysState* sys_state)
{
    // Destruction of Predefined objects
    sys_state->objectDestroy((XglLinePattern*)xgl_lpat_dashed);
    xgl_lpat_dashed = NULL;
    sys_state->objectDestroy((XglLinePattern*)xgl_lpat_dotted);
    xgl_lpat_dotted = NULL;
    sys_state->objectDestroy((XglLinePattern*)xgl_lpat_dashed_dotted);
    xgl_lpat_dashed_dotted = NULL;
    sys_state->objectDestroy((XglLinePattern*)xgl_lpat_dash_dot_dotted);
    xgl_lpat_dash_dot_dotted = NULL;
    sys_state->objectDestroy((XglLinePattern*)xgl_lpat_long_dashed);
    xgl_lpat_long_dashed = NULL;
    sys_state->objectDestroy((XglLinePattern*)xgl_lpat_cgm_dotted);
    xgl_lpat_cgm_dotted = NULL;
    sys_state->objectDestroy((XglLinePattern*)xgl_lpat_cgm_dashed);
    xgl_lpat_cgm_dashed = NULL;
    sys_state->objectDestroy((XglLinePattern*)xgl_lpat_dash_dot);
    xgl_lpat_dash_dot = NULL;
    sys_state->objectDestroy((XglLinePattern*)xgl_lpat_center);
    xgl_lpat_center = NULL;
    sys_state->objectDestroy((XglLinePattern*)xgl_lpat_phantom);
    xgl_lpat_phantom = NULL;
    sys_state->objectDestroy((XglMarker*)xgl_marker_dot);
    xgl_marker_dot = NULL;
    sys_state->objectDestroy((XglMarker*)xgl_marker_plus);
    xgl_marker_plus = NULL;
    sys_state->objectDestroy((XglMarker*)xgl_marker_asterisk);
    xgl_marker_asterisk = NULL;
    sys_state->objectDestroy((XglMarker*)xgl_marker_circle);
    xgl_marker_circle = NULL;
    sys_state->objectDestroy((XglMarker*)xgl_marker_cross);
    xgl_marker_cross = NULL;
    sys_state->objectDestroy((XglMarker*)xgl_marker_square);
    xgl_marker_square = NULL;
    sys_state->objectDestroy((XglMarker*)xgl_marker_bowtie_ne);
    xgl_marker_bowtie_ne = NULL;
    sys_state->objectDestroy((XglMarker*)xgl_marker_bowtie_nw);
    xgl_marker_bowtie_nw = NULL;
    sys_state->objectDestroy((XglRasterMem*)xgl_fpat_hatch_horiz);
    xgl_fpat_hatch_horiz = NULL;
    sys_state->objectDestroy((XglRasterMem*)xgl_fpat_hatch_vert);
    xgl_fpat_hatch_vert = NULL;
    sys_state->objectDestroy((XglRasterMem*)xgl_fpat_hatch_diag_45);
    xgl_fpat_hatch_diag_45 = NULL;
    sys_state->objectDestroy((XglRasterMem*)xgl_fpat_hatch_diag_135);
    xgl_fpat_hatch_diag_135 = NULL;
    sys_state->objectDestroy((XglRasterMem*)xgl_fpat_hatch_grid_r);
    xgl_fpat_hatch_grid_r = NULL;
    sys_state->objectDestroy((XglRasterMem*)xgl_fpat_hatch_grid_d);
    xgl_fpat_hatch_grid_d = NULL;
    sys_state->objectDestroy((XglRasterMem*)xgl_fpat_hatch_horiz_dbl);
    xgl_fpat_hatch_horiz_dbl = NULL;
    sys_state->objectDestroy((XglRasterMem*)xgl_fpat_hatch_vert_dbl);
    xgl_fpat_hatch_vert_dbl = NULL;
    sys_state->objectDestroy((XglRasterMem*)xgl_fpat_hatch_diag_45_dbl);
    xgl_fpat_hatch_diag_45_dbl = NULL;
    sys_state->objectDestroy((XglRasterMem*)xgl_fpat_hatch_diag_135_dbl);
    xgl_fpat_hatch_diag_135_dbl = NULL;
    sys_state->objectDestroy((XglRasterMem*)xgl_fpat_hatch_grid_r_dbl);
    xgl_fpat_hatch_grid_r_dbl = NULL;
    sys_state->objectDestroy((XglRasterMem*)xgl_fpat_hatch_grid_d_dbl);
    xgl_fpat_hatch_grid_d_dbl = NULL;

    XGLI_DELETE(sys_state);

    // destroy globalState, all dpLib and swpLib will be destroyed 
    // during this time
    // Should only destroy GlobalState object when no more system state
    // left in MT/P world
    XGLI_DELETE(XglSysState::globalState); 
}


  ///////////////////
  // xgl_inquire() //
  ///////////////////

Xgl_inquire* XglSysState::inquire(Xgl_obj_desc* desc)
{
    // TODO: move here a lot of stuff done in the XglGlobalState inquire
    return globalState->inquire(desc);
}


  /////////////////////////
  // xgl_object_create() //
  /////////////////////////

XglCmap* XglSysState::createCmap()
{
    TRACE("XglSysState::createCmap");

    XglCmap* new_cmap = new XglCmap(this);
    addObject(new_cmap);
    return new_cmap;    
}

XglContext3d* XglSysState::createContext3d()
{
    TRACE("XglSysState::createContext3d");

    XglContext3d* new_ctx = new XglContext3d(this);
    addObject(new_ctx);
    return new_ctx;    
}

XglContext2d* XglSysState::createContext2d()
{
    TRACE("XglSysState::createContext2d");

    XglContext2d* new_ctx = new XglContext2d(this);
    addObject(new_ctx);
    return new_ctx;    
}

XglDmapTexture* XglSysState::createDmapTexture()
{
    TRACE("XglSysState::createDmapTexture");

    XglDmapTexture* new_dmap = new XglDmapTexture(this);
    addObject(new_dmap);
    return new_dmap;    
}

XglGcache* XglSysState::createGcache()
{
    TRACE("XglSysState::createGcache");

    XglGcache* new_gcache = new XglGcache(this);
    addObject(new_gcache);
    return new_gcache;    
}

XglLight* XglSysState::createLight()
{
    TRACE("XglSysState::createLight");

    XglLight* new_light = new XglLight(this);
    addObject(new_light);
    return new_light;    
}

XglLinePattern* XglSysState::createLinePattern()
{
    TRACE("XglSysState::createLinePattern");

    XglLinePattern* new_line_pattern = new XglLinePattern(this);
    addObject(new_line_pattern);
    return new_line_pattern;    
}

XglMarker* XglSysState::createMarker()
{
    TRACE("XglSysState::createMarker");

    XglMarker* new_marker = new XglMarker(this);
    addObject(new_marker);
    return new_marker;    
}

XglRasterMem* XglSysState::createRasterMem(Xgl_obj_desc* desc)
{
    TRACE("XglSysState::createRasterMem");
 
    XglRasterMem* new_mem_ras = new XglRasterMem(this, desc);
    if (new_mem_ras) {
        // TODO : error processing is now being done in wrapper, should 
        // be moved down here. 
        // The following is required since XglRasterMem() might fail if 
        // e.g mem pipeline is not found. This should be changed to a more
        // general way of handling constructor failures when it is 
        // implemented
        if (!(new_mem_ras->getDpDev()))
	    return NULL;
    }
    addObject(new_mem_ras);
    return new_mem_ras;
}

XglRasterWin* XglSysState::createRasterWin(Xgl_obj_desc* desc)
{
    TRACE("XglSysState::createRasterWin");
 
    if (desc && desc->win_ras.desc) {
	XglRasterWin* new_win_ras = new XglRasterWin(this, desc);
	if (new_win_ras) {
	  // TODO : error processing is now being done in wrapper, should 
	  // be moved down here. 
	  // The following is required since XglRasterWin() might fail if 
	  // e.g device pipeline is not found. This should be changed to a more
	  // general way of handling constructor failures when it is 
	  // implemented
	  if (!(new_win_ras->getDpDev()))
	      return NULL;
	}
	addObject(new_win_ras);
	return new_win_ras;
    } else {
	// error message reported in WrapApi.cc
        return NULL;
    }
}

XglSfont* XglSysState::createSfont(Xgl_obj_desc* desc)
{
    TRACE("XglSysState::createSfont");
 
    XglSfont* new_sfont = new XglSfont(this, desc);
    if (new_sfont) {
        if (desc->sfont_name && desc->sfont_name[0] != '\0' &&
	    !(new_sfont->getIsFontLoaded())) 
	    return NULL;
    }
    addObject(new_sfont);
    return new_sfont;
}

XglMipMapTexture* XglSysState::createMipMapTexture()
{
    TRACE("XglSysState::createMipMapTexture");
 
    XglMipMapTexture* new_tmap = new XglMipMapTexture(this);
    addObject(new_tmap);
    return new_tmap;
}


XglTransform* XglSysState::createTransform()
{
    TRACE("XglSysState::createTransform");
 
    XglTransform* new_transform = new XglTransform(this);
    addObject(new_transform);
    return new_transform;
}


  //////////////////////////
  // xgl_object_destroy() //
  //////////////////////////

void XglSysState::objectDestroy(XglObject* obj)
{
    TRACE("XglSysState::objectDestroy");    

    Xgl_obj_type obj_type;

    obj_type = obj->getObjType();
 
    if (obj_type==XGL_WIN_RAS ||
        obj_type==XGL_MEM_RAS ||
        obj_type==XGL_CGM_DEV) {

        removeObject(deviceList,obj);
        TRACE("\tremove device");
    }
    else {
        removeObject(nonDevList,obj);
        TRACE("\tremove non-device");
    }
}


  ///////////////////
  // Get functions //
  ///////////////////

void XglSysState::getErrorInfo(Xgl_error_info& info) const
{
    Xgl_error_info*	sys_st_info;

    if (sys_st_info = curError->errorInfo) {
	info.type     = sys_st_info->type;
	info.category = sys_st_info->category;
	info.id       = sys_st_info->id;
	info.msg      = sys_st_info->msg;
	info.cur_op   = sys_st_info->cur_op;
	info.cur_obj  = sys_st_info->cur_obj;
	info.operand1 = sys_st_info->operand1;
	info.operand2 = sys_st_info->operand2;
    } else {
	info.id       = NULL;
	info.msg      = NULL;
	info.cur_op   = NULL;
	info.cur_obj  = NULL;
	info.operand1 = NULL;
	info.operand2 = NULL;
    }
}


  ///////////////////
  // Set functions //
  ///////////////////

void XglSysState::setErrorNotificationFunc(Xgl_sgn32(*errorFunc)(Xgl_sys_state))
{
    if (errorDetection) {
        if (errorFunc == NULL) {
            XGLI_DI_ERROR(this, "di-102", XGL_SYS_STATE,
                          "XGL_SYS_ST_ERROR_NOTIFICATION_FUNCTION", NULL);
            return;
        }
    }  

    curError->setErrorNotificationFunc(errorFunc);
}


void XglSysState::setSfontDirectory(char* sfont_directory)
{
    if (errorDetection) {
	if (sfont_directory == NULL) {
	    XGLI_DI_ERROR(this, "di-102", XGL_SYS_STATE,
			  "XGL_SYS_ST_SFONT_DIRECTORY", NULL);
        return;
	}
    }

    XGLI_DELETE_ARRAY(sfontDirectory);
    if ((sfontDirectory = new char[strlen(sfont_directory)+1]) == NULL) {
	XGLI_DI_ERROR(this, "di-1", XGL_SYS_STATE, NULL, NULL);
	return;
    }
    strcpy(sfontDirectory, sfont_directory);
}


  //////////////////////////////////////////
  // Top-level error reporting functions: //
  //    These are the ones that the       //
  //    developer will call.              //
  //////////////////////////////////////////


void XglSysState::reportError(char* srcFile, int lineNo, Xgl_error_type type,
                              Xgl_error_category category,
                              char* errorId, Xgl_obj_type objType,
                              char* op1, char* op2)
{
    char         *obj_name;
    char         e_file[20];
    XglError*    error;
    XglSysState* sys_state;

    obj_name = createObjName(objType);
    createErrorFilename(errorId, e_file);
 
    if (this == NULL) {
        // TODO : a check for global state etc. as is done in reportDiError
        // should probably be done here as well
        sys_state = XglSysState::getGlobalState()->getSysState();
        if (sys_state == NULL) {

            error = XglError::newError();
            error->setErrorFields(srcFile, lineNo, type, category, errorId,
                                  obj_name, op1, op2, e_file);

            error->sysStateError();
            return;
        }
        else {
            error = sys_state->getCurError();
        }
    }
    else {
        sys_state = this;
        error = curError;
    }

    error->setErrorFields(srcFile, lineNo, type, category, errorId,
                             obj_name, op1, op2, e_file);
    error->errorHandler(sys_state);
}
 

void XglSysState::reportDiError(char* srcFile, int lineNo, char* errorId,
                                Xgl_obj_type objType, char* op1, char* op2)
{                                  
    char                *obj_name;
    char                e_file[20];
    Xgl_error_type      type;
    Xgl_error_category  category;
 
    if (this == NULL) {
        XglSysState* sys_state = (XglSysState *)NULL;
	XglGlobalState * global_state = XglSysState::getGlobalState();

	if (global_state)
	    sys_state = global_state->getSysState();	
        if (global_state == NULL || sys_state == NULL) {
	    // System or global state really does'nt exist (as opposed to 
	    // just not being available which the previous assignment solves)
            
	    XglError * error;
    
	    obj_name  = createObjName(objType);
	    createErrorFilename(errorId, e_file);
	    type     = createDiErrorType(errorId);
	    category = createDiErrorCategory(errorId);
	    // TODO : use a constructor instead of a special creation func
	    error = XglError::newError();
            error->setErrorFields(srcFile, lineNo, type, category, errorId,
                                  obj_name, op1, op2, e_file);
            error->sysStateError();
            return;
        }
        else {
            sys_state->reportDiError(srcFile, lineNo, errorId, objType,
                                     op1, op2);
        }
        return;
    }

    obj_name  = createObjName(objType);
    createErrorFilename(errorId, e_file);
    type     = createDiErrorType(errorId);
    category = createDiErrorCategory(errorId);
 
    curError->setErrorFields(srcFile, lineNo, type, category, errorId,
                             obj_name, op1, op2, e_file);
 
    curError->errorHandler(this);
}


  ////////////////////////
  // Internal Functions //
  ////////////////////////


  // Creation of predefined objects

Xgl_boolean XglSysState::createPredefinedObjects()
{
    Xgl_usgn32 index; // we always need an index for this or that ...

    //
    // Let's do the Line Patterns first !-)
    //

    XglLinePattern* lpat_dashed;
    XglLinePattern* lpat_dotted;
    XglLinePattern* lpat_dashed_dotted;
    XglLinePattern* lpat_dash_dot_dotted;
    XglLinePattern* lpat_long_dashed;
    XglLinePattern* lpat_cgm_dotted;
    XglLinePattern* lpat_cgm_dashed;
    XglLinePattern* lpat_dash_dot;
    XglLinePattern* lpat_center;
    XglLinePattern* lpat_phantom;

    // Create the Line Patterns
    lpat_dashed          = createLinePattern();
    lpat_dotted          = createLinePattern();
    lpat_dashed_dotted   = createLinePattern();
    lpat_dash_dot_dotted = createLinePattern();
    lpat_long_dashed     = createLinePattern();
    lpat_cgm_dotted      = createLinePattern();
    lpat_cgm_dashed      = createLinePattern();
    lpat_dash_dot        = createLinePattern();
    lpat_center          = createLinePattern();
    lpat_phantom         = createLinePattern();

    if (!lpat_dashed          ||
        !lpat_dotted          ||
        !lpat_dashed_dotted   ||
        !lpat_dash_dot_dotted ||
        !lpat_long_dashed     ||
        !lpat_cgm_dotted      ||
        !lpat_cgm_dashed      ||
        !lpat_dash_dot        ||
        !lpat_center          ||
        !lpat_phantom ) {
        // TODO: error processing
        // should we XGLI_DELETE(everything created) ???
        return FALSE; // failure
    }

    // Build the correct predefined Line Patterns
    float f[8];

    // Dashed
    f[0] = 5; f[1] = 3;
    lpat_dashed->setDataSize(2);
    lpat_dashed->setData((void*)f);
    lpat_dashed->setReadOnly(TRUE);
    xgl_lpat_dashed = (Xgl_lpat)lpat_dashed;

    // Dotted
    f[0] = 2; f[1] = 2;
    lpat_dotted->setDataSize(2);
    lpat_dotted->setData((void*)f);
    lpat_dotted->setReadOnly(TRUE);
    xgl_lpat_dotted = (Xgl_lpat)lpat_dotted;

    // Dashed-dotted
    f[0] = 6; f[1] = 2; f[2] = 2; f[3] = 2; f[4] = 2; f[5] = 2;
    lpat_dashed_dotted->setDataSize(6);
    lpat_dashed_dotted->setData((void*)f);
    lpat_dashed_dotted->setReadOnly(TRUE);
    xgl_lpat_dashed_dotted = (Xgl_lpat)lpat_dashed_dotted;

    // Dash-dot-dotted
    f[0] = 9; f[1] = 3; f[2] = 1; f[3] = 3;
    f[4] = 1; f[5] = 3, f[6] = 1; f[7] = 3;
    lpat_dash_dot_dotted->setDataSize(8);
    lpat_dash_dot_dotted->setData((void*)f);
    lpat_dash_dot_dotted->setReadOnly(TRUE);
    xgl_lpat_dash_dot_dotted = (Xgl_lpat)lpat_dash_dot_dotted;

    // Long dashed
    f[0] = 13; f[1] = 7;
    lpat_long_dashed->setDataSize(2);
    lpat_long_dashed->setData((void*)f);
    lpat_long_dashed->setReadOnly(TRUE);
    xgl_lpat_long_dashed = (Xgl_lpat)lpat_long_dashed;

    // CGM dotted
    f[0] = 1; f[1] = 5;
    lpat_cgm_dotted->setDataSize(2);
    lpat_cgm_dotted->setData((void*)f);
    lpat_cgm_dotted->setReadOnly(TRUE);
    xgl_lpat_cgm_dotted = (Xgl_lpat)lpat_cgm_dotted;

    // CGM dashed
    f[0] = 7; f[1] = 7;
    lpat_cgm_dashed->setDataSize(2);
    lpat_cgm_dashed->setData((void*)f);
    lpat_cgm_dashed->setReadOnly(TRUE);
    xgl_lpat_cgm_dashed = (Xgl_lpat)lpat_cgm_dashed;

    // Dash-dot
    f[0] = 7; f[1] = 3; f[2] = 1; f[3] = 3;
    lpat_dash_dot->setDataSize(4);
    lpat_dash_dot->setData((void*)f);
    lpat_dash_dot->setReadOnly(TRUE);
    xgl_lpat_dash_dot = (Xgl_lpat)lpat_dash_dot;

    // Center
    f[0] = 100; f[1] = 5; f[2] = 7; f[3] = 5;
    lpat_center->setDataSize(4);
    lpat_center->setData((void*)f);
    lpat_center->setReadOnly(TRUE);
    xgl_lpat_center = (Xgl_lpat)lpat_center;

    // Phantom
    f[0] = 65; f[1] = 5; f[2] = 7; f[3] = 5; f[4] = 7; f[5] = 5;
    lpat_phantom->setDataSize(6);
    lpat_phantom->setData((void*)f);
    lpat_phantom->setReadOnly(TRUE);
    xgl_lpat_phantom = (Xgl_lpat)lpat_phantom;

    //
    // Let's do the predefined Markers now!-)
    //

    XglMarker*      marker_dot;
    XglMarker*      marker_plus;
    XglMarker*      marker_asterisk;
    XglMarker*      marker_circle;
    XglMarker*      marker_cross;
    XglMarker*      marker_square;
    XglMarker*      marker_bowtie_ne;
    XglMarker*      marker_bowtie_nw;

    // Create the Markers
    marker_dot       = createMarker();
    marker_plus      = createMarker();
    marker_asterisk  = createMarker();
    marker_circle    = createMarker();
    marker_cross     = createMarker();
    marker_square    = createMarker();
    marker_bowtie_ne = createMarker();
    marker_bowtie_nw = createMarker();

    if (!marker_dot       ||
        !marker_plus      ||
        !marker_asterisk  ||
        !marker_circle    ||
        !marker_cross     ||
        !marker_square    ||
        !marker_bowtie_ne ||
        !marker_bowtie_nw ) {
        // TODO: error processing
        // should we XGLI_DELETE(everything created) ???
        return FALSE; // failure
    }

    // Build the correct predefined Markers

    // common initialization
#define MARKER_MAX_NUM_PT_LIST 4
    Xgl_pt_list      mk_pl_list[MARKER_MAX_NUM_PT_LIST];
    Xgl_pt_list_list mk_pt_list_list;

    for(index=0; index <MARKER_MAX_NUM_PT_LIST; index++) {
        mk_pl_list[index].pt_type = XGL_PT_F2D;
        mk_pl_list[index].bbox    = NULL;
    }
    mk_pt_list_list.bbox = NULL;
    mk_pt_list_list.pt_lists = mk_pl_list;
#undef MARKER_MAX_NUM_PT_LIST

    // Dot
    static Xgl_pt_f2d xgli_dot[2] = {{0.0, 0.0}, {0.0, 0.0}};
    mk_pt_list_list.num_pt_lists = 1;
    mk_pl_list[0].num_pts = 2;
    mk_pl_list[0].pts.f2d = xgli_dot;
    marker_dot->setDescription(mk_pt_list_list);
    marker_dot->setReadOnly(TRUE);
    xgl_marker_dot = (Xgl_marker)marker_dot;

    // Plus
    static Xgl_pt_f2d xgli_plus[4] = {{-0.5, 0.0}, {0.5, 0.0},
                                      {0.0, -0.5}, {0.0, 0.5}};
    mk_pt_list_list.num_pt_lists = 2;
    mk_pl_list[0].num_pts = 2;
    mk_pl_list[0].pts.f2d = xgli_plus;
    mk_pl_list[1].num_pts = 2;
    mk_pl_list[1].pts.f2d = xgli_plus + 2;
    marker_plus->setDescription(mk_pt_list_list);
    marker_plus->setReadOnly(TRUE);
    xgl_marker_plus = (Xgl_marker)marker_plus;

    // Asterisk
    static Xgl_pt_f2d xgli_asterisk[8] = {{-0.5,  0.0}, {0.5,  0.0},
                                          { 0.0, -0.5}, {0.0,  0.5},
                                          {-0.4,  0.4}, {0.4, -0.4},
                                          {-0.4, -0.4}, {0.4,  0.4}};
    mk_pt_list_list.num_pt_lists = 4;
    mk_pl_list[0].num_pts = 2;
    mk_pl_list[0].pts.f2d = xgli_asterisk;
    mk_pl_list[1].num_pts = 2;
    mk_pl_list[1].pts.f2d = xgli_asterisk + 2;
    mk_pl_list[2].num_pts = 2;
    mk_pl_list[2].pts.f2d = xgli_asterisk + 4;
    mk_pl_list[3].num_pts = 2;
    mk_pl_list[3].pts.f2d = xgli_asterisk + 6;
    marker_asterisk->setDescription(mk_pt_list_list);
    marker_asterisk->setReadOnly(TRUE);
    xgl_marker_asterisk = (Xgl_marker)marker_asterisk;

    // Circle
    static Xgl_pt_f2d xgli_circle[9] = {{0.0, -0.5},
                                        { 0.353553391, -0.353553391},
                                        { 0.5        ,  0.0},
                                        { 0.353553391,  0.353553391},
                                        { 0.0        ,  0.5},
                                        {-0.353553391,  0.353553391},
                                        {-0.5        ,  0.0},
                                        {-0.353553391, -0.353553391},
                                        {0.0         , -0.5}};
    mk_pt_list_list.num_pt_lists = 1;
    mk_pl_list[0].num_pts = 9;
    mk_pl_list[0].pts.f2d = xgli_circle;
    marker_circle->setDescription(mk_pt_list_list);
    marker_circle->setReadOnly(TRUE);
    xgl_marker_circle = (Xgl_marker)marker_circle;

    // Cross
    static Xgl_pt_f2d xgli_cross[4] = {{ 0.4, -0.4}, {-0.4,  0.4},
                                       {-0.4, -0.4}, { 0.4, 0.4}};
    mk_pt_list_list.num_pt_lists = 2;
    mk_pl_list[0].num_pts = 2;
    mk_pl_list[0].pts.f2d = xgli_cross;
    mk_pl_list[1].num_pts = 2;
    mk_pl_list[1].pts.f2d = xgli_cross + 2;
    marker_cross->setDescription(mk_pt_list_list);
    marker_cross->setReadOnly(TRUE);
    xgl_marker_cross = (Xgl_marker)marker_cross;

    // Square
    static Xgl_pt_f2d xgli_square[5] = {{-0.5,-0.5},
                                        { 0.5,-0.5},
                                        { 0.5, 0.5},
                                        {-0.5, 0.5},
                                        {-0.5,-0.5}};
    mk_pt_list_list.num_pt_lists = 1;
    mk_pl_list[0].num_pts = 5;
    mk_pl_list[0].pts.f2d = xgli_square;
    marker_square->setDescription(mk_pt_list_list);
    marker_square->setReadOnly(TRUE);
    xgl_marker_square = (Xgl_marker)marker_square;

    // Bowtie north-east
    static Xgl_pt_f2d xgli_bowtie_ne[7] = {{ 0.0,-0.5},
                                           { 0.5,-0.5},
                                           { 0.5, 0.0},
                                           {-0.5, 0.0},
                                           {-0.5, 0.5},
                                           { 0.0, 0.5},
                                           { 0.0,-0.5}};
    mk_pt_list_list.num_pt_lists = 1;
    mk_pl_list[0].num_pts = 7;
    mk_pl_list[0].pts.f2d = xgli_bowtie_ne;
    marker_bowtie_ne->setDescription(mk_pt_list_list);
    marker_bowtie_ne->setReadOnly(TRUE);
    xgl_marker_bowtie_ne = (Xgl_marker)marker_bowtie_ne;

    // Bowtie north-west
    static Xgl_pt_f2d xgli_bowtie_nw[7] = {{-0.5,-0.5},
                                           { 0.0,-0.5},
                                           { 0.0, 0.5},
                                           { 0.5, 0.5},
                                           { 0.5, 0.0},
                                           {-0.5, 0.0},
                                           {-0.5,-0.5}};
    mk_pt_list_list.num_pt_lists = 1;
    mk_pl_list[0].num_pts = 7;
    mk_pl_list[0].pts.f2d = xgli_bowtie_nw;
    marker_bowtie_nw->setDescription(mk_pt_list_list);
    marker_bowtie_nw->setReadOnly(TRUE);
    xgl_marker_bowtie_nw = (Xgl_marker)marker_bowtie_nw;

    //
    // Let's do the predefined Fill Patterns now!-)
    // (memory rasters)

    XglRasterMem*   fpat_hatch_horiz;
    XglRasterMem*   fpat_hatch_vert;
    XglRasterMem*   fpat_hatch_diag_45;
    XglRasterMem*   fpat_hatch_diag_135;
    XglRasterMem*   fpat_hatch_grid_r;
    XglRasterMem*   fpat_hatch_grid_d;
    XglRasterMem*   fpat_hatch_horiz_dbl;
    XglRasterMem*   fpat_hatch_vert_dbl;
    XglRasterMem*   fpat_hatch_diag_45_dbl;
    XglRasterMem*   fpat_hatch_diag_135_dbl;
    XglRasterMem*   fpat_hatch_grid_r_dbl;
    XglRasterMem*   fpat_hatch_grid_d_dbl;

    // Create the predefined Fill Patterns
    fpat_hatch_horiz        = createRasterMem();
    
    // It is possible that mem pipeline was'nt found. So no point in
    // trying to load it again and again. So check this one now to see
    // if it was created
    if (!fpat_hatch_horiz)
        return FALSE;
    fpat_hatch_vert         = createRasterMem();
    fpat_hatch_diag_45      = createRasterMem();
    fpat_hatch_diag_135     = createRasterMem();
    fpat_hatch_grid_r       = createRasterMem();
    fpat_hatch_grid_d       = createRasterMem();
    fpat_hatch_horiz_dbl    = createRasterMem();
    fpat_hatch_vert_dbl     = createRasterMem();
    fpat_hatch_diag_45_dbl  = createRasterMem();
    fpat_hatch_diag_135_dbl = createRasterMem();
    fpat_hatch_grid_r_dbl   = createRasterMem();
    fpat_hatch_grid_d_dbl   = createRasterMem();

    if ( !fpat_hatch_horiz        ||
         !fpat_hatch_vert         ||
         !fpat_hatch_diag_45      ||
         !fpat_hatch_diag_135     ||
         !fpat_hatch_grid_r       ||
         !fpat_hatch_grid_d       ||
         !fpat_hatch_horiz_dbl    ||
         !fpat_hatch_vert_dbl     ||
         !fpat_hatch_diag_45_dbl  ||
         !fpat_hatch_diag_135_dbl ||
         !fpat_hatch_grid_r_dbl   ||
         !fpat_hatch_grid_d_dbl   ) {
        // TODO: error processing
        // should we XGLI_DELETE(everything created) ???
        return FALSE; // failure
    }

    // Build the correct predefined Fill Patterns

    Xgl_usgn16 hatch_horiz[] = {
	0xFFFF,0x0000,0x0000,0x0000,0xFFFF,0x0000,0x0000,0x0000,
	0xFFFF,0x0000,0x0000,0x0000,0xFFFF,0x0000,0x0000,0x0000
    };

    Xgl_usgn16 hatch_vert[] = {
	0x8888,0x8888,0x8888,0x8888,0x8888,0x8888,0x8888,0x8888,
	0x8888,0x8888,0x8888,0x8888,0x8888,0x8888,0x8888,0x8888
    };
    Xgl_usgn16 hatch_n_diag[] = {
	0x8080,0x4040,0x2020,0x1010,0x0808,0x0404,0x0202,0x0101,
	0x8080,0x4040,0x2020,0x1010,0x0808,0x0404,0x0202,0x0101
    };
    Xgl_usgn16 hatch_p_diag[] = {
	0x0101,0x0202,0x0404,0x0808,0x1010,0x2020,0x4040,0x8080,
	0x0101,0x0202,0x0404,0x0808,0x1010,0x2020,0x4040,0x8080
    };
    Xgl_usgn16 hatch_grid[] = {
	0xFFFF,0x8888,0x8888,0x8888,0xFFFF,0x8888,0x8888,0x8888,
	0xFFFF,0x8888,0x8888,0x8888,0xFFFF,0x8888,0x8888,0x8888
    };
    Xgl_usgn16 hatch_diag_grid[] = {
	0x8181,0x4242,0x2424,0x1818,0x1818,0x2424,0x4242,0x8181,
	0x8181,0x4242,0x2424,0x1818,0x1818,0x2424,0x4242,0x8181
    };
    Xgl_usgn16 hatch_horiz_dbl[] = {
	0x0000,0x0000,0xFFFF,0x0000,0x0000,0x0000,0x0000,0x0000,
	0x0000,0x0000,0xFFFF,0x0000,0x0000,0x0000,0x0000,0x0000
    };
    Xgl_usgn16 hatch_vert_dbl[] = {
	0x2020,0x2020,0x2020,0x2020,0x2020,0x2020,0x2020,0x2020,
	0x2020,0x2020,0x2020,0x2020,0x2020,0x2020,0x2020,0x2020
    };
    Xgl_usgn16 hatch_n_diag_dbl[] = {
	0x0008,0x0004,0x0002,0x0001,0x8000,0x4000,0x2000,0x1000,
	0x0800,0x0400,0x0200,0x0100,0x0080,0x0040,0x0020,0x0010
    };
    Xgl_usgn16 hatch_p_diag_dbl[] = {
	0x0010,0x0020,0x0040,0x0080,0x0100,0x0200,0x0400,0x0800,
	0x1000,0x2000,0x4000,0x8000,0x0001,0x0002,0x0004,0x0008
    };
    Xgl_usgn16 hatch_grid_dbl[] = {
	0x2020,0x2020,0xFFFF,0x2020,0x2020,0x2020,0x2020,0x2020,
	0x2020,0x2020,0xFFFF,0x2020,0x2020,0x2020,0x2020,0x2020
    };
    Xgl_usgn16 hatch_diag_grid_dbl[] = {
	0x0018,0x0024,0x0042,0x0081,0x8100,0x4200,0x2400,0x1800,
	0x1800,0x2400,0x4200,0x8100,0x0081,0x0042,0x0024,0x0018
    };

    Xgl_usgn16*    image_buffer_addr;

    // TODO: raster_memory->setReadOnly(TRUE);
    // TODO: could we avoid the 3 malloc() in a row !!!
#define INIT_RAS_MEM(api_ras_mem, int_ras_mem, pattern)                    \
    {                                                                      \
        int_ras_mem->setDepth(1);                                          \
        int_ras_mem->setHeight(16);                                        \
        int_ras_mem->setWidth(16);                                         \
        image_buffer_addr = (Xgl_usgn16*)int_ras_mem->getImageBufferAddr();\
        for (index = 0; index < 16; index++) {                             \
            image_buffer_addr[index] = pattern[index];                     \
        }                                                                  \
        api_ras_mem = (Xgl_mem_ras)int_ras_mem;                            \
    }

    INIT_RAS_MEM(xgl_fpat_hatch_horiz, fpat_hatch_horiz, hatch_horiz);
    INIT_RAS_MEM(xgl_fpat_hatch_vert, fpat_hatch_vert, hatch_vert);
    INIT_RAS_MEM(xgl_fpat_hatch_diag_45, fpat_hatch_diag_45, hatch_p_diag);
    INIT_RAS_MEM(xgl_fpat_hatch_diag_135, fpat_hatch_diag_135, hatch_n_diag);
    INIT_RAS_MEM(xgl_fpat_hatch_grid_r, fpat_hatch_grid_r, hatch_grid);
    INIT_RAS_MEM(xgl_fpat_hatch_grid_d, fpat_hatch_grid_d, hatch_diag_grid);
    INIT_RAS_MEM(xgl_fpat_hatch_horiz_dbl, fpat_hatch_horiz_dbl, 
                 hatch_horiz_dbl);
    INIT_RAS_MEM(xgl_fpat_hatch_vert_dbl, fpat_hatch_vert_dbl,
                 hatch_vert_dbl);
    INIT_RAS_MEM(xgl_fpat_hatch_diag_45_dbl, fpat_hatch_diag_45_dbl, 
                 hatch_p_diag_dbl);
    INIT_RAS_MEM(xgl_fpat_hatch_diag_135_dbl, fpat_hatch_diag_135_dbl, 
                 hatch_n_diag_dbl);
    INIT_RAS_MEM(xgl_fpat_hatch_grid_r_dbl, fpat_hatch_grid_r_dbl, 
                 hatch_grid_dbl);
    INIT_RAS_MEM(xgl_fpat_hatch_grid_d_dbl, fpat_hatch_grid_d_dbl, 
                 hatch_diag_grid_dbl);

#undef INIT_RAS_MEM

    //
    // Let's do the Transforms used for temporary calculations by
    // the XglTransform code.
    //

    Xgli_trans_temp_d2d = createTransform();
    Xgli_trans_temp_d2d->clearNotifyUsers();
    Xgli_trans_temp_d2d->setDataType(XGL_DATA_DBL);
    Xgli_trans_temp_d2d->setDimension(XGL_TRANS_2D);
    Xgli_trans_temp_d3d = createTransform();
    Xgli_trans_temp_d3d->clearNotifyUsers();
    Xgli_trans_temp_d3d->setDataType(XGL_DATA_DBL);

    return TRUE; // success
}


  // Utilities used by reportError, reportDiError, etc.

char* XglSysState::createObjName(Xgl_obj_type objType)
{
    /*
     * Note: The cases in this switch must be kept in sync. with
     * the Xgl_obj_type enum in xgl.h.
     */ 
    switch (objType) {
	case XGL_OBJ:
	    return ("XGL_OBJ");
        case XGL_2D_CTX:
            return ("XGL_2D_CTX");
        case XGL_3D_CTX:
            return ("XGL_3D_CTX");
        case XGL_MEM_RAS:
            return ("XGL_MEM_RAS");
        case XGL_WIN_RAS:
            return ("XGL_WIN_RAS");
        case XGL_CGM_DEV:
            return ("XGL_CGM_DEV");
        case XGL_CMAP:
            return ("XGL_CMAP");
        case XGL_DMAP:
            return ("XGL_DMAP");
        case XGL_DMAP_TEXTURE:
            return ("XGL_DMAP_TEXTURE");
        case XGL_TRANS:
            return ("XGL_TRANS");
        case XGL_LIGHT:
            return ("XGL_LIGHT");
        case XGL_MARKER:
            return ("XGL_MARKER");
        case XGL_SFONT:
            return ("XGL_SFONT");
        case XGL_TEXTURE:
            return ("XGL_TEXTURE");
        case XGL_MIPMAP_TEXTURE:
            return ("XGL_MIPMAP_TEXTURE");
        case XGL_LPAT:
            return ("XGL_LPAT");
        case XGL_SYS_STATE:
            return ("XGL_SYS_STATE");
        case XGL_GCACHE:
            return ("XGL_GCACHE");
        default:
            return (dgettext("xgl", "Unknown Object"));
    }          
}
 

void XglSysState::createErrorFilename(char* errorId, char* filename)
{
    int         strLength, i, j;
 
    strcpy(filename, "xgl");
    strLength = strlen(errorId);
    for (i = 0, j = 3; i < strLength; i++, j++) {
        if (errorId[i] == '-')
            break;
        filename[j] = errorId[i];
    }
    filename[j] = NULL;
    if (!strncmp(filename, "xgldi", 5))
        strcpy(filename, "xgl");
}
 
 
Xgl_error_category XglSysState::createDiErrorCategory(char* errorId)
{
    int         strLength, i;
    int         errorNum = 0;   // default: bogus error number
 
    strLength = (strlen(errorId)) - 1;
    for (i = 0; i < strLength; i++) {
        if (errorId[i] == '-') {
            errorNum = atoi(&errorId[i+1]);
            break;
        }
    }    
 
    if (errorNum > XGLI_MAX_CATEGORIES)
        errorNum = XGLI_MAX_CATEGORIES;
 
    switch (diErrorCategories[errorNum]) {
        case SYSTEM:
        case NONE:
            return (XGL_ERROR_SYSTEM);
        case RESOURCE:
            return (XGL_ERROR_RESOURCE);
        case ARITH:
            return (XGL_ERROR_ARITHMETIC);
        case USER:
            return (XGL_ERROR_USER);
        case CONFIG:
            return (XGL_ERROR_CONFIGURATION);
        default:
            return (XGL_ERROR_SYSTEM);
    }          
}
 
 
Xgl_error_type XglSysState::createDiErrorType(char* errorId)
{
    int         strLength, i;
    int         errorNum = 0;   // default: bogus error number
 
    strLength = (strlen(errorId)) - 1;
    for (i = 0; i < strLength; i++) {
        if (errorId[i] == '-') {
            errorNum = atoi(&errorId[i+1]);
            break;
        }
    }
 
    if (errorNum < 100)
        return (XGL_ERROR_NONRECOVERABLE);
    else
        return (XGL_ERROR_RECOVERABLE);
}
 

#ifdef XGL_CORE

XglSysState::XglObjectList::~XglObjectList() 
{
    TRACE("XglSysState::XglObjectList::~XglObjectList");
 
    object->destroy();
}

#endif


void XglSysState::addObject(XglObject* obj)
{
    TRACE("XglSysState::addObject");

    XglObjectList* new_node = new XglObjectList(obj);

    Xgl_obj_type obj_type;

    obj_type = obj->getObjType();
  
    if (obj_type==XGL_WIN_RAS ||
        obj_type==XGL_MEM_RAS ||
        obj_type==XGL_CGM_DEV) {

        new_node->next = deviceList;
        deviceList = new_node;
        TRACE("\tAdd device");
    }
    else {
        new_node->next = nonDevList;
        nonDevList = new_node;
        TRACE("\tAdd non-device");
    }
}


void XglSysState::removeObject(XglObjectList*& obj_list, XglObject*& obj)
{
    TRACE("XglSysState::removeObject");

    XglObjectList *curr_obj, *prev_obj;

    if (obj_list) {
        for (curr_obj=obj_list, prev_obj=curr_obj; curr_obj; 
            prev_obj=curr_obj, curr_obj=curr_obj->next) {
            if (curr_obj->object == obj) {
                if (curr_obj == obj_list) // obj is the first node
                    obj_list = curr_obj->next;
                else
                    prev_obj->next = curr_obj->next;
                delete curr_obj;	// call obj->destroy();
                return;
             }
        }

    }
    // If we are cleaning up, we once in a while do get objects
    // destroyed many times (default and private objects) so
    // we consider errors only the multiple destructions ordered
    // by the API
    if (cleaningUp == FALSE) {
        XGLI_DI_ERROR(this, "di-219", XGL_SYS_STATE, NULL, NULL);
    }
}


void XglSysState::rmCtxItf(XglContext* context)
{
    TRACE("XglSysState::rmCtxItf");

    for (XglObjectList* curr_dev=deviceList; curr_dev; curr_dev=curr_dev->next) 
        ((XglDevice*)curr_dev->object)->removeItfMgr(context); 
}
