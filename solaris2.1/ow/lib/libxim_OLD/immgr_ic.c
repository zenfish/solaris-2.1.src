#ifndef lint
#ifdef sccs
static  char sccsid[] = "@(#)immgr_ic.c% 50.28 91/07/18";
#endif
#endif


/*
 *      (c) Copyright 1990 Sun Microsystems, Inc. Sun design patents
 *      pending in the U.S. and foreign countries. See LEGAL NOTICE
 *      file for terms of the license.
 */

/*
 * immgr_ic.c: Implement the input context functions of the immgr.
 */

#include <stdio.h>
#include <widec.h>
#include <X11/X.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <xim/immgr_ic.h>
#include "immgr_impl.h"
#include "iml_proto.h"

void XDestroyIC();

void init_ic(ic)
Xic	ic;
{
    strcpy(ic->language,"");
    ic->client_window= 0;
    ic->input_style= 0;
    ic->text_start = NULL;
    ic->text_draw = NULL;
    ic->text_done = NULL;
    ic->text_caret = NULL;
    ic->status_start = NULL;
    ic->status_draw = NULL;
    ic->status_done = NULL;
    ic->lookup_start = NULL;
    ic->lookup_draw = NULL;
    ic->lookup_process = NULL;
    ic->lookup_done = NULL;
    ic->aux_start = NULL;
    ic->aux_draw = NULL;
    ic->aux_process = NULL;
    ic->aux_done = NULL;
}

void free_ic(ic)
Xic	ic;
{
    if (ic->text_start != NULL) free(ic->text_start);
    if (ic->text_draw != NULL) free(ic->text_draw);
    if (ic->text_done != NULL) free(ic->text_done);
    if (ic->text_caret != NULL) free(ic->text_caret);
    if (ic->status_start != NULL) free(ic->status_start);
    if (ic->status_draw != NULL) free(ic->status_draw);
    if (ic->status_done != NULL) free(ic->status_done);
    if (ic->lookup_start != NULL) free(ic->lookup_start);
    if (ic->lookup_draw != NULL) free(ic->lookup_draw);
    if (ic->lookup_process != NULL) free(ic->lookup_process);
    if (ic->lookup_done != NULL) free(ic->lookup_done);
    if (ic->aux_start != NULL) free(ic->aux_start);
    if (ic->aux_draw != NULL) free(ic->aux_draw);
    if (ic->aux_process != NULL) free(ic->aux_process);
    if (ic->aux_done != NULL) free(ic->aux_done);
    free(ic);
}

