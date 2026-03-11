/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident  "@(#)Error.cc 1.16     92/10/23 SMI"

#include <locale.h>
#include <stdlib.h>
#include <string.h>
#include <xgl/xgl.h>

#include "xgli/Error.h"
#include "xgli/GlobalState.h"
#include "xgli/SysState.h"

  //
  // Put in our own I18N functions for non-SVR4
  //
#ifdef _SOLARIS1
 
extern char * xgli_dgettext(char *, char *);
extern char * xgli_bindtextdomain(char *, unsigned char *);
extern char * xgli_textdomain(char *);
extern char * xgli_gettext(char *);
 
#define dgettext        xgli_dgettext
#define bindtextdomain  xgli_bindtextdomain
#define textdomain      xgli_textdomain
#define gettext         xgli_gettext
 
#endif
 
class XglSysState;

/////////////////////////////////////////////////////////////////////////////
// The following static variables are used by the error processing scheme. //
/////////////////////////////////////////////////////////////////////////////
static char     *xglFilename = "xgl";           // name of common error file
 
  // ASCII version of operator names
  //
  // NOTE: The order of this list must match the order of "Xgl_operator"
  // in xgl_ops.h.
  //
static char     *xglOpNames[] = {
    "xgl_open",
    "xgl_close",
    "xgl_object_create",
    "xgl_object_destroy",
    "xgl_object_set",
    "xgl_object_get",
    "xgl_context_post",
    "xgl_context_push",
    "xgl_context_pop",
    "xgl_context_new_frame",
    "xgl_context_get_pixel",
    "xgl_context_set_pixel",
    "xgl_context_set_multi_pixel",
    "xgl_context_set_pixel_row",
    "xgl_context_copy_raster",
    "xgl_context_copy_buffer",
    "xgl_context_accumulate",
    "xgl_context_clear_accumulation",
    "xgl_context_display_gcache",
    "xgl_context_update_model_trans",
    "xgl_context_check_bbox",
    "xgl_context_flush",
    "xgl_color_map_copy",
    "xgl_color_map_read",
    "xgl_color_map_write",
    "xgl_light_copy",
    "xgl_mipmap_texture_build",
    "xgl_transform_multiply",
    "xgl_transform_translate",
    "xgl_transform_scale",
    "xgl_transform_rotate",
    "xgl_transform_identity",
    "xgl_transform_copy",
    "xgl_transform_invert",
    "xgl_transform_transpose",
    "xgl_transform_point",
    "xgl_transform_point_list",
    "xgl_transform_write",
    "xgl_transform_write_specific",
    "xgl_transform_read",
    "xgl_window_raster_resize",
    "xgl_pick_get_identifiers",
    "xgl_pick_clear",
    "xgl_multimarker",
    "xgl_multipolyline",
    "xgl_nu_bspline_curve",
    "xgl_nurbs_curve",
    "xgl_multirectangle",
    "xgl_multiarc",
    "xgl_multicircle",
    "xgl_polygon",
    "xgl_multi_simple_polygon",
    "xgl_triangle_strip",
    "xgl_triangle_list",
    "xgl_quadrilateral_mesh",
    "xgl_nurbs_surface",
    "xgl_multi_elliptical_arc",
    "xgl_stroke_text",
    "xgl_stroke_text_extent",
    "xgl_image",
    "xgl_annotation_text",
    "xgl_inquire",
    "xgl_inquire_property",
    "xgl_gcache_multimarker",
    "xgl_gcache_multipolyline",
    "xgl_gcache_nu_bspline_curve",
    "xgl_gcache_nurbs_curve",
    "xgl_gcache_multirectangle",
    "xgl_gcache_multiarc",
    "xgl_gcache_multicircle",
    "xgl_gcache_polygon",
    "xgl_gcache_multi_simple_polygon",
    "xgl_gcache_triangle_strip",
    "xgl_gcache_triangle_list",
    "xgl_gcache_quadrilateral_mesh",
    "xgl_gcache_nurbs_surface",
    "xgl_gcache_multi_elliptical_arc",
    "xgl_gcache_stroke_text",
    "xgl_gcache_stroke_text_extent",
    "xgl_gcache_image",
    "xgl_gcache_annotation_text",

};


  //////////////////////////////
  // XglError -- Constructors //
  //////////////////////////////

