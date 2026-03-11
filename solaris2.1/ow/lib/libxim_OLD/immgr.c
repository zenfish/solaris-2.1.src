#ifndef lint
#ifdef sccs
static char     sccsid[] = "@(#)immgr.c 50.36 91/08/01";
#endif
#endif

/*
 *      (c) Copyright 1990 Sun Microsystems, Inc. Sun design patents
 *      pending in the U.S. and foreign countries. See LEGAL NOTICE
 *      file for terms of the license.
 */

/*
 * immgr.c: Input Method Manager
 */

#include <locale.h>
#include <stdio.h>
#include <widec.h>
#include <X11/X.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xresource.h>
#define XK_KATAKANA
#define XK_LATIN1
#define XK_MISCELLANY
#include <X11/keysymdef.h>
#include <xim/immgr_ic.h>
#include <xim/immgr_cb.h>
#include "immgr_impl.h"
#include "iml_proto.h"
#include "immgr_kana.h"

#define IM_BUFSIZE	256	/* this should is used to send key_string to IMLogic */

char	*malloc();
int	translate_kana_keysyms();
int	null_func(){};		/* empty function */
int	(*kbd_func)()=null_func;  /* unique kbd function per locale*/

XIM XOpenIM(display, rdb, res_name, res_class)
    Display	*display;
    XrmDatabase	rdb;
    char	*res_name;
    char	*res_class;
{
    Xim		im;
    char	*string;

    string = setlocale(LC_CTYPE,NULL);
    if ((strncmp(string,"korean",6)==0) ||
        (strcmp(string,"chinese") == 0) ||
        (strcmp(string,"tchinese") == 0))
    {
	im = (Xim)malloc(sizeof(xim));
	strcpy(im->locale, string);
	im->display = display;
        kbd_func = null_func;
	return ((XIM)im);
    } 
    else if (strcmp(string,"japanese")==0) {
        im = (Xim)malloc(sizeof(xim));
        strcpy(im->locale, string);
        im->display = display;  
        kbd_func = translate_kana_keysyms;
        return ((XIM)im);
    }
	return (NULL);
}

void XCloseIM(im) 
    XIM		im;
{
	free(im);
}

char * XGetIMValues (im, va_alist)
    XIM		im;
    va_dcl
{
    va_list	valist;
    caddr_t	next;
    caddr_t	parameter;

    va_start(valist);

/* comment out for now, there's only one valid IM Value now 
    for (next = va_arg(valist,caddr_t); next;
         next = va_arg(valist,caddr_t)) {
*/
    	next = va_arg(valist,caddr_t);  /*remove when uncomment for statement*/
        if (strcmp((char*)next,XNQueryInputStyle)==0) {
                parameter = va_arg(valist,caddr_t);
		((XIMStyles*)parameter)->supported_styles = (XIMStyle*)calloc(4,sizeof(XIMStyle));
		((XIMStyles*)parameter)->count_styles = 4;
		((XIMStyles*)parameter)->supported_styles[0] = XIMPreeditCallbacks;
		((XIMStyles*)parameter)->supported_styles[1] = XIMStatusCallbacks;
		((XIMStyles*)parameter)->supported_styles[2] = XIMLookupCallbacks;
		((XIMStyles*)parameter)->supported_styles[3] = XIMAuxCallbacks;
		return(NULL);
        }
	else
	    /* XGetIMValues currently does not recognize this IMValue */
	    return((char *)next);
/* comment out for now, there's only one valid IM Value now 
    }
*/
}


Display *XDisplayOfIM(im) 
    XIM	im;
{
    return (((Xim)im)->display);
}

XIM XIMOfIC(ic) 
    XIC	ic;
{
    return (((Xic)ic)->im);
}

char *XLocaleOfIM(im)
    XIM im;
{
    return(((Xim)im)->locale);
}

int translate_kana_keysyms(symbol, mb_buffer, translated_string_size)
    KeySym symbol;
    char	*mb_buffer;
    int		*translated_string_size;
{
    int		index;

    /* quick hack, should read from file to determine the mapping */
    if ((symbol >= XK_overline) && (symbol <= XK_semivoicedsound)) {
	index = symbol - XK_kana_WO;
	mb_buffer[0] = im_kana0[index];
	mb_buffer[1] = im_kana1[index];
	mb_buffer[2] = '\0'; 
	*translated_string_size = 2;
	return (ModeOn);
    } if (symbol == XK_Execute || symbol == XK_Kanji) {
	/*
	 * Very ad hoc fix for the HENKAN and KAKUTEI key support
	 * while not in the conversion mode.
	 */
	(void) strcpy(mb_buffer, " ");
	*translated_string_size = 1;
	return (ModeOn);
    } else
	*translated_string_size = 0;
	return (ModeOff);
}