XIC XCreateIC(im, va_alist)
    XIM 	im;
    va_dcl
{
    va_list	valist;
    caddr_t	next;
    caddr_t	parameter;
    Xic         ic;
    iml_inst 	*iml_buffer;
    int nbytes_returned;
    int		status;
    XIMCallback *cb_struct;
    key_struct	*get_key;
    wchar_t	*get_key_string;
    char	buffer_return[256];
    int		ret_status;
    IML_get_key conv_on_key = CONVERSION_ON_KEY;

    va_start(valist);

    ic = (Xic)malloc(sizeof(xic));
    init_ic(ic);
    ic->im = (Xim)im;
    ic->conv_on = OFF;	
    strcpy(ic->language, ((Xim)im)->locale);

    for (next = va_arg(valist,caddr_t); next;
         next = va_arg(valist,caddr_t)) {

	if (strcmp((char*)next,XNClientWindow)==0) {
		parameter = va_arg(valist,caddr_t);
		ic->client_window = (Window)parameter;
	}
	else if (strcmp((char*)next,XNInputStyle)==0) {
		parameter = va_arg(valist,caddr_t);
		ic->input_style = (unsigned short)parameter;
	}
	else if (strcmp((char*)next,XNPreeditStartCallback)==0) {
		parameter = va_arg(valist,caddr_t);
		ic->text_start = (XIMCallback *)malloc(sizeof(XIMCallback));
		cb_struct = (XIMCallback *)parameter;
		ic->text_start->client_data =(XPointer)(cb_struct->client_data);
		ic->text_start->callback=(XIMProc)(cb_struct->callback);
	}
	else if (strcmp((char*)next,XNPreeditDrawCallback)==0) {
		parameter = va_arg(valist,caddr_t);
		ic->text_draw = (XIMCallback *)malloc(sizeof(XIMCallback));
		cb_struct = (XIMCallback *)parameter;
		ic->text_draw->client_data =(XPointer)(cb_struct->client_data);
		ic->text_draw->callback=(XIMProc)(cb_struct->callback);
	}
	else if (strcmp((char*)next,XNPreeditDoneCallback)==0) {
		parameter = va_arg(valist,caddr_t);
		ic->text_done = (XIMCallback *)malloc(sizeof(XIMCallback));
		cb_struct = (XIMCallback *)parameter;
		ic->text_done->client_data =(XPointer)(cb_struct->client_data);
		ic->text_done->callback=(XIMProc)(cb_struct->callback);
	}
	else if (strcmp((char*)next,XNPreeditCaretCallback)==0) {
		parameter = va_arg(valist,caddr_t);
		ic->text_caret = (XIMCallback *)malloc(sizeof(XIMCallback));
		cb_struct = (XIMCallback *)parameter;
		ic->text_caret->client_data =(XPointer)(cb_struct->client_data);
		ic->text_caret->callback=(XIMProc)(cb_struct->callback);
	}
	else if (strcmp((char*)next,XNStatusStartCallback)==0) {
		parameter = va_arg(valist,caddr_t);
		ic->status_start = (XIMCallback *)malloc(sizeof(XIMCallback));
		cb_struct = (XIMCallback *)parameter;
		ic->status_start->client_data =(XPointer)(cb_struct->client_data);
		ic->status_start->callback=(XIMProc)(cb_struct->callback);
	}
	else if (strcmp((char*)next,XNStatusDrawCallback)==0) {
		parameter = va_arg(valist,caddr_t);
		ic->status_draw = (XIMCallback *)malloc(sizeof(XIMCallback));
		cb_struct = (XIMCallback *)parameter;
		ic->status_draw->client_data =(XPointer)(cb_struct->client_data);
		ic->status_draw->callback=(XIMProc)(cb_struct->callback);
	}
	else if (strcmp((char*)next,XNStatusDoneCallback)==0) {
		parameter = va_arg(valist,caddr_t);
		ic->status_done = (XIMCallback *)malloc(sizeof(XIMCallback));
		cb_struct = (XIMCallback *)parameter;
		ic->status_done->client_data =(XPointer)(cb_struct->client_data);
		ic->status_done->callback=(XIMProc)(cb_struct->callback);
	}
	else if (strcmp((char*)next,XNLookupStartCallback)==0) {
		parameter = va_arg(valist,caddr_t);
		ic->lookup_start = (XIMCallback *)malloc(sizeof(XIMCallback));
		cb_struct = (XIMCallback *)parameter;
		ic->lookup_start->client_data =(XPointer)(cb_struct->client_data);
		ic->lookup_start->callback=(XIMProc)(cb_struct->callback);
	}
	else if (strcmp((char*)next,XNLookupDrawCallback)==0) {
		parameter = va_arg(valist,caddr_t);
		ic->lookup_draw = (XIMCallback *)malloc(sizeof(XIMCallback));
		cb_struct = (XIMCallback *)parameter;
		ic->lookup_draw->client_data =(XPointer)(cb_struct->client_data);
		ic->lookup_draw->callback=(XIMProc)(cb_struct->callback);
	}
	else if (strcmp((char*)next,XNLookupDoneCallback)==0) {
		parameter = va_arg(valist,caddr_t);
		ic->lookup_done = (XIMCallback *)malloc(sizeof(XIMCallback));
		cb_struct = (XIMCallback *)parameter;
		ic->lookup_done->client_data =(XPointer)(cb_struct->client_data);
		ic->lookup_done->callback=(XIMProc)(cb_struct->callback);
	}
	else if (strcmp((char*)next,XNLookupProcessCallback)==0) {
		parameter = va_arg(valist,caddr_t);
		ic->lookup_process = (XIMCallback *)malloc(sizeof(XIMCallback));
		cb_struct = (XIMCallback *)parameter;
		ic->lookup_process->client_data =(XPointer)(cb_struct->client_data);
		ic->lookup_process->callback=(XIMProc)(cb_struct->callback);
	}
	else if (strcmp((char*)next,XNAuxStartCallback)==0) {
		parameter = va_arg(valist,caddr_t);
		ic->aux_start = (XIMCallback *)malloc(sizeof(XIMCallback));
		cb_struct = (XIMCallback *)parameter;
		ic->aux_start->client_data =(XPointer)(cb_struct->client_data);
		ic->aux_start->callback=(XIMProc)(cb_struct->callback);
	}
	else if (strcmp((char*)next,XNAuxDrawCallback)==0) {
		parameter = va_arg(valist,caddr_t);
		ic->aux_draw = (XIMCallback *)malloc(sizeof(XIMCallback));
		cb_struct = (XIMCallback *)parameter;
		ic->aux_draw->client_data =(XPointer)(cb_struct->client_data);
		ic->aux_draw->callback=(XIMProc)(cb_struct->callback);
	}
        else if (strcmp((char*)next,XNAuxProcessCallback)==0) {
                parameter = va_arg(valist,caddr_t);
                ic->aux_process = (XIMCallback *)malloc(sizeof(XIMCallback));
                cb_struct = (XIMCallback *)parameter;
                ic->aux_process->client_data =(XPointer)(cb_struct->client_data);
                ic->aux_process->callback=(XIMProc)(cb_struct->callback);
        }
	else if (strcmp((char*)next,XNAuxDoneCallback)==0) {
		parameter = va_arg(valist,caddr_t);
		ic->aux_done = (XIMCallback *)malloc(sizeof(XIMCallback));
		cb_struct = (XIMCallback *)parameter;
		ic->aux_done->client_data =(XPointer)(cb_struct->client_data);
		ic->aux_done->callback=(XIMProc)(cb_struct->callback);
	}
    }


    /* only checking that PreEdit, Status and Lookup are chosen
       and registered, not checking aux, cos it's not crucial for now */

    if (!(ic->input_style & XIMPreeditCallbacks) ||
	!(ic->input_style & XIMStatusCallbacks) ||
	!(ic->input_style & XIMLookupCallbacks) ||
	(ic->text_start ==0 ) ||
	(ic->text_draw ==0 ) ||
	(ic->text_done ==0 ) ||
	(ic->status_start ==0 ) ||
	(ic->status_draw ==0 ) ||
	(ic->status_done ==0 ) ||
	(ic->lookup_start ==0 ) ||
	(ic->lookup_draw ==0 ) ||
	(ic->lookup_process ==0 ) ||
	(ic->lookup_done ==0 )) {
		/* This input method requires PreeditCallbacks,
		 * StatusCallbacks and LookupCallbacks, since these are
		 * not chosen or not registered, it's an input method
		 * implementation dependent error.
		 */ 
		free_ic(ic);
    		va_end(valist);
		return(NULL);
    }


    /* IML_OPEN */
    status = IMLogic(NULL, different_transaction, &iml_buffer, IML_OPEN, NULL, NULL);
    if (status >= 0) {
        ic->id = status;
        interpret_opcode (ic, iml_buffer, buffer_return, 256, 0, 0);
    }
    else {
	free_ic(ic);
    	va_end(valist);
	return(NULL);
    }

    /* IML_GET_KEY  conversion_on_key */
    status = IMLogic(ic->id, different_transaction, &iml_buffer, IML_GET_KEY, &conv_on_key, NULL);

    if (status >=0) {
    /* Special case this IMM_KEY_INFO instead of going thru interpret_opcode */
    /* imlogic can only return a wchar_t string, need to solve the keysym
       problem for beta.  Using hard-coded hack to look for conv-on key. */
        if ((int)iml_buffer->opcode == IMM_KEY_INFO) {
            get_key = (key_struct *)&(iml_buffer->operand);
            get_key_string = get_key->key_string;
            ic->conv_on_key_length = get_key->length;
            wscpy((wchar_t *)(ic->conv_on_key_string),(wchar_t *)get_key_string);
        }
    }    
    else {
	XDestroyIC((XIC)ic);
    	va_end(valist);
	return(NULL);
	
    }

    va_end(valist);
    return(ic);

}