XglError::XglError()
{
    errorPath           = NULL;
    errorFile           = xglFilename;
    errorSrcFilename    = NULL;
    errorLineNo         = NULL;
    errorType           = XGL_ERROR_NONRECOVERABLE;
    errorCategory       = XGL_ERROR_SYSTEM;
    errorId             = NULL;
    errorMsg            = NULL;
    errorOperator       = NULL;
    errorObjName        = NULL;
    errorOperand1       = NULL;
    errorOperand2       = NULL;
    currentFunc         = NULL;
    topFunc             = NULL;
    errorInfo           = NULL;
 
    TRACE("XglError::XglError");
}


  ///////////////////////////////
  // XglError -- Get Functions //
  ///////////////////////////////

const char* XglError::getErrorSrcFile() const
{
    return errorSrcFilename;
}


Xgl_error_type XglError::getErrorType() const
{
    return errorType;
}


Xgl_error_category XglError::getErrorCategory() const
{
    return errorCategory;
}


const char* XglError::getErrorId() const
{
    return errorId;
}


const char* XglError::getErrorMsg() const
{
    return errorMsg;
}


const char* XglError::getErrorOperator() const
{
    return errorOperator;
}


const char* XglError::getErrorObjName() const
{
    return errorObjName;
}


const char* XglError::getErrorOperand1() const
{
    return errorOperand1;
}


const char* XglError::getErrorOperand2() const
{
    return errorOperand2;
}


Xgl_sgn32 (*XglError::getErrorNotificationFunc())(Xgl_sys_state)
{
    currentFunc = topFunc;
    return(currentFunc->errorNotificationFunc);
}
 
 
Xgl_sgn32 (*XglError::getNextErrorNotificationFunc())(Xgl_sys_state)
{
    currentFunc = currentFunc->next;
    if (currentFunc) {
        return (currentFunc->errorNotificationFunc);
    } else {
        return ((Xgl_sgn32(*)(Xgl_sys_state)) NULL);
    }
}
 
 
  ///////////////////////////////
  // XglError -- Set Functions //
  ///////////////////////////////

void XglError::setErrorFields(char* srcFile,
                         int lineNo,
                         Xgl_error_type type,
                         Xgl_error_category category,
                         char* errId,
                         char* objType,
                         char* op1,
                         char* op2,
			 char* filename) {
    errorPath           = NULL;
    errorFile           = filename;
    errorSrcFilename    = srcFile;
    errorLineNo         = lineNo;
    errorType           = type;
    errorCategory       = category;
    errorId             = errId;
    errorMsg            = NULL;
    errorOperator       = NULL;
    errorObjName        = objType;
    errorOperand1       = op1;
    errorOperand2       = op2;
//    currentFunc               = NULL;
//    topFunc           = NULL;
 
    errorPathInit();
 
    TRACE("XglError::setErrorFields");
}
 
 
void XglError::setErrorNotificationFunc(Xgl_sgn32(*errorFunc)(Xgl_sys_state))
{
    TRACE("XglError::setErrorNotificationFunc");
 
    XglFunc     *func = topFunc;
    XglFunc     *nextFunc;
 
    while (func) {
        nextFunc = func->next;
        delete func;
        func = nextFunc;
    }
    topFunc = currentFunc = (XglFunc*) NULL;
 
    addErrorNotificationFunc(errorFunc);
}
 
 
void XglError::addErrorNotificationFunc(Xgl_sgn32(*errorFunc)(Xgl_sys_state))
{
    TRACE("XglError::addErrorNotificationFunc");

    XglFunc*    func = topFunc;

    if (errorFunc != NULL) {
        func = new XglFunc(errorFunc, topFunc);
        topFunc = func;
        currentFunc = func;
    }
}


  //////////////////////////////////////////
  // XglError -- Other external functions //
  //////////////////////////////////////////

  // ===> sysStateError:
  //        Use this when you must report an error before
  //        a System State has been created.
  //
void XglError::sysStateError()
{
    TRACE("XglError::noSysStateError");

    char        message[MAXNAMLEN];
    char        object[MAXNAMLEN];
    char        operand1[MAXNAMLEN];
    char        operand2[MAXNAMLEN];
    char	filename[MAXNAMLEN];

    int         strLength, i, j;

    strcpy(filename, "xgl");
    strLength = strlen(XglError::errorId);
    for (i = 0, j = 3; i < strLength; i++, j++) {
        if (errorId[i] == '-')
            break;
        filename[j] = errorId[i];
    }
    filename[j] = NULL;
    if (!strncmp(filename, "xgldi", 5))
        strcpy(filename, "xgl");
    else if (!strncmp(filename, "xglgx", 5))
        strcpy(filename, "xglSUNWcg6");
    else if (!strncmp(filename, "xglgs", 5))
        strcpy(filename, "xglSUNWcg12");

    errorFile = filename;

    errorPathInit();

    sprintf(message, dgettext(errorFile, "Error number %s: %s"),
                                errorId,
                                dgettext(errorFile, errorId));
    errorMsg = message;

    sprintf(object, dgettext(errorFile, "Object: %s"), "XGL_SYS_STATE");
    errorObjName = object;

    if (errorOperand1) {
        sprintf(operand1, dgettext(errorFile, "Operand: %s"), errorOperand1);
        errorOperand1 = operand1;
    } else
        errorOperand1 = NULL;
 
    if (errorOperand2) {
        sprintf(operand2, dgettext(errorFile, "Operand: %s"), errorOperand2);
        errorOperand2 = operand2;
    } else
        errorOperand2 = NULL;
  
    stuffInfo();
    noSysStateErrorNotification(errorInfo);
}
 

  // ===> newError: Allocate and return an XglError object.
  //
