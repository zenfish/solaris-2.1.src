
/* 
 *     @(#)iml_jle103.c 1.18 91/09/19  
 * $@$3$N15:21:10!%$%k$O4A;z$r4^$_$^$9(J 
  * This file contains Kanji code.
  */
#include <stdio.h>
#include <stdlib.h>
#ifdef SVR4
#include <sys/utsname.h>
#include <sys/systeminfo.h>
#endif /* SVR4 */
#include <euc.h>
#include <widec.h>
#include <locale.h>
#include <X11/X.h>
#include <X11/Xlib.h>
#include <X11/keysym.h>
#include <mle/cm.h>
#include <mle/env.h>
#include <mle/cmkeys.h>
#include <pwd.h>
#include <grp.h>
#include <xim/immgr_cb.h>
#include <xim/immgr_ic.h>
#include "iml_proto.h"
#include "iml_private.h"

#ifndef ENV_SET_SIMPLE_MODE
/*
 * This is for ALE support. JLE header file does not contains this
 * declaration.
 * ENV_SET_SIMPLE_MODE((e_char *)ce_string) sets the mode to ce_string,
 * ENV will display the corresponding string for the mode.
 */
#	define ENV_SET_SIMPLE_MODE     117
#endif

extern struct cm_to_env *cm_put();
/*
 * imlogic_session link terminal
 */
extern imlogic_session_t *imlogic_session  ;
/*
 * 
 */
static key_struct *KeyEvent ; /* This is a hack for send_result */