void XDestroyIC(ic)
    XIC	ic;
{
    iml_inst rv;
    int nbytes_returned;

    IMLogic(((Xic)ic)->id, different_transaction, &rv, IML_CLOSE, NULL, NULL);

    free_ic((Xic)ic);
}

char *XSetICValue(ic, va_alist) 
    XIC         ic;
    va_dcl
{
    va_list	valist;
    caddr_t	next;
    caddr_t	parameter;
    char	*ret_string=NULL;
    XIMCallback *cb_struct;
    struct	iml_snst	*rv;
    char	*mb_buffer_backup;

    va_start(valist);

    /* to get first ICValue */
    next = va_arg(valist,caddr_t);

    if (!ic) {
        fprintf(stderr,"Nil IC in XSetICValue!\n");
	ret_string = (char *)malloc(sizeof(next)+1);
	strcpy(ret_string,(char *)next);
        return(ret_string);
    }

    for (; next; next = va_arg(valist,caddr_t)) {
	if (strcmp((char*)next,XNClientWindow)==0) {
		/* This can be set only once */
		if (!((Xic)ic)->client_window) {
			parameter = va_arg(valist,caddr_t);
			((Xic)ic)->client_window = (Window)parameter;
		} else {
			return("XNClientWindow");
		}
	}
	else if (strcmp((char*)next,XNConversion)==0) {
	    parameter = va_arg(valist,caddr_t);
	    if ((int) parameter == XIMEnable)
                    ((Xic)ic)->conv_on = ON;
                else
                    ((Xic)ic)->conv_on = OFF;
	}
        else if (strcmp((char*)next,XNExtSun_Conversion)==0) {
	    parameter = va_arg(valist,caddr_t);
            if ((int) parameter == XIMEnable) {
                    ((Xic)ic)->conv_on = ON;
                    IMLogic (((Xic)ic)->id, different_transaction, &rv, IML_CONVERSION_ON, NULL, NULL);
                    interpret_opcode ((Xic)ic, rv, &mb_buffer_backup, 256, 0, 0);
                }
                else {
                    ((Xic)ic)->conv_on = OFF;
                }
	}
	else if (strcmp((char*)next,XNPreeditStartCallback)==0) {
		parameter = va_arg(valist,caddr_t);
		if (((Xic)ic)->text_start == NULL)
		    ((Xic)ic)->text_start = (XIMCallback *)malloc(sizeof(XIMCallback));
		cb_struct = (XIMCallback *)parameter;
		((Xic)ic)->text_start->client_data =(XPointer)(cb_struct->client_data);
		((Xic)ic)->text_start->callback=(XIMProc)(cb_struct->callback);
	}	
	else if (strcmp((char*)next,XNPreeditDrawCallback)==0) {
		parameter = va_arg(valist,caddr_t);
		if (((Xic)ic)->text_draw == NULL)
		    ((Xic)ic)->text_draw = (XIMCallback *)malloc(sizeof(XIMCallback));
		cb_struct = (XIMCallback *)parameter;
		((Xic)ic)->text_draw->client_data =(XPointer)(cb_struct->client_data);
		((Xic)ic)->text_draw->callback=(XIMProc)(cb_struct->callback);
	}
	else if (strcmp((char*)next,XNPreeditDoneCallback)==0) {
		parameter = va_arg(valist,caddr_t);
		if (((Xic)ic)->text_done == NULL)
		    ((Xic)ic)->text_done = (XIMCallback *)malloc(sizeof(XIMCallback));
		cb_struct = (XIMCallback *)parameter;
		((Xic)ic)->text_done->client_data =(XPointer)(cb_struct->client_data);
		((Xic)ic)->text_done->callback=(XIMProc)(cb_struct->callback);
	}
	else if (strcmp((char*)next,XNPreeditCaretCallback)==0) {
		parameter = va_arg(valist,caddr_t);
		if (((Xic)ic)->text_caret == NULL)
		    ((Xic)ic)->text_caret = (XIMCallback *)malloc(sizeof(XIMCallback));
		cb_struct = (XIMCallback *)parameter;
		((Xic)ic)->text_caret->client_data =(XPointer)(cb_struct->client_data);
		((Xic)ic)->text_caret->callback=(XIMProc)(cb_struct->callback);
	}
	else if (strcmp((char*)next,XNStatusStartCallback)==0) {
		parameter = va_arg(valist,caddr_t);
		if (((Xic)ic)->status_start == NULL)
		    ((Xic)ic)->status_start = (XIMCallback *)malloc(sizeof(XIMCallback));
		cb_struct = (XIMCallback *)parameter;
		((Xic)ic)->status_start->client_data =(XPointer)(cb_struct->client_data);
		((Xic)ic)->status_start->callback=(XIMProc)(cb_struct->callback);
	}
	else if (strcmp((char*)next,XNStatusDrawCallback)==0) {
		parameter = va_arg(valist,caddr_t);
		if (((Xic)ic)->status_draw == NULL)
		    ((Xic)ic)->status_draw = (XIMCallback *)malloc(sizeof(XIMCallback));
		cb_struct = (XIMCallback *)parameter;
		((Xic)ic)->status_draw->client_data =(XPointer)(cb_struct->client_data);
		((Xic)ic)->status_draw->callback=(XIMProc)(cb_struct->callback);
	}
	else if (strcmp((char*)next,XNStatusDoneCallback)==0) {
		parameter = va_arg(valist,caddr_t);		
		if (((Xic)ic)->status_done == NULL)
		    ((Xic)ic)->status_done = (XIMCallback *)malloc(sizeof(XIMCallback));
		cb_struct = (XIMCallback *)parameter;
		((Xic)ic)->status_done->client_data =(XPointer)(cb_struct->client_data);
		((Xic)ic)->status_done->callback=(XIMProc)(cb_struct->callback);
	}
	else if (strcmp((char*)next,XNLookupStartCallback)==0) {
		parameter = va_arg(valist,caddr_t);
		if (((Xic)ic)->lookup_start == NULL)
		    ((Xic)ic)->lookup_start = (XIMCallback *)malloc(sizeof(XIMCallback));
		cb_struct = (XIMCallback *)parameter;
		((Xic)ic)->lookup_start->client_data =(XPointer)(cb_struct->client_data);
		((Xic)ic)->lookup_start->callback=(XIMProc)(cb_struct->callback);
	}
	else if (strcmp((char*)next,XNLookupDrawCallback)==0) {
		parameter = va_arg(valist,caddr_t);
		if (((Xic)ic)->lookup_draw == NULL)
		    ((Xic)ic)->lookup_draw = (XIMCallback *)malloc(sizeof(XIMCallback));
		cb_struct = (XIMCallback *)parameter;
		((Xic)ic)->lookup_draw->client_data =(XPointer)(cb_struct->client_data);
		((Xic)ic)->lookup_draw->callback=(XIMProc)(cb_struct->callback);
	}
	else if (strcmp((char*)next,XNLookupDoneCallback)==0) {
		parameter = va_arg(valist,caddr_t);
		if (((Xic)ic)->lookup_done == NULL)
		    ((Xic)ic)->lookup_done = (XIMCallback *)malloc(sizeof(XIMCallback));
		cb_struct = (XIMCallback *)parameter;
		((Xic)ic)->lookup_done->client_data =(XPointer)(cb_struct->client_data);
		((Xic)ic)->lookup_done->callback=(XIMProc)(cb_struct->callback);
	}
	else if (strcmp((char*)next,XNLookupProcessCallback)==0) {
		parameter = va_arg(valist,caddr_t);
		if (((Xic)ic)->lookup_process == NULL)
		    ((Xic)ic)->lookup_process = (XIMCallback *)malloc(sizeof(XIMCallback));
		cb_struct = (XIMCallback *)parameter;
		((Xic)ic)->lookup_process->client_data =(XPointer)(cb_struct->client_data);
		((Xic)ic)->lookup_process->callback=(XIMProc)(cb_struct->callback);
	}
	else if (strcmp((char*)next,XNAuxStartCallback)==0) {
		parameter = va_arg(valist,caddr_t);
		if (((Xic)ic)->aux_start == NULL)
		    ((Xic)ic)->aux_start = (XIMCallback *)malloc(sizeof(XIMCallback));
		cb_struct = (XIMCallback *)parameter;
		((Xic)ic)->aux_start->client_data =(XPointer)(cb_struct->client_data);
		((Xic)ic)->aux_start->callback=(XIMProc)(cb_struct->callback);
	}
	else if (strcmp((char*)next,XNAuxDrawCallback)==0) {
		parameter = va_arg(valist,caddr_t);
		if (((Xic)ic)->aux_draw == NULL)
		    ((Xic)ic)->aux_draw = (XIMCallback *)malloc(sizeof(XIMCallback));
		cb_struct = (XIMCallback *)parameter;
		((Xic)ic)->aux_draw->client_data =(XPointer)(cb_struct->client_data);
		((Xic)ic)->aux_draw->callback=(XIMProc)(cb_struct->callback);
	}
        else if (strcmp((char*)next,XNAuxProcessCallback)==0) {
                parameter = va_arg(valist,caddr_t);
		if (((Xic)ic)->aux_process == NULL)
                    ((Xic)ic)->aux_process = (XIMCallback *)malloc(sizeof(XIMCallback));
                cb_struct = (XIMCallback *)parameter;
                ((Xic)ic)->aux_process->client_data =(XPointer)(cb_struct->client_data);
                ((Xic)ic)->aux_process->callback=(XIMProc)(cb_struct->callback);
        }
	else if (strcmp((char*)next,XNAuxDoneCallback)==0) {
		parameter = va_arg(valist,caddr_t);
		if (((Xic)ic)->aux_done == NULL)
		    ((Xic)ic)->aux_done = (XIMCallback *)malloc(sizeof(XIMCallback));
		cb_struct = (XIMCallback *)parameter;
		((Xic)ic)->aux_done->client_data =(XPointer)(cb_struct->client_data);
		((Xic)ic)->aux_done->callback=(XIMProc)(cb_struct->callback);
	}
        else {
	    ret_string = (char *)malloc(sizeof(next)+1);
	    strcpy(ret_string,(char *)next);
/**********JEN ????????????********/
    	    va_end(valist);  
    	    return(ret_string);
	}
    }  
    va_end(valist);  
    return(ret_string);
}