XglError* XglError::newError()
{
    return (new XglError);
}


  ////////////////////////////////////
  // XglError -- Internal Functions //
  ////////////////////////////////////

  // ===> errorPathInit: Initialize path to error file(s)
  //
  //        NOTE: this is different than 2.0 because we only
  //              save the path name and not the entire filename.
  //
void XglError::errorPathInit()
{
    const char        *xglHome;
    char        tempPath[MAXNAMLEN];
 
    TRACE("XglError::errorPathInit");
 
    xglHome = XglGlobalState::getXglHome();
    strcpy(tempPath, xglHome);
    strcat(tempPath, "/lib/locale");
#ifdef _SOLARIS1
    bindtextdomain(errorFile, (unsigned char*)tempPath);
#else
    bindtextdomain(errorFile, (const char*)tempPath);
#endif
    strcat(tempPath, "/");
    if (strcmp((setlocale(LC_MESSAGES, (char *)0)), "C") == 0) 
      setlocale(LC_MESSAGES, "en");
}
 


  // ===> stuffInfo: Fill the error struct
  //
void XglError::stuffInfo()
{
    if (!errorInfo)
        errorInfo = new Xgl_error_info;
 
    errorInfo->type = errorType;
    errorInfo->category = errorCategory;
    errorInfo->id = errorId;
    errorInfo->msg = errorMsg;
    if (errorOperator)
        errorInfo->cur_op = errorOperator;
    else
        errorInfo->cur_op = NULL;
    if (errorObjName)
        errorInfo->cur_obj = errorObjName;
    else
        errorInfo->cur_obj = NULL;
    if (errorOperand1)
        errorInfo->operand1 = errorOperand1;
    else
        errorInfo->operand1 = NULL;
    if (errorOperand2)
        errorInfo->operand2 = errorOperand2;
    else
        errorInfo->operand2 = NULL;
}
 
 
  // ===> defaultErrorNotification:
  //        Default error notification function (installed when
  //        system state is created).
  //
Xgl_sgn32 XglError::defaultErrorNotification(Xgl_sys_state sys_state)
{
    TRACE("XglError::defaultErrorNotification");
 
    XglSysState         *sysState = (XglSysState*)sys_state;
    Xgl_error_info      *error = sysState->curError->errorInfo;
 
#ifdef XGL_DBG
  //
  // Print error type
  //
    switch (error->type) {
      case XGL_ERROR_RECOVERABLE: {
        fprintf (stderr, "%s\n", "XGL_ERROR_RECOVERABLE");
        break;
      }  
      case XGL_ERROR_NONRECOVERABLE: {
        fprintf (stderr, "%s\n", "XGL_ERROR_NONRECOVERABLE");
        break;
      }  
    }
 
  //
  // Print error category
  //
    switch (error->category) {
      case XGL_ERROR_SYSTEM: {
        fprintf (stderr, "%s\n", "XGL_ERROR_SYSTEM");
        break;
      }  
      case XGL_ERROR_RESOURCE: {
        fprintf (stderr, "%s\n", "XGL_ERROR_RESOURCE");
        break;
      }  
      case XGL_ERROR_ARITHMETIC: {
        fprintf (stderr, "%s\n", "XGL_ERROR_ARITHMETIC");
        break;
      }  
      case XGL_ERROR_USER: {
        fprintf (stderr, "%s\n", "XGL_ERROR_USER");
        break;
      }  
      case XGL_ERROR_CONFIGURATION: {
        fprintf (stderr, "%s\n", "XGL_ERROR_CONFIGURATION");
        break;
      }
    }   
#endif
 
    fprintf (stderr, "%s\n", error->msg);
    if (error->cur_op) {
        fprintf (stderr, "%s\n", error->cur_op);
    }
    if (error->cur_obj) {
        fprintf (stderr, "%s\n", error->cur_obj);
    }
    if (error->operand1) {
        fprintf (stderr, "%s\n", error->operand1);
    }
    if (error->operand2) {
        fprintf (stderr, "%s\n", error->operand2);
    }
 
    return (TRUE);
}
 
 
  // ===> noSysStateErrorNotification:
  //        Error function called when system state creation fails.
  //