jle103_send_event(session, rrv, key_event)
imlogic_session_t *session ;
iml_inst **rrv ;
key_struct *key_event ;
{
    static struct cm_to_env cte ;
    static struct cm_to_env *ctep = &cte ;
    static struct env_to_cm etc ;
#define functionKey(keysym,s) 
#ifdef notdef
    if(!(session->engine_status & CONVERSION_ON)) {
	make_conversion_on(session, rrv);
    }
#endif
    if(key_event->event->type != KeyPress){
	fake_nop_inst(session, rrv, key_event);
	return;
    }	
/*
 * How come these type of stupid up revision is needed?
 * We have to use 2nd generation of WHOLE XIM implementation
 * Buy back is just waisting time.
 * And this buy back can not be done by just copying from 2nd generation
 * XIM code. This is like yet another reimplementation .
 * How can people like to spend?
 */
    if(key_event){
        session->event = key_event->event ;
	session->keysym   = key_event->key ;
    }
/************/
    KeyEvent = key_event ; /* save KeyEvent */
    switch(key_event->key){
	/*
	 * IMLogic doesn't want to lookup X keysym but immgr is not 
	 * enough smart so IMLogic have to lookup X keysym.
	 */
      case XK_Shift_L:
      case XK_Shift_R:
      case XK_Control_L:
      case XK_Control_R:
      case XK_Caps_Lock:
      case XK_Shift_Lock:
      case XK_Meta_L:
      case XK_Meta_R:
      case XK_Alt_L:
      case XK_Alt_R:
      case XK_Super_L:
      case XK_Super_R:
      case XK_Hyper_L:
      case XK_Hyper_R:
	/*
	 * Only modifier key is coming..
	 */
	fake_nop_inst(session, rrv, key_event);
	return;
	/*
	 * Function Key Operations
	 */
      case XK_Multi_key: /* 0xFF20  Multi-key character compose */
	functionKey( XK_Multi_key, "XK_Multi_key");
	break;
      case XK_Kanji: /* 0xFF21	Kanji, Kanji convert */
	functionKey( XK_Kanji, "XK_Kanji");
	etc.ec_key = 0xb002 | CM_BF_START ;
	goto VALID;
	break;
      case XK_Muhenkan: /* 0xFF22   Cancel Conversion */
	functionKey( XK_Muhenkan, "XK_Muhenkan");
	break;
      case XK_Henkan_Mode: /* 0xFF23  Start/Stop Conversion */
	functionKey( XK_Henkan_Mode, "XK_Henkan_Mode");
	etc.ec_key = 0xb003 | CM_BF_START ;
	goto VALID;
	break;
      case XK_Romaji: /* 0xFF24   to Romaji */
	functionKey( XK_Romaji, "XK_Romaji");
	break;
      case XK_Hiragana: /* 0xFF25   to Hiragana */
	functionKey( XK_Hiragana, "XK_Hiragana");
	break;
      case XK_Katakana: /* 0xFF26   to Katakana */
	functionKey( XK_Katakana, "XK_Katakana");
	break;
      case XK_Hiragana_Katakana: /* 0xFF27  Hiragana/Katakana toggle */
	functionKey( XK_Hiragana_Katakana, "XK_Hiragana_Katakana");
	break;
      case XK_Zenkaku: /* 0xFF28   to Zenkaku */
	functionKey( XK_Zenkaku, "XK_Zenkaku");
	break;
      case XK_Hankaku: /* 0xFF29   to Hankaku */
	functionKey( XK_Hankaku, "XK_Hankaku");
	break;
      case XK_Zenkaku_Hankaku: /* 0xFF2A   Zenkaku/Hankaku toggle */
	functionKey( XK_Zenkaku_Hankaku, "XK_Zenkaku_Hankaku");
	break;
      case XK_Touroku: /* 0xFF2B   Add to Dictionary */
	functionKey( XK_Touroku, "XK_Touroku");
	break;
      case XK_Massyo: /* 0xFF2C   Delete from Dictionary */
	functionKey( XK_Massyo, "XK_Massyo");
	break;
      case XK_Kana_Lock: /* 0xFF2D  Kana Lock */
	functionKey( XK_Kana_Lock, "XK_Kana_Lock");
	break;
      case XK_Kana_Shift: /* 0xFF2E  Kana Shift */
	functionKey( XK_Kana_Shift, "XK_Kana_Shift");
	break;
      case XK_Eisu_Shift: /* 0xFF2F  Alphanumeric Shift */
	functionKey( XK_Eisu_Shift, "XK_Eisu_Shift");
	break;
      case XK_Eisu_toggle: /* 0xFF30  Alphanumeric toggle */
	functionKey( XK_Eisu_toggle, "XK_Eisu_toggle");
	break;
      case XK_Home: /* 	0xFF50 */
	functionKey( XK_Home, "XK_Home");
	break;
      case XK_Left: /* 	0xFF51 Move left, left arrow */
	functionKey( XK_Left, "XK_Left");
	break;
      case XK_Up: /* 	0xFF52	/* Move up, up arrow */
	functionKey( XK_Up, "XK_Up");
	break;
      case XK_Right: /* 0xFF53	/* Move right, right arrow */
	functionKey( XK_Right, "XK_Right");
	break;
      case XK_Down: /* 	0xFF54	/* Move down, down arrow */
	functionKey( XK_Down, "XK_Down");
	break;
      case XK_Prior: /* 0xFF55	/* Prior, previous */
	functionKey( XK_Prior, "XK_Prior");
	break;
      case XK_Next: /* 	0xFF56	/* Next */
	functionKey( XK_Next, "XK_Next");
	break;
      case XK_End: /* 	0xFF57	/* EOL */
	functionKey( XK_End, "XK_End");
	break;
      case XK_Begin: /* 0xFF58	/* BOL */
	functionKey( XK_Begin, "XK_Begin");
	break;
      case XK_Select: /* 0xFF60	 Select, mark */
	functionKey( XK_Select, "XK_Select");
	break;
      case XK_Print: /* 0xFF61 */
	functionKey( XK_Print, "XK_Print");
	break;
      case XK_Execute: /* 0xFF62  Execute, run, do */
	functionKey( XK_Execute, "XK_Execute");
	etc.ec_key = 0xb001 | CM_BF_START ;
	goto VALID;
	break;
      case XK_Insert: /* 0xFF63	 Insert, insert here */
	functionKey( XK_Insert, "XK_Insert");
	break;
      case XK_Undo: /* 	0xFF65	Undo, oops */
	functionKey( XK_Undo, "XK_Undo");
	break;
      case XK_Redo: /* 	0xFF66	redo, again */
	functionKey( XK_Redo, "XK_Redo");
	break;
      case XK_Menu: /* 	0xFF67 */
	functionKey( XK_Menu, "XK_Menu");
	break;
      case XK_Find: /* 	0xFF68	 Find, search */
	functionKey( XK_Find, "XK_Find");
	break;
      case XK_Cancel: /* 0xFF69	Cancel, stop, abort, exit */
	functionKey( XK_Cancel, "XK_Cancel");
	break;
      case XK_Help: /* 	0xFF6A	Help, ? */
	functionKey( XK_Help, "XK_Help");
	break;
      case XK_Break: /* 0xFF6B */
	functionKey( XK_Break, "XK_Break");
	break;
      case XK_Mode_switch: /* 0xFF7E Character set switch */
	/* case XK_script_switch: 0xFF7E Alias for mode_switch */
	functionKey( XK_Mode_switch, "XK_Mode_switch");
	/*
	 * We should not pass this to CM.
	 */
#ifdef notdef
	etc.ec_key = 0xb003 | CM_BF_START ;
	goto VALID;
#endif
	break;
      case XK_Num_Lock: /* 0xFF7F */
	functionKey( XK_Num_Lock, "XK_Num_Lock");
	break;
      case XK_KP_Space: /* 0xFF80	 space */
	functionKey( XK_KP_Space, "XK_KP_Space");
	break;
      case XK_KP_Tab: /* 0xFF89 */
	functionKey( XK_KP_Tab, "XK_KP_Tab");
	break;
      case XK_KP_Enter: /* 0xFF8D enter */
	functionKey( XK_KP_Enter, "XK_KP_Enter");
	break;
      case XK_KP_F1: /* 0xFF91	PF1, KP_A, ... */
	functionKey( XK_KP_F1, "XK_KP_F1");
	break;
      case XK_KP_F2: /* 0xFF92 */
	functionKey( XK_KP_F2, "XK_KP_F2");
	break;
      case XK_KP_F3: /* 0xFF93 */
	functionKey( XK_KP_F3, "XK_KP_F3");
	break;
      case XK_KP_F4: /* 0xFF94 */
	functionKey( XK_KP_F4, "XK_KP_F4");
	break;
      case XK_KP_Equal: /* 0xFFBD  equals */
	functionKey( XK_KP_Equal, "XK_KP_Equal");
	break;
      case XK_KP_Multiply: /* 0xFFAA */
	functionKey( XK_KP_Multiply, "XK_KP_Multiply");
	break;
      case XK_KP_Add: /* 0xFFAB */
	functionKey( XK_KP_Add, "XK_KP_Add");
	break;
      case XK_KP_Separator: /* 0xFFAC separator, often comma */
	functionKey( XK_KP_Separator, "XK_KP_Separator");
	break;
      case XK_KP_Subtract: /* 0xFFAD */
	functionKey( XK_KP_Subtract, "XK_KP_Subtract");
	break;
      case XK_KP_Decimal: /* 0xFFAE */
	functionKey( XK_KP_Decimal, "XK_KP_Decimal");
	break;
      case XK_KP_Divide: /* 0xFFAF */
	functionKey( XK_KP_Divide, "XK_KP_Divide");
	break;
      case XK_KP_0: /* 	0xFFB0 */
	functionKey( XK_KP_0, "XK_KP_0");
	break;
      case XK_KP_1: /* 	0xFFB1 */
	functionKey( XK_KP_1, "XK_KP_1");
	break;
      case XK_KP_2: /* 	0xFFB2 */
	functionKey( XK_KP_2, "XK_KP_2");
	break;
      case XK_KP_3: /* 	0xFFB3 */
	functionKey( XK_KP_3, "XK_KP_3");
	break;
      case XK_KP_4: /* 	0xFFB4 */
	functionKey( XK_KP_4, "XK_KP_4");
	break;
      case XK_KP_5: /* 	0xFFB5 */
	functionKey( XK_KP_5, "XK_KP_5");
	break;
      case XK_KP_6: /* 	0xFFB6 */
	functionKey( XK_KP_6, "XK_KP_6");
	break;
      case XK_KP_7: /* 	0xFFB7 */
	functionKey( XK_KP_7, "XK_KP_7");
	break;
      case XK_KP_8: /* 	0xFFB8 */
	functionKey( XK_KP_8, "XK_KP_8");
	break;
      case XK_KP_9: /*  0xFFB9 */
	functionKey( XK_KP_9, "XK_KP_9");
	break;
      case XK_F1:
	functionKey(XK_F1,"XK_F1");
	break;
      case XK_F2:
	functionKey(XK_F2,"XK_F2");
	break;
      case XK_F3:
	functionKey(XK_F3,"XK_F3");
	break;
      case XK_F4:
	functionKey(XK_F4,"XK_F4");
	break;
      case XK_F5:
	functionKey(XK_F5,"XK_F5");
	break;
      case XK_F6:
	functionKey(XK_F6,"XK_F6");
	break;
      case XK_F7:
	functionKey(XK_F7,"XK_F7");
	break;
      case XK_F8:
	functionKey(XK_F8,"XK_F8");
	break;
      case XK_F9:
	functionKey(XK_F9,"XK_F9");
	break;
      case XK_F10:
	functionKey(XK_F10,"XK_F10");
	break;
      case XK_F11: /* XK_L1 */
	functionKey(XK_F11,"XK_F11");
	break;
      case XK_F12: /* XK_L2 */
	functionKey(XK_F12,"XK_F12");
	break;
      case XK_F13: /* XK_L3 */
	functionKey(XK_F13,"XK_F13");
	break;
      case XK_F14: /* XK_L4 */
	functionKey(XK_F14,"XK_F14");
	break;
      case XK_F15: /* XK_L5 */
	functionKey(XK_F15,"XK_F15");
	break;
      case XK_F16: /* XK_L6 */
	functionKey(XK_F16,"XK_F16");
	break;
      case XK_F17: /* XK_L7 */
	functionKey(XK_F17,"XK_F17");
	break;
      case XK_F18: /* XK_L8 */
	functionKey(XK_F18,"XK_F18");
	break;
      case XK_F19: /* XK_L9 */
	functionKey(XK_F19,"XK_F19");
	break;
      case XK_F20: /* XK_L10 */
	functionKey(XK_F20,"XK_F20");
	break;
      case XK_F21: /* XK_R1 */
	functionKey(XK_F21,"XK_F21");
	break;
      case XK_F22: /* XK_R2 */
	functionKey(XK_F22,"XK_F22");
	break;
      case XK_F23: /* XK_R3 */
	functionKey(XK_F23,"XK_F23");
	break;
      case XK_F24: /* XK_R4 */
	functionKey(XK_F24,"XK_F24");
	break;
      case XK_F25: /* XK_R5 */
	functionKey(XK_F25,"XK_F25");
	break;
      case XK_F26: /* XK_R6 */
	functionKey(XK_F26,"XK_F26");
	break;
      case XK_F27: /* XK_R7 */
	functionKey(XK_F27,"XK_F27");
	break;
      case XK_F28: /* XK_R8 */
	functionKey(XK_F28,"XK_F28");
	break;
      case XK_F29: /* XK_R9 */
	functionKey(XK_F29,"XK_F29");
	break;
      case XK_F30: /* XK_R10 */
	functionKey(XK_F30,"XK_F30");
	break;
      case XK_F31: /* XK_R11 */
	functionKey(XK_F31,"XK_F31");
	break;
      case XK_F32: /* XK_R12 */
	functionKey(XK_F32,"XK_F32");
	break;
      case XK_R13: /* XK_F33 */
	functionKey(XK_R13,"XK_R13");
	break;
      case XK_F34: /* XK_R14 */
	functionKey(XK_F34,"XK_F34");
	break;
      case XK_F35: /* XK_R15 */
	functionKey(XK_F35,"XK_F35");
	break;
      default:	
	etc.ec_key = key_event->key_string[0]; /* toriaezu.... */
VALID:
	etc.ec_operation = CM_SIMPLE_EVENT ;
	etc.ec_next = NULL ;
	if(session->remainder){
	    *rrv = session->remainder ;
	    session->remainder = NULL ;
	    iml_post_proc(session->session_id, session, rrv, key_event);
	    return;
	}
	ctep = cm_put(session->language_engine, session->session_id, &etc);
	eval_cm_to_env_packet(session, ctep, rrv, key_event);
	return;
    }
    fake_nop_inst(session, rrv, key_event);
}
static
fake_nop_inst(session, rrv)
imlogic_session_t *session;
iml_inst **rrv ;
{
    *rrv = (iml_inst *)salloc_slot(session, sizeof(iml_inst));
    (*rrv)->opcode = IMM_NOP ;
    (*rrv)->next = NULL ;
    return ;
}
    
