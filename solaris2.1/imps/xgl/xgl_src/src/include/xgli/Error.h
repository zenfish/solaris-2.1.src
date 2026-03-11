/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_ERROR_H
#define _XGLI_ERROR_H

#pragma ident  "@(#)Error.h 1.10     92/10/23 SMI"

#include "xgli/DbgObject.h"

#define	MAXNAMLEN	256
#define XGLI_MAX_CATEGORIES     251

//
// Type used for specifying error category for di errors
//
typedef enum {
    SYSTEM,
    CONFIG,
    RESOURCE,
    ARITH,
    USER,
    NONE 
} Xgl_mini_error_cat;


class XglSysState;

class XglError : public XglDbgObject { 
    friend XglSysState;
public:  
  //
  // Get functions
  //
    const char*          getErrorSrcFile() const;
    Xgl_error_type       getErrorType() const;
    Xgl_error_category   getErrorCategory() const;
    const char*          getErrorId() const;
    const char*          getErrorMsg() const;
    const char*          getErrorOperator() const;
    const char*          getErrorObjName() const;
    const char*          getErrorOperand1() const;
    const char*          getErrorOperand2() const;
 
    Xgl_sgn32           (*getErrorNotificationFunc())(Xgl_sys_state);
    Xgl_sgn32           (*getNextErrorNotificationFunc())(Xgl_sys_state);

  //
  // Set Functions
  //
    void	setErrorFields(
			char* srcFile,		// src file where error occurred
			int lineNo,		// line number in srcFile
			Xgl_error_type type,	// RECOVERABLE, NON_RECOVERABLE
			Xgl_error_category,	// SYSTEM, RESOURCE, USER, etc.
			char* errId,		// error file & number
			char* objType,		// XGL object in use
			char* op1,		// operand1
			char* op2,		// operand2
			char* filename);	// error file name (e.g. xgl.mo)

    void                setErrorNotificationFunc(Xgl_sgn32(*)(Xgl_sys_state));
    void                addErrorNotificationFunc(Xgl_sgn32(*)(Xgl_sys_state));

  //
  // Function to call when Sys State creation fails
  //
    void		sysStateError();

  //
  // Function to call when you need to allocate an XglError object
  //
    static XglError*	newError();

protected:
  //
  // Constructors  
  //
    XglError();				// no attributes

private: 
  //
  // Attributes    
  //
    char		*errorPath;	// path to error file(s) 
    char		*errorFile;	// name of error file

    char		*errorSrcFilename;
    int			errorLineNo;
    Xgl_error_type      errorType;
    Xgl_error_category  errorCategory;
    char                *errorId;
    char                *errorMsg;
    char		*errorOperator;
    char                *errorObjName;
    char                *errorOperand1;
    char                *errorOperand2;

    class XglFunc {
        friend XglError;
    private:
        XglFunc (Xgl_sgn32(*fcn)(Xgl_sys_state), XglFunc* nextFcn):
            errorNotificationFunc(fcn), next(nextFcn) {}

        Xgl_sgn32       (*errorNotificationFunc)(Xgl_sys_state);
        XglFunc*        next;
    };
    XglFunc*    currentFunc;
    XglFunc*    topFunc;

    Xgl_error_info	*errorInfo;

  //
  // Internal functions
  //
    void		errorPathInit();	// initializes errorPath
    void		stuffInfo();		// stuffs error_info struct
  //
  // Default Error Notification Function
  //
    static Xgl_sgn32		defaultErrorNotification(Xgl_sys_state);
    void			noSysStateErrorNotification(Xgl_error_info*);
  //
  // Setup function for error notification function...
  // this is what top-level error reporting functions call.
  //
    void			errorHandler(XglSysState*);
};

#endif /* _XGLI_ERROR_H */