void XglError::noSysStateErrorNotification(Xgl_error_info *error)
{
    TRACE("XglError::noSysStateErrorNotification");
 
#ifdef XGL_DBG
  //
  // Print error type
  //
    switch (error->type) {
      case XGL_ERROR_RECOVERABLE: {
        fprintf (stderr, "%s\n", "XGL_ERROR_RECOVERABLE");
        break;
      } 
      case XGL_ERROR_NONRECOVERABLE: {
        fprintf (stderr, "%s\n", "XGL_ERROR_NONRECOVERABLE");
        break;
      } 
    }   
 
  //
  // Print error category
  //
    switch (error->category) {
      case XGL_ERROR_SYSTEM: {
        fprintf (stderr, "%s\n", "XGL_ERROR_SYSTEM");
        break;
      } 
      case XGL_ERROR_RESOURCE: {
        fprintf (stderr, "%s\n", "XGL_ERROR_RESOURCE");
        break;
      } 
      case XGL_ERROR_ARITHMETIC: {
        fprintf (stderr, "%s\n", "XGL_ERROR_ARITHMETIC");
        break;
      } 
      case XGL_ERROR_USER: {
        fprintf (stderr, "%s\n", "XGL_ERROR_USER");
        break;
      }
      case XGL_ERROR_CONFIGURATION: {
        fprintf (stderr, "%s\n", "XGL_ERROR_CONFIGURATION");
        break;
      }
    }   
#endif
 
    fprintf (stderr, "%s\n", error->msg);
    if (error->cur_obj) {
        fprintf (stderr, "%s\n", error->cur_obj);
    }
    if (error->operand1) {
        fprintf (stderr, "%s\n", error->operand1);
    }
    if (error->operand2) {
        fprintf (stderr, "%s\n", error->operand2);
    }
}


  // ===> errorHandler:
  //        Setup function for error notification function...
  //        this is what top-level error reporting functions call.
  //
void XglError::errorHandler(XglSysState* sysState)
{
    TRACE("XglError::errorHandler");
 
    char        message[MAXNAMLEN];
    char        oper[MAXNAMLEN];
    char        object[MAXNAMLEN];
    char        operand1[MAXNAMLEN];
    char        operand2[MAXNAMLEN];
 
    Xgl_sgn32   returnVal;
    Xgl_sgn32   (*notifyFunc)(Xgl_sys_state);
 
    sprintf(message, dgettext(errorFile, "Error number %s: %s"),
                                errorId,
                                dgettext(errorFile, errorId));
    errorMsg = message;
 
    if (sysState->curOp != XGL_OP_LAST) {
        sprintf(oper, dgettext(errorFile, "Operator: %s"),
		xglOpNames[sysState->curOp - XGL_OP_XGL_OPEN]);
        errorOperator = oper;
    } else
        errorOperator = NULL;
 
    if (errorObjName) {
        sprintf(object, dgettext(errorFile, "Object: %s"), errorObjName);
        errorObjName = object;
    } else
        errorObjName = NULL;
 
    if (errorOperand1) {
        sprintf(operand1, dgettext(errorFile, "Operand: %s"), errorOperand1);
        errorOperand1 = operand1;
    } else
        errorOperand1 = NULL;
 
    if (errorOperand2) {
        sprintf(operand2, dgettext(errorFile, "Operand: %s"), errorOperand2);
        errorOperand2 = operand2;
    } else
        errorOperand2 = NULL;
 
    notifyFunc = sysState->curError->getErrorNotificationFunc();
    stuffInfo();
    returnVal = (*notifyFunc)((Xgl_sys_state)sysState);
 
  //
  //      If notifyFunc did not handle error
  //      then go to next notifyFunc in function
  //      stack.
  //
  //
  // NOTE: this is currently unimplemented!
    returnVal = 1;

    while (returnVal == 0) {
        notifyFunc = sysState->curError->getNextErrorNotificationFunc();
        if (notifyFunc) {
            returnVal = (*notifyFunc)((Xgl_sys_state)sysState);
        } else
            returnVal = -1;
    }
       
#ifdef XGL_DBG
    if (errorSrcFilename) {
        fprintf (stderr, "Error occurred in file: %s  at line no: %d\n",
                        errorSrcFilename, errorLineNo);
    }
#endif
 
    // TODO: add error recovery function here
}
 
 