jle103_set_key(session, rrv, key)
imlogic_session_t *session;
iml_inst **rrv;
IML_get_key *key;
{
    iml_generic_get_key(session, rrv, key);
}

jle103_set_key_map(session, rrv, key, key_info)
imlogic_session_t *session;
iml_inst **rrv;
IML_get_key key;
key_struct *key_info;
{
iml_generic_set_key_map(session, rrv, key, key_info) ;

}
    
jle103_get_key(session, rrv, key)
imlogic_session_t *session;
iml_inst **rrv;
IML_get_key *key;
{
    iml_generic_get_key(session, rrv, key);
    return(0);
}
jle103_get_key_map(session, rrv, key, key_info)
imlogic_session_t *session;
iml_inst **rrv;
IML_get_key key;
key_struct *key_info;
{
iml_generic_get_key_map(session, rrv, key, key_info);

}

jle103_set_keyboard_state(session, rrv, key_buttons)
imlogic_session_t *session;
iml_inst **rrv;
IMKeyState *key_buttons;
{
    iml_generic_set_keyboard_state(session, rrv, key_buttons);
}

jle103_conversion_on(session, rrv)
imlogic_session_t *session;
iml_inst **rrv ;
{
    if(session->remainder){
	*rrv = session->remainder ;
	session->remainder = NULL ;
	return;
    }
    make_conversion_on(session, rrv);
}

jle103_send_results(session, rrv, results)
imlogic_session_t *session;
iml_inst **rrv ;
iml_inst *results ;
{
    XIMLookupStartCallbackStruct *ls;
    XIMLookupProcessCallbackStruct *lp;
    static struct cm_to_env cte ;
    
    if(results->opcode & IMM_CB_RESULT_REQUIRED){
	results->opcode &= ~IMM_CB_RESULT_REQUIRED ;
	switch(results->opcode){
	  case IMM_LOOKUP_START:
	    ls = (XIMLookupStartCallbackStruct *)& results->operand ;
	    if(session->WhoIsMaster == HasNotBeenNegotiated) {
	      session->WhoIsMaster =  ls->WhoIsMaster ;
	    } else {
		break;
	    }
	    /*
	     * Obey CBPreferrence
	     */
	    session->XIMPreference = session->CBPreference ;
	    break;
	  case IMM_LOOKUP_PROCESS:
	    lp = (XIMLookupProcessCallbackStruct *)& results->operand ;
	    iml_set_choice(session, rrv, lp->index_of_choice_selected,KeyEvent);
	    return;
	  default:
	    break;
	}
	*rrv = (iml_inst *)salloc_slot(session, sizeof(iml_inst));
	(*rrv)->opcode = IMM_NOP ;
	(*rrv)->next = NULL ;
	return ;

    }
}
jle103_open(cm_id, rrv)
int cm_id ;
iml_inst **rrv;
{
    register imlogic_session_t *s ;
    register imlogic_session_t *ss = NULL ;
    iml_inst **rv ;
    register session_id ;
    
    s = imlogic_session ; 
    if(s->next != (void *)-1){
	while(s){
	    if(s->session_id == -2)
	      break;
	    ss = s ;
	    s = ss->next ;
	}
	if(s){
#ifdef SVR4
	    memset(s, 0 ,sizeof(imlogic_session_t));
#else
	    bzero(s, sizeof(imlogic_session_t));
#endif /* SVR4 */
	} else {
	    s = (imlogic_session_t *)calloc(1,sizeof(imlogic_session_t));
	}
	if(ss)
	  ss->next = s ;
    }
    s->current_region.region = -1 ;
    s->current_region.next = 0 ;
    s->current_region.prev = 0 ;    
    s->StatusStringRemainBuffer.buf = (wchar_t *)
      calloc(sizeof(wchar_t), DEFAULTStatusStringRemainBufferSize);
    s->StatusStringRemainBuffer.size = DEFAULTStatusStringRemainBufferSize;
    
    session_id = create_session(cm_id, rrv, s);
    if(session_id < 0 ){
	if(ss)
	  ss->next = NULL ;
	free(s->StatusStringRemainBuffer.buf);
	free(s) ;
    } else {
	s->PartialUpdateText.string.wide_char = 
	    (wchar_t *)calloc(sizeof(wchar_t), DEFAULTPartialUpdateTextLength);
	s->PartialUpdateText.feedback = (XIMFeedback *)
	    calloc(sizeof(XIMFeedback), DEFAULTPartialUpdateTextLength);
	s->PartialUpdateTextLength = DEFAULTPartialUpdateTextLength;

	if (s->engine_status & IMPLICIT_CONVERSION_ON){
	    rv = (iml_inst**)find_tail_of_iml_inst_link(rrv);
	    make_conversion_on(s, rv);
	}
    }
    return(session_id);
}
make_conversion_on(session, rrv)
imlogic_session_t *session ;
iml_inst **rrv ;
{
    struct cm_to_env *ctep ;
    struct env_to_cm *etcp ;
    
    session->engine_status |= CONVERSION_ON ;
    etcp = (struct env_to_cm *)salloc_slot(session,
					  sizeof(struct env_to_cm));
#ifdef SVR4
    memset(etcp, 0, sizeof(struct env_to_cm));
#else
    bzero(etcp, sizeof(struct env_to_cm));
#endif /* SVR4 */
    etcp->ec_operation = CM_CMON ;
    etcp->ec_next = NULL ;
    ctep = cm_put(session->language_engine, session->session_id, etcp);
    eval_cm_to_env_packet(session, ctep, rrv, (key_struct *) 0);
    
}
static
  create_session(cm_id, rrv, session)
int cm_id ;
iml_inst **rrv;
imlogic_session_t *session ;

{
    struct cm_initstruct cm_initvalue ;
    struct cm_to_env *cte ;
    int session_id ;
    
    construct_cm_initial_data(& cm_initvalue);
    session_id = cm_open(cm_id, & cm_initvalue, &cte);
    if(session_id == -1 ) {
	return(IMLERR_CANNOT_OPEN);
    } else {
	session->next = NULL ;
	session->language_engine = cm_id ;
	session->session_id = session_id ;
    }
    init_status_string(session, (unsigned char *)JLE103_STATUS_STRING_FILE);
    eval_cm_to_env_packet(session, cte, rrv, KeyEvent);
    return(session_id);
}

static
  construct_cm_initial_data(cm_initp)
struct cm_initstruct *cm_initp;
{
    struct group   *gp;
    struct passwd  *pp;
    static char     host_name[64];
#ifdef SVR4
    static char     id_string[64];
#endif /* SVR4 */
    
    cm_initp->env_value = (e_char *) NULL;
    cm_initp->usr_auth_info.uid = getuid();
    cm_initp->usr_auth_info.gid = getgid();
#ifdef SVR4
    sysinfo(SI_HW_SERIAL, id_string, sizeof(id_string));
    cm_initp->usr_auth_info.hid = atoi(id_string);
#else
    cm_initp->usr_auth_info.hid = gethostid();
#endif /* SVR$ */
    pp = getpwuid(getuid());
    if (pp != (struct passwd *)NULL)
      cm_initp->usr_auth_info.user_name = pp->pw_name;
    else
      cm_initp->usr_auth_info.user_name = (char *)NULL;
    gp = getgrgid(getgid());
    if (gp != (struct group *)NULL)
      cm_initp->usr_auth_info.grp_name = gp->gr_name;
    else
      cm_initp->usr_auth_info.grp_name = (char *)NULL;
#ifdef SVR4
    sysinfo(SI_HOSTNAME, host_name, sizeof(host_name));
#else
    gethostname(host_name, sizeof(host_name));
#endif /* SVR4 */
    cm_initp->usr_auth_info.host_name = host_name;
}