char *XGetICValue(ic, va_alist)
    Xic         ic;
    va_dcl
{
    va_list	valist;
    caddr_t	next;
    caddr_t	parameter;
    char	*ret_string=NULL;

    va_start(valist);

    /* to get first ICValue */
    next = va_arg(valist,caddr_t);

    if (!ic) {
        fprintf(stderr,"Nil IC in XGetICValue!\n");
	ret_string = (char *)malloc(sizeof(next)+1);
	strcpy(ret_string,(char *)next);
        return(ret_string);
    }

    for (; next; next = va_arg(valist,caddr_t)) {
	if (strcmp((char*)next,XNClientWindow)==0) {
		parameter = va_arg(valist,caddr_t);
		*(Window *)parameter = (Window) ic->client_window;
	}
	else if (strcmp((char*)next,XNConversion)==0) {
            parameter = va_arg(valist,caddr_t);
            *(int *)parameter = (int) ic->conv_on;
	}
        else if (strcmp((char*)next,XNExtSun_Conversion)==0) {
            parameter = va_arg(valist,caddr_t);
            *(int *)parameter = (int) ic->conv_on;
        }
	else if (strcmp((char*)next,XNPreeditStartCallback)==0) {
		parameter = va_arg(valist,caddr_t);
		(XIMCallback *)parameter = ic->text_start;
	}
	else if (strcmp((char*)next,XNPreeditDrawCallback)==0) {
		parameter = va_arg(valist,caddr_t);
		(XIMCallback *)parameter = ic->text_draw;
	}
	else if (strcmp((char*)next,XNPreeditDoneCallback)==0) {
		parameter = va_arg(valist,caddr_t);
		(XIMCallback *)parameter = ic->text_done;
	}
	else if (strcmp((char*)next,XNPreeditCaretCallback)==0) {
		parameter = va_arg(valist,caddr_t);
		(XIMCallback *)parameter = ic->text_caret;
	}
	else if (strcmp((char*)next,XNStatusStartCallback)==0) {
		parameter = va_arg(valist,caddr_t);
		(XIMCallback *)parameter = ic->status_start;
	}
	else if (strcmp((char*)next,XNStatusDrawCallback)==0) {
		parameter = va_arg(valist,caddr_t);
		(XIMCallback *)parameter = ic->status_draw;
		
	}
	else if (strcmp((char*)next,XNStatusDoneCallback)==0) {
		parameter = va_arg(valist,caddr_t);
		(XIMCallback *)parameter = ic->status_done;	
	}
	else if (strcmp((char*)next,XNLookupStartCallback)==0) {
		parameter = va_arg(valist,caddr_t);
		(XIMCallback *)parameter = ic->lookup_start;
		
	}
	else if (strcmp((char*)next,XNLookupDrawCallback)==0) {
		parameter = va_arg(valist,caddr_t);
		(XIMCallback *)parameter = ic->lookup_draw;
		
	}
	else if (strcmp((char*)next,XNLookupDoneCallback)==0) {
		parameter = va_arg(valist,caddr_t);
		(XIMCallback *)parameter = ic->lookup_done;	
	}
	else if (strcmp((char*)next,XNLookupProcessCallback)==0) {
		parameter = va_arg(valist,caddr_t);
		(XIMCallback *)parameter = ic->lookup_process;	
	}
	else if (strcmp((char*)next,XNAuxStartCallback)==0) {
		parameter = va_arg(valist,caddr_t);
		(XIMCallback *)parameter = ic->aux_start;
	}
	else if (strcmp((char*)next,XNAuxDrawCallback)==0) {
		parameter = va_arg(valist,caddr_t);
		(XIMCallback *)parameter = ic->aux_draw;
	}
        else if (strcmp((char*)next,XNAuxProcessCallback)==0) {
                parameter = va_arg(valist,caddr_t);
		(XIMCallback *)parameter = ic->aux_process;
        }
	else if (strcmp((char*)next,XNAuxDoneCallback)==0) {
		parameter = va_arg(valist,caddr_t);
		(XIMCallback *)parameter = ic->aux_done;
	}
        else {
	    ret_string = (char *)malloc(sizeof(next)+1);
	    strcpy(ret_string,(char *)next);
    	    va_end(valist);
    	    return(ret_string);
	}
    }
    va_end(valist);
    return(ret_string);
}

