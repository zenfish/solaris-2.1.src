/*      @(#)immgr_impl.h 1.3 91/06/10 SMI      */
#ifndef xim_impl_DEFINED
#define xim_impl_DEFINED

/*  SunOS 4.0 does not have a guard for including /usr/include/varargs.h
 *  multiple times, hence adding our own guard.  
 */
#ifndef _sys_varargs_h
#include <varargs.h>
#define _sys_varargs_h
#endif

#include <widec.h>

#define IMLnone     0x0000
#define IMLstring   0x0001
#define IMLkeysym   0x0002

#define ON      1
#define OFF     0

#define XSUNBUFSIZE	256
/*
 * XIM value (structure).
 */
typedef struct {
    Display		*display;
    char		locale[256];	/* language str */
    caddr_t		priv_data;	/* Unique to each IM */
} xim;

typedef	xim	*Xim;

/*
 * translate_kana_keysyms ret_status
 */
typedef enum {
          ModeOn	= 1,
          ModeOff	= 2,
} translate_kana_status;



typedef struct {
    char                language[256];  /* language str */
    Window		client_window;
    unsigned short	input_style;
    XIMCallback		*text_start;
    XIMCallback		*text_draw;
    XIMCallback		*text_done;
    XIMCallback		*text_caret;
    XIMCallback		*status_start;
    XIMCallback		*status_draw;
    XIMCallback		*status_done;
    XIMCallback		*lookup_start;
    XIMCallback		*lookup_draw;
    XIMCallback		*lookup_process;
    XIMCallback		*lookup_done;
    XIMCallback		*aux_start;
    XIMCallback		*aux_draw;
    XIMCallback		*aux_process;
    XIMCallback		*aux_done;
    Xim			im;		/* points to its IM */
    int			id;		/* IMLogic id */
    short		conv_on;	/* conversion on flag */
    KeySym		conv_on_key;	/* conversion on key */
    wchar_t		conv_on_key_string[2];	/* conversion on key string*/
    int			conv_on_key_length;	/* conversion on key string's length*/
} xic;

typedef	xic	*Xic;

#endif  ~xim_impl_DEFINED