static iml_inst **
  eval_it(session_id, session, cte, rrv, key_event)
int session_id ;
imlogic_session_t *session ;
register struct cm_to_env *cte;
iml_inst **rrv;
key_struct *key_event ;
{
    int      HowManyPacket = FALES;
    register struct cm_to_env *rp = cte ;
    iml_inst *lp = 0, *clp = 0;
    int size_of_operand ;
    int i ;
    int pseudoIMpacket = 0 ; /* tell don't get from LE packet que */
    int pseudoLEpacket = 0 ; /* tell don't put to IM packet que */
    XIMPreeditDrawCallbackStruct *p ;
    wchar_t * wc_text ;
    int remainder = 0 ;
    int simple = 0 ;
    
    while( rp ) {
	switch (rp->ce_operation) {
	  case ENV_COMMIT:
#ifdef notdef
	    if(get_current_region(session) != PREEDIT){
		fprintf(stderr,"Got ENV_COMMIT not in PREEDIT REGION\n");
	    }
#endif
	    switch(remainder & (PRE_EDIT_DONE_REQUIRED|IMM_COMMIT_REQUIRED)){
	      case NULL:
		pseudoIMpacket ++ ;
		remainder |= PRE_EDIT_DONE_REQUIRED ;
		
		lp=(iml_inst*)salloc_slot(session, sizeof(iml_inst) +
					 sizeof(XIMPreeditDrawCallbackStruct));
		lp->opcode = IMM_PREEDIT_DRAW ;
		lp->next = NULL ;
		p = (XIMPreeditDrawCallbackStruct*)&(lp->operand);
		p->chg_first = 0 ;
		p->chg_length = session->PartialUpdateText.length;
		p->caret = 0 ;
                p->text = (XIMText *)salloc_slot(session, sizeof(XIMText));
		p->text->length = 0;
		p->text->feedback = (XIMFeedback *)NULL; /* because length == 0 */
		p->text->string.wide_char = (wchar_t *)NULL;
		p->text->encoding_is_wchar = True ;
		p->text->visible_pos = 0;
		switch(rp->ce_v_type){
		  case POS_END:
		    default:
		    p->text->visible_type = XIMVisiblePosEnd ;
		    break ;
		  case POS_START:
		    p->text->visible_type = XIMVisiblePosStart ;
		    break ;
		  case POS_MID:
		    p->text->visible_type = XIMVisiblePosMid ;
		    break ;
		}
		
		session->PartialUpdateText.length =  p->text->length ;
		imm_trace("IMM_PREEDIT_DRAW(pseudo:erase)",0,p->chg_length);
		break;
	      case PRE_EDIT_DONE_REQUIRED:
		pseudoIMpacket ++ ;
		remainder &= ~PRE_EDIT_DONE_REQUIRED ;
		remainder |= IMM_COMMIT_REQUIRED ;
		
		lp=(iml_inst*)salloc_slot(session, sizeof(iml_inst));
		lp->opcode = IMM_PREEDIT_DONE ;
		lp->next = NULL ;
		lp->size_of_operand = 0 ;
		imm_trace("IMM_PREEDIT_DONE(pseudo)",0,p->chg_length);
		pop_current_region(session);

		/* Clear the partial update cache */
#ifdef SVR4
		memset(session->PartialUpdateText.string.wide_char, 0,
		    sizeof(wchar_t) * session->PartialUpdateTextLength);
		memset(session->PartialUpdateText.feedback, 0,
		    sizeof(XIMFeedback) * session->PartialUpdateTextLength);
#else
		bzero(session->PartialUpdateText.string.wide_char, 
		    sizeof(wchar_t) * session->PartialUpdateTextLength);
		bzero(session->PartialUpdateText.feedback,
		    sizeof(XIMFeedback) * session->PartialUpdateTextLength);
#endif /* SVR4 */

		break ;
	      case IMM_COMMIT_REQUIRED:
#ifdef first_generation_stupit_xim
#ifdef COMMITTED_STRING_IS_WCHAR

		size_of_operand = (strlen(rp->ce_string)+sizeof(char)
				   )*sizeof(wchar_t) ;
		lp = (iml_inst *)salloc_slot(session, size_of_operand +
					    sizeof(iml_inst) );
		mbstowcs(&lp->operand, rp->ce_string, size_of_operand) ;

#else /* COMMITED STRING SOULD BE MULTI BYTE */
		
		size_of_operand = (strlen(rp->ce_string)+sizeof(char)) ;
		lp = (iml_inst *)salloc_slot(session, size_of_operand +
					    sizeof(iml_inst) );
		strncpy(&lp->operand, rp->ce_string, size_of_operand) ;
#endif
		lp->opcode = IMM_COMMIT ;
		lp->next = NULL ;
		lp->size_of_operand = size_of_operand ;
		imm_trace("IMM_COMIT",&lp->operand,size_of_operand);
#else
		/*
		 * Buying back from 2nd generation XIM.
		 * How come do I have to buy back to 1st generation code?
		 * We have complete working new XIM set.
		 * I can not believe that. STUPID!!
		 */
	        imm_trace("IMM_COMIT(off)",rrv,*rrv);
		_iml_make_commit_inst(session, &lp,
			 strlen(rp->ce_string), rp->ce_string);

#endif
		break;
	      default:
		IMLogicError("Unexpected remainder in IMM_COMMIT");
	    }
	    break ;
	    
	  case ENV_SET_CURRENT_REGION:
	    i = get_current_region(session);
	    
	    switch(rp->ce_region){
	      case INTERM_REGION:
		lp=(iml_inst *)salloc_slot(session,
					  sizeof(IMM_Region)+sizeof(iml_inst));
		if(i == PREEDIT ){
		    imm_trace("IMM_SET_REGION(PREEDIT)changed to NOP",0,0);
		    lp->opcode = IMM_NOP ;
		    lp->next = NULL ;
		    break ;
		} else {
		    imm_trace("IMM_PREEDIT_START",0,0);
		    put_current_region(session, PREEDIT) ;
		    lp->opcode = IMM_PREEDIT_START ;
		    lp->next = NULL ;
		}
		break;
	      case MISC_REGION:
#ifdef notdef
		lp=(iml_inst *)salloc_slot(session,sizeof(iml_inst)+
			sizeof(IMM_Region)+sizeof(XIMAuxStartCallbackStruct));
		if(i == AUX ) {
		    imm_trace("IMM_SET_REGION(AUX)changed to NOP",0,0);
		    lp->opcode = IMM_NOP ;
		    lp->next = NULL ;
		    break ;
		} else {
		    imm_trace("IMM_SET_REGION(AUX)",0,0);
		    put_current_region(session, AUX) ;
		    lp->opcode = IMM_AUX_START ;
		    lp->next = NULL ;
		    break ;
		}
#else
		imm_trace("IMM_SET_REGION(AUX)changed to NOP",0,0);
		lp=(iml_inst *)salloc_slot(session, sizeof(iml_inst));
		lp->opcode = IMM_NOP ;
		lp->next = NULL ;
#endif		
		break ;
	      case SELECT_REGION:
LOOKUP_START:
		lp=(iml_inst *)salloc_slot(session,sizeof(iml_inst) +
					  sizeof(XIMLookupStartCallbackStruct));
		if(i == LOOKUP ) {
		    imm_trace("IMM_SET_REGION(LOOKUP)changed to NOP",0,0);
		    lp->opcode = IMM_NOP ;
		    lp->next = NULL ;
		    break ;
		} else {
		    XIMLookupStartCallbackStruct *ls;

		    lp->opcode = IMM_LOOKUP_START | IMM_CB_RESULT_REQUIRED;
		    lp->next = NULL ;
		    put_current_region(session, LOOKUP) ;
		    ls = (XIMLookupStartCallbackStruct *)&lp->operand ;
		    ls->event = key_event->event ;
		    ls->WhoIsMaster = session->WhoIsMaster ;
		    ls->XIMPreference = &session->XIMPreference ;
		    ls->XIMPreference->WhoOwnsLabel = CBOwnsLabel ;
		    ls->CBPreference = &session->CBPreference ;
		    imm_trace("IMM_SET_REGION(LOOKUP)",0,0);
		}
		break ;
	      case MODE_REGION:
		lp=(iml_inst *)salloc_slot(session,
					  sizeof(IMM_Region)+sizeof(iml_inst));
		if(i == STATUS ) {
		    imm_trace("IMM_SET_REGION(STATUS)changed to NOP",0,0);
		    lp->opcode = IMM_NOP ;
		    lp->next = NULL ;
		    break ;
		} else {
		    imm_trace("IMM_SET_REGION(STATUS)",0,0);
		    put_current_region(session, STATUS) ;
		    lp->opcode = IMM_STATUS_START ;
		    lp->next = NULL ;
		}
		break;
	    }
	    lp->next = NULL ;
	    break;
	  case ENV_CM_OFF:
	    lp=(iml_inst*)salloc_slot(session, sizeof(iml_inst));
	    lp->opcode = IMM_CONVERSION_OFF ;
	    lp->next = NULL ;
	    session->engine_status &= ~CONVERSION_ON ;
	    imm_trace("IMM_CONVERSION_OFF",0,0);
	    break;
	  case ENV_SETKEY_CM_ON:{
	      lp=(iml_inst*)salloc_slot(session, sizeof(iml_inst));
	      lp->opcode = IMM_NOP ;
	      lp->next = NULL ;
	      lp->size_of_operand = 0 ;
#ifdef SVR4
	      i = mbtowc(((key_struct*)&(lp->operand))->key_string ,
			 (const char *)(& rp->ce_rtn_value), 1);
#else
	      i = mbtowc(((key_struct*)&(lp->operand))->key_string ,
			 & rp->ce_rtn_value, 1);
#endif /* SVR4 */
	      ((key_struct*)&(lp->operand))->key_string[i] = NULL ;	    
	      /*
	       * This is for when called with IMM_GET_KEY .
	       * jle cm returns only 1 letter, so simulate it.
	       */
	      if(session->k){
		  free(session->k);
		  session->k = NULL ;
	      }
	      session->k = (key_struct *)calloc(1, sizeof(wchar_t)*2 + sizeof(key_struct)) ;
#ifdef SVR4
	      i = mbtowc(session->k->key_string ,
			 (const char *)(&rp->ce_rtn_value), 1);
#else
	      i = mbtowc(session->k->key_string ,
			 &rp->ce_rtn_value, 1);
#endif /* SVR4 */
	      session->k->key_string[i] = NULL ;	/* toriaezu */
	      imm_trace("IMM_NOP(CM_ON key is stored)",session->k->key_string,session->k->key_string[0]);
	      break;
	  }
	  case ENV_NOP:
	    imm_trace("IMM_NOP(ENV_NOP)",0,0);
	    lp=(iml_inst*)salloc_slot(session, sizeof(iml_inst));
	    lp->opcode = IMM_NOP ;
	    lp->next = NULL ;
	    break;
	  case ENV_INTERM_RESET:
	    imm_trace("IMM_RESET",0,0);
	    lp=(iml_inst*)salloc_slot(session, sizeof(iml_inst));
	    lp->opcode = IMM_RESET ;
	    lp->next = NULL ;
	    break;
	  case ENV_INTERM:
	    if(get_current_region(session) != PREEDIT ){
		lp=(iml_inst *)salloc_slot(session,
					  sizeof(IMM_Region)+sizeof(iml_inst));
		lp->opcode = IMM_PREEDIT_START ;
		lp->next = NULL ;
		imm_trace("IMM_PREEDIT_START(pseudo PREEDIT)",0,0);
		pseudoIMpacket++ ;
		put_current_region(session, PREEDIT) ;
		break;
	      }
	    /*
	     * FALL DOWN THOUGH....
	     */
	  case ENV_M_INTERACTIVE: {
	    wchar_t	    *ws_buf, *ws_store;
	    XIMFeedback	    *fb_buf, *fb_store;
	    int		    len;
	    register int    i, j;


	    lp=(iml_inst*)salloc_slot(session, sizeof(iml_inst) +
                                     sizeof(XIMPreeditDrawCallbackStruct));
            if(rp->ce_operation == ENV_INTERM) {
                imm_trace("IMM_SET_REGION(pseudo PREEDIT)",0,0);
                lp->opcode = IMM_PREEDIT_DRAW ;
            } else {
                imm_trace("IMM_AUX_DRAW(ENV_M_INTERACTIVE)",0,0);
                lp->opcode = IMM_AUX_DRAW ;
            }   
            lp->next = NULL ;
            p = (XIMPreeditDrawCallbackStruct*)&(lp->operand);
                
            /*
             * Language engine returns entire preedit string.
             * Call back is being sent partial update ie. only
             * the new characters in the preedit string.
             */ 
            len = strlen(rp->ce_text);
            ws_buf = (wchar_t *)salloc_slot(session, 
					(len + 1) * sizeof(wchar_t));
#ifdef SVR4
            mbstowcs(ws_buf, (const char *)(rp->ce_text), len);
#else
            mbstowcs(ws_buf, rp->ce_text, len);
#endif /* SVR4 */

	    fb_buf = (XIMFeedback *)salloc_slot(session, 
					len * sizeof(XIMFeedback));
            cmAttr2IMTextAttr(fb_buf, rp->ce_text_attr, len, rp->ce_text);

	    len = wslen(ws_buf);
	    ws_store = session->PartialUpdateText.string.wide_char;
	    fb_store = session->PartialUpdateText.feedback;

	    for (i = 0; i < session->PartialUpdateTextLength; i++)
		if ((ws_store[i] != ws_buf[i]) || (ws_store[i] == NULL))
		    break;

	    for (j = 0; j < session->PartialUpdateTextLength; j++)
		if (fb_store[j] != fb_buf[j])
		    break;

	    i = min(i, j);

	    p->chg_first = i;
            p->chg_length = wslen(ws_store + i); 
	    p->text = (XIMText *)salloc_slot(session, sizeof(XIMText));
            p->caret = p->chg_first + p->text->length - 1;
	    p->text->length = len - i;
	    p->text->feedback = fb_buf + i;
	    p->text->encoding_is_wchar = True;
	    p->text->string.wide_char = ws_buf + i;
	    p->text->visible_pos =
                  calc_visible_pos(rp->ce_v_pos, rp->ce_text, p->text->length);
            switch(rp->ce_v_type){
                  case POS_END:
                    default:
                    p->text->visible_type = XIMVisiblePosEnd ;
                    break ;
                  case POS_START:
                    p->text->visible_type = XIMVisiblePosStart ;
                    break ;
                  case POS_MID:
                    p->text->visible_type = XIMVisiblePosMid ;
                    break ;
            }

	    if ((len + 1) > session->PartialUpdateTextLength) {
		free(session->PartialUpdateText.string.wide_char);
		free(session->PartialUpdateText.feedback);
		session->PartialUpdateText.string.wide_char = 
			(wchar_t *)calloc(sizeof(wchar_t), 
					len + DEFAULTPartialUpdateTextLength);
		session->PartialUpdateText.feedback = 
			(XIMFeedback *)calloc(sizeof(XIMFeedback), 
					len + DEFAULTPartialUpdateTextLength);
		session->PartialUpdateTextLength = 
				len + DEFAULTPartialUpdateTextLength;
	    }
	    wscpy(session->PartialUpdateText.string.wide_char, ws_buf);
            session->PartialUpdateText.length = len;
#ifdef SVR4
	    memmove(session->PartialUpdateText.feedback, fb_buf,
			len * sizeof(XIMFeedback));
#else
	    bcopy(fb_buf, session->PartialUpdateText.feedback, 
			len * sizeof(XIMFeedback));
#endif /* SVR4 */

            imm_trace("IMM_PREEDIT_DRAW(Draw All)",wc_text,p->text->length);
	    break;
	  }

	  case ENV_SELECT_RESET:
	    imm_trace("IMM_RESET",0,0);
	    lp=(iml_inst*)salloc_slot(session, sizeof(iml_inst));
	    lp->opcode = IMM_RESET ;
	    lp->next = NULL ;
	    break;
	  case ENV_SELECT:
	    if(get_current_region(session) != LOOKUP ){
		XIMLookupStartCallbackStruct *ls;

		lp=(iml_inst *)salloc_slot(session,sizeof(iml_inst) +
			sizeof(XIMLookupStartCallbackStruct));
		lp->opcode = IMM_LOOKUP_START | IMM_CB_RESULT_REQUIRED;
		lp->next = NULL ;
		put_current_region(session, LOOKUP) ;
		ls = (XIMLookupStartCallbackStruct *)&lp->operand ;
		ls->event = key_event->event ;
		ls->WhoIsMaster = session->WhoIsMaster ;
		ls->XIMPreference = &session->XIMPreference ;
		ls->XIMPreference->WhoOwnsLabel = CBOwnsLabel ;
		ls->CBPreference = &session->CBPreference ;
		imm_trace("PSEUDO LOOKUP",0,0);
		pseudoIMpacket++ ;
		put_current_region(session, LOOKUP) ;
	    } else {
		register XIMLookupDrawCallbackStruct *ld ;
		register XIMText *t ;
		register wchar_t *w ;
		register e_char **e ;
		register XIMFeedback *a ;
		register l ;
		
		switch(session->WhoIsMaster){
		  case HasNotBeenNegotiated:
		    /* Not yet */
		  case XIMIsMaster:
		    /* Not Yet */
		  case CBIsMaster:
		    lp=(iml_inst*)salloc_choices_slot(session,
			sizeof(iml_inst)+sizeof(XIMLookupDrawCallbackStruct));
		    lp->opcode = IMM_LOOKUP_DRAW ;
		    lp->next = NULL;
		    ld = (XIMLookupDrawCallbackStruct*) &lp->operand;
		    ld->n_choices = rp->ce_ncandidate ;
		    ld->index_of_first_candidate = 0 ;
		    ld->index_of_last_candidate = ld->n_choices ;
		    ld->choices = (XIMChoiceObject *)salloc_choices_slot(
			session, ld->n_choices * sizeof(XIMChoiceObject)) ;
		    e = rp->ce_candidate ;
		    ld->max_len = 0 ;
		    for(i = 0 ; i < ld->n_choices ; i++){
			 l = (strlen(e[i])+sizeof(char))*sizeof(wchar_t) ;
			w = (wchar_t *)salloc_choices_slot(session, l);
#ifdef SVR4
			mbstowcs(w, (const char *)(e[i]), l);
#else
			mbstowcs(w, e[i], l);
#endif /* SVR4 */
			t = (ld->choices)[i].value = (XIMText *)
			  salloc_choices_slot(session, sizeof(XIMText));
			(ld->choices)[i].label = NULL ;
			t->length = wslen(w);
			if(t->length > ld->max_len) {
			    ld->max_len = t->length ;
			}
			t->feedback = (XIMFeedback*)salloc_choices_slot(
			    session, t->length * sizeof(XIMFeedback));
			t->encoding_is_wchar = True ;
			t->string.wide_char = w ;
		    }
		    session->ld = ld ;
		    break;
		}
		imm_trace("IMM_LOOKUP_DRAW",0,ld->n_choices);	    
	    }
	    break;
	  case ENV_SELECT_END:
	    imm_trace("IMM_LOOKUP_DONE",0,0);
	    lp=(iml_inst*)salloc_slot(session, sizeof(iml_inst));
	    lp->opcode = IMM_LOOKUP_DONE ;
	    lp->next = NULL ;
	    pop_current_region(session);
	    break;
	  case ENV_SELECT_NEXT:
	    if(get_current_region(session) != LOOKUP){
		XIMLookupStartCallbackStruct *ls;

		lp=(iml_inst *)salloc_slot(session,sizeof(iml_inst) +
			sizeof(XIMLookupStartCallbackStruct));
		lp->opcode = IMM_LOOKUP_START | IMM_CB_RESULT_REQUIRED;
		lp->next = NULL ;
		put_current_region(session, LOOKUP) ;
		ls = (XIMLookupStartCallbackStruct *)&lp->operand ;
		ls->event = key_event->event ;
		ls->WhoIsMaster = session->WhoIsMaster ;
		ls->XIMPreference = &session->XIMPreference ;
		ls->XIMPreference->WhoOwnsLabel = CBOwnsLabel ;
		ls->CBPreference = &session->CBPreference ;
		imm_trace("PSEUDO LOOKUP",0,0);
		pseudoIMpacket++ ;
		put_current_region(session, LOOKUP) ;
	    } else {
		if(session->WhoIsMaster == CBIsMaster){
		    XIMLookupProcessCallbackStruct *lup ;
		    lp = (iml_inst *)salloc_slot(session,
						 sizeof(XIMLookupProcessCallbackStruct) + sizeof(iml_inst) );
		    lp->opcode = IMM_LOOKUP_PROCESS ;
		    lp->next = NULL ;
		    lup = (XIMLookupProcessCallbackStruct *)&lp->operand ;
		    lup->event = (XKeyEvent *)key_event->event ;
		    lp->size_of_operand = size_of_operand ;
		    imm_trace("IMM_LOOKUP_PROCESSNEXT)",0,key_event->key);
		    break;
		} else if(session->WhoIsMaster == XIMIsMaster){
		    /* Not Yet */
		}
	    }
	    break;
	  case ENV_SELECT_PREV:
	    if(get_current_region(session) != LOOKUP){
		XIMLookupStartCallbackStruct *ls;

		lp=(iml_inst *)salloc_slot(session,sizeof(iml_inst) +
			sizeof(XIMLookupStartCallbackStruct));
		lp->opcode = IMM_LOOKUP_START | IMM_CB_RESULT_REQUIRED;
		lp->next = NULL ;
		put_current_region(session, LOOKUP) ;
		ls = (XIMLookupStartCallbackStruct *)&lp->operand ;
		ls->event = key_event->event ;
		ls->WhoIsMaster = session->WhoIsMaster ;
		ls->XIMPreference = &session->XIMPreference ;
		ls->XIMPreference->WhoOwnsLabel = CBOwnsLabel ;
		ls->CBPreference = &session->CBPreference ;
		imm_trace("PSEUDO LOOKUP",0,0);
		pseudoIMpacket++ ;
		put_current_region(session, LOOKUP) ;
	    } else {
		if(session->WhoIsMaster == CBIsMaster){
		    XIMLookupProcessCallbackStruct *lup ;
		    lp = (iml_inst *)salloc_slot(session, sizeof(
			XIMLookupProcessCallbackStruct) + sizeof(iml_inst) );
		    lp->opcode = IMM_LOOKUP_PROCESS ;
		    lp->next = NULL ;
		    lup = (XIMLookupProcessCallbackStruct *)&lp->operand ;
		    lup->event = (XKeyEvent *)key_event->event ;
		    lp->size_of_operand = size_of_operand ;
		    imm_trace("IMM_LOOKUP_PROCESSPREV)",0,key_event->key);
		    break;
		} else if(session->WhoIsMaster == XIMIsMaster){
		    /* Not Yet */		
		}
	    }
	    break;
	  case ENV_SELECT_COMMIT:{
	       XIMLookupProcessCallbackStruct *lup ;
	       size_of_operand = (strlen(rp->ce_string)+1)*sizeof(wchar_t) ;
	       lp = (iml_inst *)salloc_slot(session,  size_of_operand +
		  sizeof(XIMLookupProcessCallbackStruct) + sizeof(iml_inst) );
	       lp->opcode = IMM_LOOKUP_PROCESS |IMM_CB_RESULT_REQUIRED;
	       lp->next = NULL ;
	       lup = (XIMLookupProcessCallbackStruct *)&lp->operand ;
	       lup->event = (XKeyEvent *)key_event->event ;
	       lp->size_of_operand = size_of_operand ;
	       imm_trace("IMM_LOOKUP_PROCESS",0,key_event->key);
	       break;
	   }
	  case ENV_SELECT_TEST:
	    IMLogicError("se_select_test(rp->ce_string)");
	    break;
	  case ENV_SET_SIMPLE_MODE: /* For ALE support */
	    simple ++ ;
	  case ENV_SET_MODE:
#ifndef notdef
	    if(!(remainder & STATUS_DRAW_REQUIRED)){
		lp=(iml_inst *)salloc_slot(session,
					  sizeof(IMM_Region)+sizeof(iml_inst));
		lp->opcode = IMM_STATUS_START;
		lp->next = NULL ;
		imm_trace("IMM_SET_REGION(pseudo STATUS)",0,0);
		pseudoIMpacket++ ;
		remainder |= STATUS_DRAW_REQUIRED ;
		put_current_region(session, STATUS) ;
		
	    } else {
		XIMStatusDrawCallbackStruct *q ;
		XIMText *t ;
		
		size_of_operand = DEFAULTStatusStringRemainBufferSize ;
		wc_text = session->StatusStringRemainBuffer.buf ;
		lp = (iml_inst*)salloc_slot(session,
					   sizeof(iml_inst)+
					   sizeof(XIMStatusDrawCallbackStruct));
		t = (XIMText *)salloc_slot(session,
					     sizeof(XIMText));
		lp->opcode = IMM_STATUS_DRAW ;
		lp->next = NULL ;
		q = (XIMStatusDrawCallbackStruct *)&lp->operand ;
		make_status_string(session, wc_text, (unsigned char *)rp->ce_mode_list, simple);
		simple = 0 ;
		/*
		 * could be re-allocated in make_status_string
		 */
		wc_text = session->StatusStringRemainBuffer.buf ; 
		q->type = XIMTextType ;
		q->data.text = t ;
		t->length = wslen(wc_text);
		t->string.wide_char = wc_text ;
		t->encoding_is_wchar = True ;
		t->feedback = (XIMFeedback *)salloc_slot(session,
							      t->length*sizeof(XIMFeedback));
		imm_trace("IMM_STATUS_DRAW",wc_text,t->length);
		remainder &= ~STATUS_DRAW_REQUIRED ;
	    }		

#else       /* NOTDEF */
	    
	    if(get_current_region(session) != STATUS ){
		lp=(iml_inst *)salloc_slot(session,
					  sizeof(IMM_Region)+sizeof(iml_inst));
		lp->opcode = IMM_SET_REGION ;
		lp->next = NULL ;
		imm_trace("IMM_SET_REGION(pseudo STATUS)",0,0);
		lp->operand = (caddr_t)STATUS ;
		put_current_region(session,STATUS) ;
		pseudoIMpacket++ ;
	    } else {
		XIMStatusDrawStruct *q ;
		switch(remainder & STATUS_DONE_REQUIRED){
		  case NULL:
		    size_of_operand = (strlen(rp->ce_mode_list)+1)*sizeof(wchar_t);
		    wc_text = (wchar_t *)salloc_slot(session,
						    size_of_operand) ;
		    lp = (iml_inst*)salloc_slot(session,
					       sizeof(iml_inst)+
					       sizeof(XIMStatusDrawStruct));
		    p = (XIMPreEditDrawStruct *)salloc_slot(session,
						 sizeof(XIMPreEditDrawStruct));
		    lp->opcode = IMM_STATUS_DRAW ;
		    lp->next = NULL ;
		    q = (XIMStatusDrawStruct *)&lp->operand ;
		    make_status_string(session, wc_text, rp->ce_mode_list, simple);
		    simple = 0 ;
		    q->type = TextType ;
		    q->XIMStatusData.text = p ;
		    p->text->length = wslen(wc_text);
		    p->text->string.wide_char = wc_text ;
		    p->text->encoding_is_wchar = True ;
		    p->text->feedback = (XIMFeedback *)salloc_slot(session,
								  p->text->length*sizeof(XIMFeedback));
		    imm_trace("IMM_STATUS_DRAW",wc_text,p->text->length);
		    pseudoIMpacket ++ ;
		    remainder |= STATUS_DONE_REQUIRED ;
		    break ;
		  case STATUS_DONE_REQUIRED:
		    remainder &= ~STATUS_DONE_REQUIRED ;
		    lp=(iml_inst*)salloc_slot(session, sizeof(iml_inst));
		    lp->opcode = IMM_STATUS_DONE ;
		    lp->next = NULL ;
		    lp->size_of_operand = 0 ;
		    pop_current_region(session);
		    imm_trace("IMM_STATUS_DONE(pseudo)",wc_text,p->text->length);
		    break ;
		}
		
	    }
#endif	    
	    break;
	  case ENV_MISC_RESET:
	    imm_trace("IMM_NOP(ENV_MISC_RESET)",0,0);
	    lp=(iml_inst*)salloc_slot(session, sizeof(iml_inst));
	    lp->opcode = IMM_AUX_DONE ;
	    lp->next = NULL ;
	    break;
	  case ENV_M_LABEL:{
	      XIMAuxStartCallbackStruct *q ;
	      XIMText *t;
	      imm_trace("IMM_AUX_START(ENV_M_LABEL)",0,0);
	      put_current_region(session, AUX) ;
	      lp=(iml_inst*)salloc_slot(session, sizeof(iml_inst)+
				       sizeof(XIMAuxStartCallbackStruct));
	      lp->opcode = IMM_AUX_START ;
	      lp->next = NULL ;
	      q = (XIMAuxStartCallbackStruct *)&lp->operand ;
	      size_of_operand = strlen(rp->ce_misc_text)*sizeof(wchar_t);
	      q->event = (XKeyEvent *)key_event->event ;
	      t = q->label = salloc_slot(session, sizeof(XIMText));
	      t->encoding_is_wchar = True ;
	      t->string.wide_char = salloc_slot(session, size_of_operand);
#ifdef SVR4
	      t->length = mbstowcs(t->string.wide_char, 
				   (const char *)(rp->ce_misc_text),
				   size_of_operand) * sizeof(wchar_t) ;
#else
	      t->length = mbstowcs(t->string.wide_char, 
				   rp->ce_misc_text,
				   size_of_operand) * sizeof(wchar_t) ;
#endif /* SVR4 */

	      t->feedback = salloc_slot(session, t->length);
#ifdef SVR4
	      memset(t->feedback, 0, t->length);
#else
	      bzero(t->feedback, t->length);
#endif /* SVR4 */
	      t = q->text = salloc_slot(session, sizeof(XIMText));	      
	      t->length = 0 ;
	      break;
	  }
	  case ENV_M_MESS:
	    imm_trace("IMM_NOP(ENV_M_MESS)",0,0);
	    lp=(iml_inst*)salloc_slot(session, sizeof(iml_inst));
	    lp->opcode = IMM_NOP ;
	    lp->next = NULL ;
	    break;
          default :
	      imm_trace("IMM_NOP(UNKNOWN)",0 ,0);
	    lp=(iml_inst*)salloc_slot(session, sizeof(iml_inst));
	    lp->opcode = IMM_NOP ;
	    lp->next = NULL ;
	    break;
	}
	if(!pseudoLEpacket){
	    if(HowManyPacket){
		/*
		 * link a packet to the tale of que of return packet
		 */
		while(clp->next){
		    clp = clp->next ;
		}
		if(clp != lp)
		  clp->next = lp ;
		if(pseudoIMpacket){
		    /*
		     * pseudoIMpacket means this packet is created by IM.
		     * not by language engine.
		     */
		    pseudoIMpacket -- ;
		    continue ;
		}
	    } else {
		/*
		 * put first packet to que of return value 
		 */
		lp->next = 0 ;
		*rrv = clp = lp ;
		if(pseudoIMpacket){
		    pseudoIMpacket -- ;
		    HowManyPacket ++ ;
		    continue ;
		}
	    }
	}
	/*
	 * get next LE packet from que
	 */
	if (rp->ce_next != NULL) {
	    rp = rp->ce_next;
	    HowManyPacket++;
	    continue ;
	} else {
	    HowManyPacket = 0 ;
	    break;
	}
	
    }
    return(&lp->next); /* iml_inst lin last point */
}
static 
  make_status_string(session,ws,s,simple)