void XSetICFocus(ic)
    XIC ic;
{
    int ret, status, root_x, root_y, win_x, win_y;
    Window root, child;
    unsigned int keys_buttons;
    iml_inst *iml_buffer;
    IMKeyState	keystate;

    if (!ic) {
	fprintf(stderr,"Nil IC in XSetICFocus!\n");
	return;
    }

    ret = XQueryPointer(((Xic)ic)->im->display, ((Xic)ic)->client_window, &root, &child, &root_x, &root_y, &win_x, &win_y, &keys_buttons);

    if (keys_buttons & Mod3Mask) {
	    keystate = MODE_SWITCH_ON;
            status = IMLogic (((Xic)ic)->id, different_transaction, &iml_buffer, IML_SET_KEYBOARD_STATE, &keystate, NULL);
    }
    else {
	    keystate = MODE_SWITCH_OFF;
            status = IMLogic (((Xic)ic)->id, different_transaction, &iml_buffer, IML_SET_KEYBOARD_STATE, &keystate, NULL);
    }
 
    if (status >=0) {
    /* Special case this IMM_STATUS_DRAW */
        if ((int)iml_buffer->opcode == IMM_STATUS_DRAW) {
                if (((Xic)ic)->status_draw) {
                    (((Xic)ic)->status_draw->callback)((Xic)ic, ((Xic)ic)->status_draw->client_data, &(iml_buffer->operand));
        	}
    	}
    }
}

