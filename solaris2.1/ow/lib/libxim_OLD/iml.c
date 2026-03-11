/* 
*     @(#)iml.c 1.9 91/06/18  
* $@$3$N18:14:55!%$%k$O4A;z$r4^$_$^$9(J 
* This file contains Kanji code.
*/
#include <stdio.h>
#include <euc.h>
#include <widec.h>
#include <locale.h>
#include <X11/X.h>
#include <X11/Xlib.h>
#include <X11/keysym.h>
#include <mle/cm.h>
#include <mle/env.h>
#include <pwd.h>
#include <grp.h>
#include <xim/immgr_cb.h>
#include <xim/immgr_ic.h>
#include "iml_proto.h"
#include "iml_private.h"

/*
 * 
 */
extern imlogic_session_t *imlogic_session ;

Status
    IMLogic(id, transaction, rv, opcode, operand1, operand2)
int id ;
IMTransaction transaction ; /* For imm_send_result support */
iml_inst **rv ; /* buffer return */
IML_Opcode opcode ;
caddr_t operand1 ;
caddr_t operand2 ;
{
    imlogic_session_t *session ;
    static iml_inst XX_inst ; /* In case of worng session id */

    if(!imlogic_session)
      iml_configure();

    if(opcode != IML_OPEN){
	if((session = get_iml_session(id)) < 0 ){
	    /*
	     * This should be a fatal error
	     */
	    *rv = &XX_inst ;
	    (*rv)->opcode = IMM_NOP ;
	    (*rv)->next = NULL ;
	    return(0) ;
	}
	if( transaction == different_transaction ){
	    if(!session->remainder){
		release_slot(id);
	    }
	}
    }
    switch(opcode){
      case IML_OPEN:
	iml_trace(id,"IML_OPEN",0);
	id = iml_open(id, rv) ;
	return id ;
	break;
      case IML_CLOSE:
	iml_trace(id,"IML_CLOSE",0);
	iml_close(session, rv) ;
	break;
      case IML_RESET:
	iml_trace(id,"IML_RESET",0);
	iml_reset(session, rv) ;
	break;
      case IML_GET_KEY:
	iml_trace(id,"IML_GET_KEY",0);
	iml_get_key(session, rv, (IML_get_key *)operand1);
	break;
      case IML_GET_KEY_MAP:
	iml_trace(id,"IML_GET_KEY_MAP",0);
	iml_get_key_map(session, rv, operand1, operand2);
	break;
      case IML_SET_KEY:
	iml_trace(id,"IML_SET_KEY",0);
	iml_set_key(session, rv, (IML_get_key *)operand1, (key_struct *)operand2);
	break;
      case IML_SET_KEY_MAP:
	iml_trace(id,"IML_SET_KEY_MAP",0);
	iml_set_key_map(session, rv, operand1, operand2);
	break;
      case IML_SEND_EVENT:
	iml_trace(id,"IML_SEND_EVENT",((key_struct*)operand1)->key_string);
	iml_send_event(session, rv, (key_struct *)operand1);
	break;
      case IML_SET_KEYBOARD_STATE:
	iml_trace(id,"IML_SET_KEYBOARD_STATE",0);
	iml_set_keyboard_state(session, rv, operand1, operand2);
	break;
      case IML_CONVERSION_ON:
	iml_trace(id,"IML_CONVERSION_ON",0);
	iml_conversion_on(session,rv);
	break ;
      case IML_SEND_RESULTS:
	iml_trace(id,"IML_SEND_RESULTS",0);
	iml_send_results(session,rv,(iml_inst *)operand1);
	break ;
      case IML_COMMIT:
        iml_trace(id,"IML_COMMIT",0);
        iml_send_commit(session,rv);
        break;
      default:
	iml_trace(id,"IML_UNKNOWN",0);
	return(IMLERR_UNKNOWN_OPCODE);
	break;
    }	
    return(0) ;
}