imlogic_session_t *session ; 
wchar_t *ws ; /* This sould be session->StatusStringRemainBuffer.buf */
unsigned char *s ;
int simple ;
{
    wchar_t	*list[MAXSTATUS];
    wchar_t	*name[MAXSTATUS];
    wchar_t	*value[MAXSTATUS];
    wchar_t	*string[MAXSTATUS];
    int         order[MAXSTATUS];
    int             i = 0, k = 0, j = 0;
    int             num = 0;
    wchar_t     *p ;
    char           *strtok();
    char            s2[BUFSIZE];
    wchar_t	w[2];
    
    if(simple){
#ifdef SVR4
	mbstowcs(ws, (const char *)s, MAXSTATUS) ; /* assume s < MAXSTATUS */
#else
	mbstowcs(ws, s, MAXSTATUS) ; /* assume s < MAXSTATUS */
#endif /* SVR4 */
    } else {    
#ifdef SVR4
	mbstowcs((wchar_t *)s2, (const char *)s, BUFSIZE);
#else
	mbstowcs((wchar_t *)s2, s, BUFSIZE);
#endif  /* SVR4 */
	/* strtows(w,"("); */
	mbstowcs(w,"(",2);
	list[i] = (wchar_t *) wstok(s2, w);
	for (i = 1, num = 0;
	     ((list[i] =  wstok(NULL, w)) != NULL);
	     i++, num++);
	/* strtows(w,")");*/
	mbstowcs(w,")",2);
	for (i = 0; ((wstok(list[i], w)) != NULL); i++);
	
	/* strtows(w," "); */
	mbstowcs(w," ",2);
	for (i = 0; i <= num; i++) {
	    name[i] =  wstok(list[i], w);
	    value[i] = wstok(NULL, w);
	}
	for (i = 0; i <= num; i++) {
	    if (!((name[i]) && (value[i])))	continue;
	    for (k = 0; k <= session->NStatusInFile; k++) {
		if (((wscmp(name[i], session->StatusString[k].name)) == 0) &&
		    (wscmp(value[i], session->StatusString[k].value) == 0)) {
		    value[i] = session->StatusString[k].value;
		    string[i] = session->StatusString[k].string;
		    break;
		}
	    }
	}
	for (j = 0; j <= num; j++) {
	    for (i = 0; i <= session->NStatus; i++) {
		if ((session->CurrentStatusString[i].name != NULL)
		&& (!wscmp(session->CurrentStatusString[i].name, name[j]))){
		    session->CurrentStatusString[i].value = value[j];
		    session->CurrentStatusString[i].string = string[j];
		    break;
		}
	    }
	}
	p = ws ;
	for (i = 0; i <= session->NStatus; i++)
	  if (session->CurrentStatusString[i].string) {
	      wscpy(p, session->CurrentStatusString[i].string);
	      p += wslen(session->CurrentStatusString[i].string);
	  }
	/*
	 * We don't check the status string length is shorter than 
	 * session->StatusStringRemainBuffer.size. This is sort of bug.
	 * but currently this buffer size is enough big for status string
	 */
    }
}
static
  init_status_string(session, path)