/*
 * request IM to commit intermediate text while in converion mode.
 * Since commited string can take arbitrary length, preserve
 * newly allocated memory in the first call, and free it in next
 * call of this function if needed.
 * Assumption:  1. ic is valid
 *              2. conversion mode is ON
 */
char *XmbResetIC(ic)
    XIC ic;
{

    char        	*buffer;
    char         	*buffer_backup;
    struct iml_inst     *rv;
    int                 imret;
 
 
    buffer = (char *)calloc(1,XSUNBUFSIZE);
    buffer_backup = buffer;
 
    imret = IMLogic(((Xic)ic)->id, different_transaction, &rv, IML_COMMIT, NULL);
 
    if (imret < 0) {
        (void)fprintf(stderr, "IMLogic failed, don't know why .....\n");
        return(NULL);
    } else {
        interpret_opcode((Xic)ic, rv, &buffer_backup, XSUNBUFSIZE, (XKeyEvent *)NULL,                                   NULL);
    	if (buffer_backup != buffer) {
		/* buffer overflow. Interpret_opcode will provide a buffer, */
		/* we can free our own buffer. */
        	free(buffer);
	}
        return(buffer_backup);
    }
}

wchar_t *XwcResetIC(ic)
    XIC ic;
{
    char	*committed_string;	
    wchar_t	*committed_string_wcs;
    int		n;

    committed_string = XmbResetIC(ic);

    if (committed_string == NULL)
    	return NULL;

    n = strlen(committed_string) + 1;
    committed_string_wcs = (wchar_t *) malloc(n * sizeof(wchar_t));
    mbstowcs(committed_string_wcs, committed_string, n);

    free(committed_string);
    return(committed_string_wcs);
}