/* replaces XLookupString, in charge of pre-editing
 * and calls the callbacks.
 */
int XmbLookupString(ic, event, buffer_return, bytes_buffer, keysym_return, ret_status )
    XIC ic;
    XKeyPressedEvent  *event;
    char     *buffer_return;
    int bytes_buffer;
    KeySym *keysym_return;
    Status         *ret_status;
{
    int ret;
    int imret;
    int kana_ret;
    int IML_ret;
    KeySym symbol;
    static XComposeStatus    status;
    struct iml_inst *rv;
    int nbytes_returned;
    key_struct  key_event_buffer;
    key_struct  *key_event = &key_event_buffer;
    wchar_t        wc_buffer[IM_BUFSIZE];
    register int         event_type = (event->type & 0177);
    int		wc_len;
    static char *mb_buffer_backup;
    char  mb_tmp[2];
    int		translated_string_size;

    if (mb_buffer_backup == 0)
	mb_buffer_backup = buffer_return;
    else if (mb_buffer_backup != buffer_return) {
        XLookupString(event, buffer_return, bytes_buffer, keysym_return, &status);
	strcpy(buffer_return, mb_buffer_backup);	
	free(mb_buffer_backup);
	mb_buffer_backup = 0;
	*ret_status = XLookupBoth;
	return(strlen(buffer_return));
    }
	
    /* if no ic for this window, just return */
    if (ic==NULL) {
        ret = XLookupString(event, buffer_return, bytes_buffer, keysym_return, &status);
        symbol = *keysym_return;
        /* if keysym_return is a kana key, translate to hiragana string */
        kana_ret = kbd_func(symbol, buffer_return, &translated_string_size);
        if(kana_ret==ModeOn) {
	    ret = translated_string_size;
	}
	if (ret >= bytes_buffer){
	    buffer_return[bytes_buffer-1] = '\0';
	    ret = bytes_buffer-1;
	    *ret_status = XLookupBoth;
	} else {
	    if (ret <=0) {
	        buffer_return[0]='\0';
		ret = 0;
	    	*ret_status = XLookupKeySym;
	    }
	    else {
	        buffer_return[ret] = '\0'; /* just in case */
	    	*ret_status = XLookupBoth;
	    }
	}
	return (ret);
    }

    if (((Xic)ic)->conv_on == ON) {
	if (event_type == KeyRelease) {
            /* 
             * Aplication/toolkit always needs keysym. 
             */
            ret = XLookupString(event, buffer_return, bytes_buffer, keysym_return, &status);
            /*
             * We only take care of keysym for now. Other keys which
             * generate ASCII string in buffer_return[] will be discarded
             * to avoid confusion.
             */
            if (ret <= 0) {
                buffer_return[0] = '\0';
                *ret_status = XLookupKeySym;
            }
            else
                *ret_status = XLookupNone;
            return(0);
	}
	else { /* KeyPress, call XLookupString and IMLogic */
    	    ret = XLookupString(event, buffer_return, bytes_buffer, keysym_return, &status);
    	    symbol = *keysym_return;
    	    /* if keysym_return is a kana key, translate to hiragana string */
    	    kana_ret = kbd_func(symbol, buffer_return, &translated_string_size);
            if(kana_ret==ModeOn) {
	    	ret = translated_string_size;
	    }
       	    if (ret >= bytes_buffer){
            	buffer_return[bytes_buffer-1] = '\0';
		ret = bytes_buffer-1;
                *ret_status = XLookupBoth;
            } else {
            	if (ret <=0) {
                    buffer_return[0]='\0';
		    ret = 0;
               	    *ret_status = XLookupKeySym;
		}
            	else {
                    buffer_return[ret] = '\0'; /* just in case */
                    *ret_status = XLookupBoth;
		}
       	    }

            /* send to IMLogic */
	    wc_len = mbstowcs(wc_buffer, buffer_return, IM_BUFSIZE);	
	    /* always malloc, since size 1 is never enough */
	    key_event = (key_struct *)malloc(sizeof(key_struct) +
						 sizeof(wchar_t) * (wc_len+1));
	    key_event->key = symbol;
	    key_event->length = ret;
	    key_event->event = event;
	    wscpy (key_event->key_string, wc_buffer);

            imret = IMLogic (((Xic)ic)->id, different_transaction, &rv, IML_SEND_EVENT, key_event, NULL);
	    if (imret < 0) {
		fprintf(stderr, "IMLogic failed, don't know why.....\n");
		*ret_status = XLookupNone;
	    } else {
            	IML_ret = interpret_opcode ((Xic)ic, rv, &mb_buffer_backup, bytes_buffer, event, 0);
	    	ret = strlen(mb_buffer_backup);	
		if (mb_buffer_backup != buffer_return)
		    *ret_status = XBufferOverflow;
		else if (IML_ret & IMLstring)
		    *ret_status = XLookupBoth;
                else if (IML_ret & IMLkeysym) {
                   /* IMLogic returning a keysym that it does not
                    * use; maybe a LF key that the toolkit needs
                    * even during conversion.
                    */
                    buffer_return[0] = '\0';
                    ret = 0;
                    *ret_status = XLookupKeySym;
                }
		else 
		    *ret_status = XLookupNone;
	    }
	    if(key_event != &key_event_buffer)
                free(key_event);
            return(ret);
	}
    } else { /* conv is off */ 
        ret = XLookupString(event, buffer_return, bytes_buffer, keysym_return, &status);                  
        symbol = *keysym_return;
    	/* if keysym_return is a kana key, translate to hiragana string */
    	kana_ret = kbd_func(symbol, buffer_return, &translated_string_size);
	if (kana_ret == ModeOn) {
	    ret = translated_string_size;
	}
        if (ret >= bytes_buffer){
            buffer_return[bytes_buffer-1] = '\0';
	    ret = bytes_buffer-1;
            *ret_status = XLookupBoth;
        } else {
            if (ret <=0) {
                buffer_return[0]='\0';
		ret = 0;
                *ret_status = XLookupKeySym;
	    }
            else {
                buffer_return[ret] = '\0'; /* just in case */
                *ret_status = XLookupBoth;
	    }
        }

	/* CONVERSION-ON key recognition */
	/* make sure XLookupString returns a string of at least 1 byte and
	   only look at KeyPress event then compare strings */
	if ((event_type == KeyPress) && (symbol == XK_Henkan)) {
            ((Xic)ic)->conv_on = ON;
            /* pass event to IMLogid so that it can figure out whether
             * roma/kana mode is on to update status string */
            imret = IMLogic (((Xic)ic)->id, different_transaction, &rv, IML_CONVERSION_ON, event, NULL);
            if (imret < 0) {
                fprintf(stderr, "IMLogic failed, don't know why.....");
                *ret_status = XLookupNone;
            } else { 
                IML_ret = interpret_opcode ((Xic)ic, rv, &mb_buffer_backup, bytes_buffer, event, 0);                                   
                if (mb_buffer_backup != buffer_return)
                    *ret_status = XBufferOverflow;
                else if ((IML_ret & IMLstring) || (kana_ret == ModeOn)) {
                    *ret_status = XLookupBoth;   
                    ret = strlen(mb_buffer_backup);
                } else
                    *ret_status = XLookupNone;
            }
	}
	else if ((ret > 0) &&(event_type == KeyPress)) {
	    wcstombs(mb_tmp, ((Xic)ic)->conv_on_key_string, 2);	
#ifdef SVR4
	    if (memcmp(mb_tmp,buffer_return,1)==0) {
#else
	    if (bcmp(buffer_return,mb_tmp,1)==0) {
#endif /* SVR4 */
       	    	((Xic)ic)->conv_on = ON;
                /* pass event to IMLogid so that it can figure out whether
                 * roma/kana mode is on to update status string */
                imret = IMLogic (((Xic)ic)->id, different_transaction, &rv, IML_CONVERSION_ON, event, NULL);
	    	if (imret < 0) {
		    fprintf(stderr, "IMLogic failed, don't know why.....");
		    *ret_status = XLookupNone;
	    	} else {
                    IML_ret = interpret_opcode ((Xic)ic, rv, &mb_buffer_backup, bytes_buffer, event, 0);
		    if (mb_buffer_backup != buffer_return)
		    	*ret_status = XBufferOverflow;
		    else if ((IML_ret & IMLstring) || (kana_ret == ModeOn)) {
		    	*ret_status = XLookupBoth;
        	    	ret = strlen(mb_buffer_backup);
		    } else
		    	*ret_status = XLookupNone;
	    	}
	    }
	}
    	if(key_event != &key_event_buffer)
           free(key_event);
    	return(ret);
    }
}   
 

int interpret_opcode(ic, rv, buffer_return, bytes_buffer, event, call_myself)
    Xic ic;
    iml_inst    *rv;
    char	**buffer_return;
    int		bytes_buffer;  /* space available in buffer_return */
    XKeyEvent	*event;
    int		call_myself;
{
    iml_inst 	*traverse;
    Display  	*display;
    int 	luc_ret;
    iml_inst	*myrv=0;
    key_struct  *get_key;
    wchar_t     *get_key_string;
    int		return_code=0;
    int		IML_ret;
    int		size_of_cmt_str;

    if (call_myself > 100) {
	fprintf(stderr, "Have called interpret_opcode more than 100 times, getting out of infinite loop!");
	return(0);
    }

    for (traverse=rv;
         traverse!=NULL;
         traverse=traverse->next) {
        switch (traverse->opcode & ~IMM_CB_RESULT_REQUIRED) {
            case IMM_NOP:
		return_code |= IMLnone;
                break;
            case IMM_RESET:
        	/* NOT IMPLEMENTED */
                /* reset the ic */
                /* ic->conv_on =
                   id?
                   conv_on_key?
                   choice?
                */
		return_code |= IMLnone;
                break;
            case IMM_COMMIT: {
                committed_string_t *icd = (committed_string_t *)&(traverse->operand);
                /* status == XLookupChars means there is a committed text;
                   status == XLookupKeySym means returning an unused key */
                if (icd->status == XLookupChars || icd->status == XLookupBoth){
                    size_of_cmt_str = (int)(traverse->size_of_operand);
                    if (size_of_cmt_str >= bytes_buffer) {
                        *buffer_return = (char *)malloc(size_of_cmt_str+1);
                        strncpy(*buffer_return,icd->string,size_of_cmt_str);
                        (*buffer_return)[size_of_cmt_str] = '\0';
                    }
                    else {
                        strncpy(*buffer_return,icd->string,size_of_cmt_str);
                        (*buffer_return)[size_of_cmt_str] = '\0';
                    }
                    if (strlen(*buffer_return) > 0)
                        return_code |= IMLstring;
                }
                else if (icd->status == XLookupKeySym) {
                    return_code |= IMLkeysym;
                }
                break;
            }
            case IMM_CONVERSION_OFF:
        	/* NOT IMPLEMENTED */
		/* double check that this is enough functionality */
                ic->conv_on = OFF;
		return_code |= IMLnone;
                break;
            case IMM_PREEDIT_DRAW:
		if (ic->text_draw) {
                    (ic->text_draw->callback)(ic, ic->text_draw->client_data, 
&(traverse->operand));
		    if (traverse->opcode & IMM_CB_RESULT_REQUIRED) {
        	    	if(IMLogic (ic->id, same_transaction, &myrv, IML_SEND_RESULTS, traverse, NULL) >= 0) {
			    call_myself++;
        	            return_code = interpret_opcode (ic, myrv, buffer_return, bytes_buffer, event, call_myself);
			}
		    }
		    return_code |= IMLnone;
		}
                break;
            case IMM_PREEDIT_DONE:
                if (ic->text_done) {
		    (ic->text_done->callback)(ic, ic->text_done->client_data, NULL);
		    if (traverse->opcode & IMM_CB_RESULT_REQUIRED) {
        	    	if(IMLogic (ic->id, same_transaction, &myrv, IML_SEND_RESULTS, traverse, NULL) >= 0) {
			    call_myself++;
        	            return_code = interpret_opcode (ic, myrv, buffer_return, bytes_buffer, event, call_myself);
			}
		    }
		    return_code |= IMLnone;
                }
                break;
            case IMM_LOOKUP_DRAW:
		if (ic->lookup_draw) {
                    (ic->lookup_draw->callback)(ic, ic->lookup_draw->client_data, &(traverse->operand));
		    if (traverse->opcode & IMM_CB_RESULT_REQUIRED) {
        	    	if(IMLogic (ic->id, same_transaction, &myrv, IML_SEND_RESULTS, traverse, NULL) >= 0) {
			    call_myself++;
        	            return_code = interpret_opcode (ic, myrv, buffer_return, bytes_buffer, event, call_myself);
			}
		    }
		    return_code |= IMLnone;
		}
                break;
            case IMM_AUX_DRAW:
                if (ic->aux_draw) {
                    (ic->aux_draw->callback)(ic, ic->aux_draw->client_data, &(traverse->operand));
                    if (traverse->opcode & IMM_CB_RESULT_REQUIRED) {
                        if(IMLogic (ic->id, same_transaction, &myrv, IML_SEND_RESULTS, traverse, NULL) >= 0) {
                            call_myself++;
                            return_code = interpret_opcode (ic, myrv, buffer_return, bytes_buffer, event, call_myself);
                        }   
                    }    
                    return_code |= IMLnone;
                }
                break;   
            case IMM_LOOKUP_PROCESS:
		if (ic->lookup_process) {
                    (ic->lookup_process->callback)(ic, ic->lookup_process->client_data, &(traverse->operand));           
		    luc_ret = ((XIMLookupProcessCallbackStruct *)&traverse->operand)->index_of_choice_selected;
		    if ((luc_ret==XIM_UNDETERMINED) || (luc_ret==XIM_UNKNOWN_KEYSYM)) {
		        return_code |= IMLnone;
		    }
		    else {
                        if (traverse->opcode & IMM_CB_RESULT_REQUIRED) {
		    	    /* tell imlogic which candidate is chosen */
        	    	    if(IMLogic (ic->id, same_transaction, &myrv, IML_SEND_RESULTS, traverse, NULL) >= 0) {
			    	call_myself++;
        	    	    	return_code = interpret_opcode (ic, myrv, buffer_return, bytes_buffer, event, call_myself);
			    }
			}
		    }
		}
                break;
/*
            case IMM_AUX_PROCESS:
                if (ic->aux_process) {
                    (ic->aux_process->callback)(ic, ic->aux_process->client_data, &(traverse->operand));
		    luc_ret = ((XIMLookupProcessCallbackStruct *)&traverse->operand)->index_of_choice_selected;
                    if ((luc_ret==XIM_UNDETERMINED) || (luc_ret==XIM_UNKNOWN_KEYSYM)) {
                        return_code |= IMLnone;
                    }
                    else {
                        if (traverse->opcode & IMM_CB_RESULT_REQUIRED) {
                            if (IMLogic (ic->id, same_transaction, &myrv, IML_SEND_RESULTS, traverse, NULL) >= 0) {
                            	call_myself++;
                            	return_code = interpret_opcode (ic, myrv, buffer_return, bytes_buffer, event, call_myself);
			    }
			}
                    }
                }
                break;
*/
            case IMM_LOOKUP_DONE:
		if (ic->lookup_done) {
                    (ic->lookup_done->callback)(ic, ic->lookup_done->client_data, NULL);
		    if (traverse->opcode & IMM_CB_RESULT_REQUIRED) {
        	    	if(IMLogic (ic->id, same_transaction, &myrv, IML_SEND_RESULTS, traverse, NULL) >= 0) {
			    call_myself++;
        	            return_code = interpret_opcode (ic, myrv, buffer_return, bytes_buffer, event, call_myself);
			}
		    }
		    return_code |= IMLnone;
		}
                break;
            case IMM_AUX_DONE:
                if (ic->aux_done) {
                    (ic->aux_done->callback)(ic, ic->aux_done->client_data, NULL);
                    if (traverse->opcode & IMM_CB_RESULT_REQUIRED) {
                        if(IMLogic (ic->id, same_transaction, &myrv, IML_SEND_RESULTS, traverse, NULL) >= 0) {
                            call_myself++;
                            return_code = interpret_opcode (ic, myrv, buffer_return, bytes_buffer, event, call_myself);
                        }
                    }    
                    return_code |= IMLnone;
                }
                break;   
            case IMM_PREEDIT_START:
		if (ic->text_start) {
               	    (ic->text_start->callback)(ic, ic->text_start->client_data, NULL);
		    if (traverse->opcode & IMM_CB_RESULT_REQUIRED) {
        	        if(IMLogic (ic->id, same_transaction, &myrv, IML_SEND_RESULTS, traverse, NULL) >= 0) {
			    call_myself++;
        	            return_code = interpret_opcode (ic, myrv, buffer_return, bytes_buffer, event, call_myself);
		    	}
		    }
		}
		return_code |= IMLnone;
                break;
            case IMM_STATUS_START:
                if (ic->status_start) {
                    (ic->status_start->callback)(ic, ic->status_start->client_data, NULL);
		    if (traverse->opcode & IMM_CB_RESULT_REQUIRED) {
       			if(IMLogic (ic->id, same_transaction, &myrv, IML_SEND_RESULTS, traverse, NULL) >= 0) {
			    call_myself++;
        	            return_code = interpret_opcode (ic, myrv, buffer_return, bytes_buffer, event, call_myself);
		        }
		    }
		}
		return_code |= IMLnone;
                break;
            case IMM_LOOKUP_START:
		if (ic->lookup_start) {
               	    (ic->lookup_start->callback)(ic, ic->lookup_start->client_data, &(traverse->operand));
		    if (traverse->opcode & IMM_CB_RESULT_REQUIRED) {
        	        if(IMLogic (ic->id, same_transaction, &myrv, IML_SEND_RESULTS, traverse, NULL) >= 0) {
			    call_myself++;
        	            return_code = interpret_opcode (ic, myrv, buffer_return, bytes_buffer, event, call_myself);
		    	}
		    }
		}
		return_code |= IMLnone;
                break;
            case IMM_AUX_START:
		if (ic->aux_start) {
               	    (ic->aux_start->callback)(ic, ic->aux_start->client_data, &(traverse->operand));
		    if (traverse->opcode & IMM_CB_RESULT_REQUIRED) {
        	        if(IMLogic (ic->id, same_transaction, &myrv, IML_SEND_RESULTS, traverse, NULL) >= 0) {
			    call_myself++;
        	    	    return_code = interpret_opcode (ic, myrv, buffer_return, bytes_buffer, event, call_myself);
		    	}
		    }
		}
		return_code |= IMLnone;
                break;
            case IMM_KEY_INFO:
		/* should never come here, special cased in XCreateIC */
                /* set the conversion_on key */
    		/* imlogic can only return a wchar_t string, need to solve 
		   the keysym problem for beta.  Using hard-coded hack to 
		   look for conv-on key. 
		*/
        	get_key = (key_struct *)&(traverse->operand);
        	get_key_string = get_key->key_string;
        	wscpy((wchar_t *)(ic->conv_on_key_string),(wchar_t *)get_key_string);
		return_code |= IMLnone;
                break;
            case IMM_PUT_QUEUE:
		/* only set ic->conv_on to ON in XmbLookupString */
		if (event) { /* make sure event is non NULL */
		    display =(Display *)(XDisplayOfIM((XIM)XIMOfIC(ic)));
		    XPutBackEvent(display, event);
		    return_code |= IMLnone;
		}
                break;
            case IMM_STATUS_DRAW:
		if (ic->status_draw) {
                    (ic->status_draw->callback)(ic, ic->status_draw->client_data, &(traverse->operand));
		    if (traverse->opcode & IMM_CB_RESULT_REQUIRED) {
        	    	if(IMLogic (ic->id, same_transaction, &myrv, IML_SEND_RESULTS, traverse, NULL) >= 0) {
			    call_myself++;
        	            return_code = interpret_opcode (ic, myrv, buffer_return, bytes_buffer, event, call_myself);
			}
		    }
		return_code |= IMLnone;
		}
                break;
            case IMM_STATUS_DONE:
                if (ic->status_done) {
		    (ic->status_done->callback)(ic, ic->status_done->client_data, NULL);
		    if (traverse->opcode & IMM_CB_RESULT_REQUIRED) {
        	    	if(IMLogic (ic->id, same_transaction, &myrv, IML_SEND_RESULTS, traverse, NULL) >= 0) {
			    call_myself++;
        	            return_code = interpret_opcode (ic, myrv, buffer_return, bytes_buffer, event, call_myself);
			}
		    }
		return_code |= IMLnone;
                }
                break;
            default:
                break;
          }
    }
    return(return_code);
}