imlogic_session_t *session ;
unsigned char         *path;
{
    FILE           *status_file;
    char           *name;
    char           *value;
    char           *p1, *p2;
    char            buf[BUFSIZE];
    wchar_t	   buf2[BUFSIZE];
    char           *strchr();
    register j, k;
    
    
    session->NStatusInFile = -1 ;
    if ((status_file = fopen(path, "r")) != NULL) {
	while ((fgets(buf, BUFSIZE, status_file)) != NULL) {
	    if (buf[0] == '#')
	      continue;
	    session->NStatusInFile++;
	    p1 = buf;
	    p2 = strchr(p1, ':');
	    *p2 = '\0';
	    mbstowcs(session->StatusString[session->NStatusInFile].name,
		     p1, p2 - p1);
	    p1 = p2 + 1;
	    p2 = strchr(p1, ':');
	    *p2 = '\0';
	    mbstowcs(session->StatusString[session->NStatusInFile].value,
		     p1, p2 - p1);
	    p1 = p2 + 1;
	    p2 = strchr(p1, ':');
	    *p2 = '\0';
	    mbstowcs(session->StatusString[session->NStatusInFile].string,
		     p1, p2 - p1);
	    session->StatusString[session->NStatusInFile].order =
	      atoi(p2 + 1);
	    
	}
	k = session->StatusString[0].order - 1;
	session->CurrentStatusString[k].name = session->StatusString[0].name;
	session->CurrentStatusString[k].value = session->StatusString[0].value;
	session->CurrentStatusString[k].string = session->StatusString[0].string;
	
	for (j = 1, session->NStatus = 0; j <= session->NStatusInFile; j++) {
	    if ((!session->CurrentStatusString[k].name) ||
		(!session->StatusString[j].name))
	      continue;
	    if ((wscmp(session->CurrentStatusString[k].name,
		       session->StatusString[j].name))
		!= 0) {
		k = session->StatusString[j].order - 1;
		session->CurrentStatusString[k].name =
		  session->StatusString[j].name;
		session->CurrentStatusString[k].value =
		  session->StatusString[j].value;
		session->CurrentStatusString[k].string =
		  session->StatusString[j].string;
		session->NStatus++;
	    }
	}
	fclose(status_file);
    } else {
	/* assume using SIMPLE MODE */
    }
}

static
eval_cm_to_env_packet(session, cte, rrv,key_event)
imlogic_session_t *session ;
register struct cm_to_env *cte;
iml_inst **rrv;
key_struct *key_event ;

{
    eval_it(session->session_id, session, cte, rrv, key_event);
    iml_post_proc(session->session_id, session, rrv, key_event);
}

jle103_close(session, rrv)
imlogic_session_t *session ;
iml_inst **rrv ;
{
    fake_nop_inst(session, rrv);
    srelease_slot(session); /* caution!! already released */
    srelease_choices_slot(session);
    cm_close(session->language_engine, session->session_id);
    session->session_id = -2 ;
}


jle103_reset(session, rrv)
imlogic_session_t *session ;
iml_inst **rrv ;
{
    fake_nop_inst(session, rrv);
}
/*
 * Commit intermediate text by sending CM_RESET to IM.
 * This function is called from XSetICValue(,,XNCommit,),
 * IMLogic(,,IML_COMMIT,) and then iml_send_commit().
 * Assignment of jle103_send_commit() to function entity of
 * iml_send_commit() is done in jle103configure().
 *
 * issue: Do we need to return int value ?
 */
int
jle103_send_commit(session, rrv)
imlogic_session_t *session;
iml_inst **rrv;
{
    struct cm_to_env *ctep;
    static struct env_to_cm etc;

    if(session->remainder){
        *rrv = session->remainder;
        session->remainder = NULL;
        return;
    }
    etc.ec_operation = CM_RESET;
    etc.ec_next = NULL ;
    ctep = cm_put(session->language_engine, session->session_id, &etc);
    eval_cm_to_env_packet(session, ctep, rrv, (key_struct *) 0);
}


iml_set_choice(session, rrv, index, key_event)
imlogic_session_t *session ;
iml_inst **rrv ;
int index ;
key_struct *key_event ;
{
    static struct cm_to_env cte ;
    static struct cm_to_env *ctep = &cte ;
    static struct env_to_cm etc ;
    
    etc.ec_operation = CM_SELECT ;
    etc.ec_select = index ;
    etc.ec_next = NULL ;
    ctep = cm_put(session->language_engine, session->session_id, &etc);
    eval_cm_to_env_packet(session, ctep, rrv, key_event);
    srelease_choices_slot(session);
}

static
  cmAttr2IMTextAttr(p, q, len, e)
char *e ;
XIMFeedback *p ;
unsigned char *q ; 
int len ;
{
    register i,j,l;
    register char r ;
    
    iml_xdmem(q,len*sizeof(wchar_t));
    
    for(i=0,j=0;j<len;i+=l,j++){
#ifdef NEXT_GENERATION_OF_JLE_ATTRIBUTE_COMPATIBLE
	p[i] = q[j] ;
#else
	l = mblen(e+i,4);
	r = q[i];
	p[j]=0;

	if(r & ATTR_REVERSE)
	  p[j] |= XIMReverse ;
	else
	  p[j] |= XIMUnderline ; /* because of cm bug */

#endif
    }
    
    iml_xdmem(p,len*sizeof(XIMFeedback)) ;
}
