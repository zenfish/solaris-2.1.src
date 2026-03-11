/* 
 *     @(#)imlogic_jle1.0.3cm.c 1.27 91/07/12  
 * $@$3$N15:04:50!%$%k$O4A;z$r4^$_$^$9(J 
 * This file contains Kanji code.
 */
#include <stdio.h>
#include <stdlib.h>
#ifdef SVR4
#include <sys/utsname.h>
#include <sys/systeminfo.h>
#endif  /* SVR4 */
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
#include "imlogic_protocol.h"
#include "imlogic_private.h"


extern struct cm_to_env *cm_put();
/*
 * IMLogic_session link terminal
 */
IMLogic_session_t *IMLogic_session = 0 ;
/*
 * 
 */

IMLogic_session_t *
   get_iml_session(session_id)
int session_id ;
{
    register IMLogic_session_t *session ;

    session = IMLogic_session ;
    if(!session){
    }
    while(session){
	if(session->session_id == session_id){
	    return(session);
	} else if (session->next){
	    session = session->next;
	} else {
	    IMLogicError("get_iml_session");
	}
    }
    
}

iml_send_event(session_id, rrv, key_event)
int session_id ;
iml_inst **rrv ;
key_struct *key_event ;
{
    IMLogic_session_t *session ;
    static struct cm_to_env cte ;
    static struct cm_to_env *ctep = &cte ;
    static struct env_to_cm etc ;
    
    session = get_iml_session(session_id);
#ifdef notdef
    if(!(session->engine_status & CONVERSION_ON)) {
	make_conversion_on(session_id, rrv);
    }
#endif
    switch(key_event->key){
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
	cte.ce_operation = ENV_NOP ;
	ctep = &cte ;
	eval_cm_to_env_packet(session_id, ctep, rrv, key_event);
	break;
      default:	
	if(session->remainder){
	    *rrv = session->remainder ;
	    session->remainder = NULL ;
	    return;
	}
	etc.ec_operation = CM_SIMPLE_EVENT ;
	etc.ec_key = key_event->key_string[0]; /* toriaezu.... */
	etc.ec_next = NULL ;
	ctep = cm_put(session->language_engine, session_id, &etc);
	eval_cm_to_env_packet(session_id, ctep, rrv, key_event);
	break;
    }
}

/*
 * 
 */ 
char *
find_tail_of_iml_inst_link(rrv)
iml_inst **rrv ;
{
    iml_inst *clp = *rrv ;
    
    while(clp->next){
	clp = clp->next ;
    }
    return((char *)&(clp->next));
}
    

iml_open(cm_id, rrv)
int cm_id ;
iml_inst **rrv;
{
    register IMLogic_session_t *s ;
    register IMLogic_session_t *ss = NULL ;
    iml_inst **rv ;
    register session_id ;
    
    if(!IMLogic_session ){
	s=IMLogic_session=(IMLogic_session_t *)calloc(1,sizeof(IMLogic_session_t));
	
    } else {
	s = IMLogic_session ; 
	while(s){
	    ss = s ;
	    s = ss->next ;
	}
	s = (IMLogic_session_t *)calloc(1,sizeof(IMLogic_session_t));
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
	s->PreEditTextInfo.string.Text_data.text =
	    calloc(sizeof(wchar_t),DEFAULTPreEditTextBufferSize);
	s->PreEditTextBufferSize = DEFAULTPreEditTextBufferSize ;
	s->PreEditTextInfo.string.attr = (IMTextAttrType *)
	    calloc(sizeof(IMTextAttrType),DEFAULTPreEditAttrBufferSize);
	s->PreEditAttrBufferSize = DEFAULTPreEditAttrBufferSize ;
	if (s->engine_status & IMPLICIT_CONVERSION_ON){
	    rv = (iml_inst**)find_tail_of_iml_inst_link(rrv);
	    make_conversion_on(session_id, rv);
	}
    }
    return(session_id);
}
make_conversion_on(session_id, rrv)
int session_id ;
iml_inst **rrv ;
{
    IMLogic_session_t *session ;
    struct cm_to_env *ctep ;
    struct env_to_cm *etcp ;
    
    session = get_iml_session(session_id);
    session->engine_status |= CONVERSION_ON ;
    etcp = (struct env_to_cm *)alloc_slot(session_id,
					 sizeof(struct env_to_cm));
#ifdef SVR4
    memset(etcp,0, sizeof(struct env_to_cm));
#else
    bzero(etcp, sizeof(struct env_to_cm));
#endif /* SVR4 */
    etcp->ec_operation = CM_CMON ;
    etcp->ec_next = NULL ;
    ctep = cm_put(session->language_engine, session_id, etcp);
    eval_cm_to_env_packet(session_id, ctep, rrv);

}
iml_conversion_on(session_id, rrv)
int session_id ;
iml_inst **rrv ;
{
    IMLogic_session_t *session = get_iml_session(session_id);
    if(session->remainder){
	*rrv = session->remainder ;
	session->remainder = NULL ;
	return;
    }
    make_conversion_on(session_id, rrv);
}
static
create_session(cm_id, rrv, p)
int cm_id ;
iml_inst **rrv;
IMLogic_session_t *p ;

{
    struct cm_initstruct cm_initvalue ;
    struct cm_to_env *cte ;
    int session_id ;
    
    construct_cm_initial_data(& cm_initvalue);
    session_id = cm_open(cm_id, & cm_initvalue, &cte);
    if(session_id == -1 ) {
	return(IMLERR_CANNOT_OPEN);
    } else {
	p->next = NULL ;
	p->language_engine = cm_id ;
	p->session_id = session_id ;
    }
    init_status_string(p, JLE103_STATUS_STRING_FILE);
    eval_cm_to_env_packet(session_id, cte, rrv);
    return(session_id);
}

static
    construct_cm_initial_data(cm_initp)
struct cm_initstruct *cm_initp;
{
    struct group   *gp;
    struct passwd  *pp;
    static char     host_name[64];
    
    cm_initp->env_value = (e_char *) NULL;
    cm_initp->usr_auth_info.uid = getuid();
    cm_initp->usr_auth_info.gid = getgid();
    cm_initp->usr_auth_info.hid = gethostid();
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

IMM_Region
get_current_region(s)
IMLogic_session_t *s ;
{
    IMLregion_stack_t *cr = & s->current_region ;
    
    while(cr->next){
	cr = cr->next ;
    }
    return(cr->region);
}

put_current_region(s,r)
IMLogic_session_t *s ;
IMM_Region r ;
{
    IMLregion_stack_t *cr = & s->current_region ;
    int depth = 0 ;
    if(cr->region < 0) {
	/*
	 * current region has not been set
	 */
	cr->region = r ;
	return(1);
    }
    while(cr->next){
	cr = cr->next ;
	depth ++ ;
    }
    if(cr->region == PREEDIT && r == LOOKUP ){
	cr->next = (IMLregion_stack_t *)
	    calloc(1, sizeof(IMLregion_stack_t));
	cr->next->prev = cr ;
	cr->next->region = r ;
	return(depth +1 ) ;
    } else if (cr->region != r){
	if(cr->prev != 0 && cr->prev->region == r){
	    depth = pop_current_region(s);
	} else {
	    cr->region = r ;
	    depth++ ;
	}
    }
    
    return (depth);
}

pop_current_region(s)
IMLogic_session_t *s;
{
    IMLregion_stack_t *cr = & s->current_region ;
    int depth = 0 ;
    if(cr->region < 0) {
	/*
	 * current region has not been set
	 */
	return(-1);
    }
    while(cr->next){
	cr = cr->next ;
	depth ++ ;
    }
    if(depth){
	cr->prev->next = 0 ;
	free(cr);
	return(depth -1);
    } else {
	cr->region = -1 ;
	cr->next = 0 ;
	cr->prev = 0 ;
	return( -1 );
    } 
}
    
iml_inst **
eval_it(session_id, session, cte, rrv, key_event)
int session_id ;
IMLogic_session_t *session ;
register struct cm_to_env *cte;
iml_inst **rrv;
key_struct *key_event ;
{
    int      count = 0;
    register struct cm_to_env *rp = cte ;
    register iml_inst *lp, *clp;
    int size_of_operand ;
    int i ;
    int pseudo_packet = 0 ;
    IMTextInfo *p ;
    wchar_t * wc_text ;
    int remainder = 0 ;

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
		pseudo_packet ++ ;
		remainder |= PRE_EDIT_DONE_REQUIRED ;
		
		lp=(iml_inst*)alloc_slot(session_id, sizeof(iml_inst) +
					 sizeof(IMTextInfo));
		lp->opcode = IMM_PREEDIT_DRAW ;
		lp->next = NULL ;
		p = (IMTextInfo*)&(lp->operand);
		p->chg_top = 0 ;
		p->chg_len = session->PreEditTextInfo.string.len ;
		p->cur = 0 ;
		p->string.len = 0;
		p->string.attr = (IMTextAttrType *)NULL; /* because len == 0 */
		p->string.Text_data.text_wc = (wchar_t *)NULL;
		p->string.encoding_is_wchar = True ;
		p->string.visible_pos = 0;
		switch(rp->ce_v_type){
		  case POS_END:
		    default:
		    p->string.visible_type = XIMVisiblePosEnd ;
		    break ;
		  case POS_START:
		    p->string.visible_type = XIMVisiblePosStart ;
		    break ;
		  case POS_MID:
		    p->string.visible_type = XIMVisiblePosMid ;
		    break ;
		}
		
		session->PreEditTextInfo.string.len =  p->string.len ;
		imm_trace("IMM_PREEDIT_DRAW(pseudo:erase)",0,p->chg_len);
		break;
	      case PRE_EDIT_DONE_REQUIRED:
		pseudo_packet ++ ;
		remainder &= ~PRE_EDIT_DONE_REQUIRED ;
		remainder |= IMM_COMMIT_REQUIRED ;

		lp=(iml_inst*)alloc_slot(session_id, sizeof(iml_inst));
		lp->opcode = IMM_PREEDIT_DONE ;
		lp->next = NULL ;
		lp->size_of_operand = 0 ;
		imm_trace("IMM_PREEDIT_DONE(pseudo)",0,p->chg_len);
		pop_current_region(session);
		break ;
	      case IMM_COMMIT_REQUIRED:
		size_of_operand = (strlen(rp->ce_string)+1)*sizeof(wchar_t) ;
		lp = (iml_inst *)alloc_slot(session_id,  size_of_operand + sizeof(iml_inst) );
		lp->opcode = IMM_COMMIT ;
		lp->next = NULL ;
		mbstowcs(&lp->operand,rp->ce_string, size_of_operand) ;
		lp->size_of_operand = size_of_operand ;
		imm_trace("IMM_COMIT",&lp->operand,size_of_operand);
		break;
	      default:
		IMLogicError("Unexpected remainder in IMM_COMMIT");
	    }
	    break ;

	  case ENV_SET_CURRENT_REGION:
	    lp=(iml_inst *)alloc_slot(session_id, sizeof(IMM_Region)+sizeof(iml_inst));
	    lp->opcode = IMM_SET_REGION ;
		lp->next = NULL ;
	    i = get_current_region(session);
	    
	    switch(rp->ce_region){
	      case INTERM_REGION:
		if(i == PREEDIT ){
		    imm_trace("IMM_SET_REGION(PREEDIT)changed to NOP",0,0);
		    lp->opcode = IMM_NOP ;
		    break ;
		} else {
		    imm_trace("IMM_SET_REGION(PREEDIT)",0,0);
		    put_current_region(session, PREEDIT) ;
		    lp->operand = (caddr_t)PREEDIT ;
		}
		    break;
	      case MISC_REGION:
		if(i == AUX ) {
		    imm_trace("IMM_SET_REGION(AUX)changed to NOP",0,0);
		    lp->opcode = IMM_NOP ;
		    break ;
		} else {
		    imm_trace("IMM_SET_REGION(AUX)",0,0);
		    put_current_region(session, AUX) ;
		    lp->operand = (caddr_t)AUX ;
		}
		break ;
	      case SELECT_REGION:
		if(i == LOOKUP ) {
		    imm_trace("IMM_SET_REGION(LOOKUP)changed to NOP",0,0);
		    lp->opcode = IMM_NOP ;
		    break ;
		} else {
		    imm_trace("IMM_SET_REGION(LOOKUP)",0,0);
		    put_current_region(session, LOOKUP) ;
		    lp->operand = (caddr_t)LOOKUP ;
		}
		break ;
	      case MODE_REGION:
		if(i == STATUS ) {
		    imm_trace("IMM_SET_REGION(STATUS)changed to NOP",0,0);
		    lp->opcode = IMM_NOP ;
		    break ;
		} else {
		    imm_trace("IMM_SET_REGION(STATUS)",0,0);
		    put_current_region(session, STATUS) ;
		    lp->operand = (caddr_t)STATUS ;
		}
		break;
	    }
	    break;
	
	  case ENV_CM_OFF:
	    lp=(iml_inst*)alloc_slot(session_id, sizeof(iml_inst));
	    lp->opcode = IMM_CONVERSION_OFF ;
		lp->next = NULL ;
	    session->engine_status &= ~CONVERSION_ON ;
	    imm_trace("IMM_CONVERSION_OFF",0,0);

	    break;
	    
	  case ENV_SETKEY_CM_ON:{
	    lp=(iml_inst*)alloc_slot(session_id, sizeof(iml_inst));
	    lp->opcode = IMM_NOP ;
		lp->next = NULL ;
	    lp->size_of_operand = 0 ;
	    i = mbtowc(((key_struct*)&(lp->operand))->key_string ,
			& rp->ce_rtn_value, 1);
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
	    i = mbtowc(session->k->key_string ,
			& rp->ce_rtn_value, 1);
	    session->k->key_string[i] = NULL ;	/* toriaezu */
	    imm_trace("IMM_NOP(CM_ON key is stored)",session->k->key_string,session->k->key_string[0]);
	    break;
	  }
	  case ENV_NOP:
	    imm_trace("IMM_NOP(ENV_NOP)",0,0);
	    lp=(iml_inst*)alloc_slot(session_id, sizeof(iml_inst));
	    lp->opcode = IMM_NOP ;
		lp->next = NULL ;
	    break;
	  case ENV_INTERM_RESET:
	    imm_trace("IMM_RESET",0,0);
	    lp=(iml_inst*)alloc_slot(session_id, sizeof(iml_inst));
	    lp->opcode = IMM_RESET ;
		lp->next = NULL ;
	    break;
	  case ENV_INTERM:
	    if(get_current_region(session) != PREEDIT ){
		lp=(iml_inst *)alloc_slot(session_id,
					  sizeof(IMM_Region)+sizeof(iml_inst));
		lp->opcode = IMM_SET_REGION ;
		lp->next = NULL ;
		imm_trace("IMM_SET_REGION(pseudo PREEDIT)",0,0);
		lp->operand = (caddr_t)PREEDIT ;
		pseudo_packet++ ;
		put_current_region(session, PREEDIT) ;
	    } else {
	      lp=(iml_inst*)alloc_slot(session_id, sizeof(iml_inst) +
				       sizeof(IMTextInfo));
	      lp->opcode = IMM_PREEDIT_DRAW ;
		lp->next = NULL ;
	      p = (IMTextInfo*)&(lp->operand);
	      p->string.len = strlen(rp->ce_text);

	      /*
	       * Support 4 types of engine/callback comination
	       */
      	      switch(session->engine_status & (CB_PARTIAL_UPDATE|LE_PARTIAL_UPDATE)){
		case NULL:
		  /*
		   * language engine returns entire preedit string and 
		   * call_back requires entire preedit string.
		   * This is exactry jle1.0.3 + sundae alpha
		   */

		  p->chg_top = 0 ;
		  p->chg_len = session->PreEditTextInfo.string.len ;
		  p->cur = 0 ;
		  wc_text = (wchar_t*)alloc_slot(session_id, (p->string.len+1)*sizeof(wchar_t));
		  p->string.attr = (IMTextAttrType *)
		      alloc_slot(session_id, strlen(rp->ce_text_attr)*sizeof(IMTextAttrType));
		  mbstowcs(wc_text,rp->ce_text,IML_MAX_SLOT_SIZE);
		  p->string.len = wslen(wc_text);
		  p->string.Text_data.text_wc = wc_text ;
		  p->string.encoding_is_wchar = True ;
		  p->string.visible_pos = calc_visible_pos(rp->ce_v_pos,
							   rp->ce_text,
							   p->string.len);
		  switch(rp->ce_v_type){
		    case POS_END:
		      default:
		      p->string.visible_type = XIMVisiblePosEnd ;
		      break ;
		    case POS_START:
		      p->string.visible_type = XIMVisiblePosStart ;
		      break ;
		    case POS_MID:
		      p->string.visible_type = XIMVisiblePosMid ;
		      break ;
		  }
		  
		  cmAttr2IMTextAttr(p->string.attr, rp->ce_text_attr, p->string.len,rp->ce_text);
  		  session->PreEditTextInfo.string.len =  p->string.len ;
		  imm_trace("IMM_PREEDIT_DRAW(Draw All)",wc_text,p->string.len);
		  break;
		case  CB_PARTIAL_UPDATE:
		 
		  if(rp->ce_cursor < 0){
		      p->chg_top = 0 ;
		  } else {
		      p->chg_top = rp->ce_cursor ;
		  }
		  p->chg_len = 0 ;
		  p->cur = rp->ce_cursor ;
		  wc_text = (wchar_t*)alloc_slot(session_id, (p->string.len+1)*sizeof(wchar_t));
		  p->string.attr = (IMTextAttrType *)
		      alloc_slot(session_id, strlen(rp->ce_text_attr)*sizeof(IMTextAttrType));
		  mbstowcs(wc_text,rp->ce_text,p->string.len);
		  p->string.len = wslen(wc_text);
		  p->string.Text_data.text_wc = wc_text ;
		  p->string.encoding_is_wchar = True ;
		      switch(rp->ce_v_pos){
			case POS_END:
			  default:
			  p->string.visible_type = XIMVisiblePosEnd ;
			  break ;
			case POS_START:
			  p->string.visible_type = XIMVisiblePosStart ;
			  break ;
			case POS_MID:
			  p->string.visible_type = XIMVisiblePosMid ;
			  break ;
		      }
		  
		  cmAttr2IMTextAttr(p->string.attr, rp->ce_text_attr,p->string.len,rp->ce_text);
		  imm_trace("IMM_PREEDIT_DRAW",wc_text,p->string.len);
		  break;
		case  CB_PARTIAL_UPDATE|LE_PARTIAL_UPDATE:
		  if(session->engine_status & CB_PARTIAL_UPDATE){
		      if(rp->ce_cursor < 0){
			  p->chg_top = 0 ;
		      } else {
			  p->chg_top = rp->ce_cursor ;
		      }
		      p->chg_len = 0 ;
		      p->cur = rp->ce_cursor ;
		      wc_text = (wchar_t*)alloc_slot(session_id, (p->string.len+1)*sizeof(wchar_t));
		      p->string.attr = (IMTextAttrType *)
			  alloc_slot(session_id, strlen(rp->ce_text_attr)*sizeof(IMTextAttrType));
		      mbstowcs(wc_text,rp->ce_text,p->string.len);
		      p->string.len = wslen(wc_text);
		      p->string.Text_data.text_wc = wc_text ;
		      p->string.encoding_is_wchar = True ;
		      p->string.visible_pos = calc_visible_pos(rp->ce_v_pos,
							   rp->ce_text,
							   p->string.len);
		      switch(rp->ce_v_type){
			case POS_END:
			  default:
			  p->string.visible_type = XIMVisiblePosEnd ;
			  break ;
			case POS_START:
			  p->string.visible_type = XIMVisiblePosStart ;
			  break ;
			case POS_MID:
			  p->string.visible_type = XIMVisiblePosMid ;
			  break ;
		      }
		      
		      cmAttr2IMTextAttr(p->string.attr, rp->ce_text_attr,p->string.len,rp->ce_text);
		      imm_trace("IMM_PREEDIT_DRAW",wc_text,p->string.len);
		      break;
		    case LE_PARTIAL_UPDATE:
		      p->chg_top = 0 ;
		      p->chg_len = 0 ;
		      p->cur = 0 ;
		      wc_text =(wchar_t*)alloc_slot(session_id,
						    (session->PreEditTextInfo.string.len + p->string.len + 1)*sizeof(wchar_t));
		      p->string.attr = (IMTextAttrType *)
			  alloc_slot(session_id, strlen(rp->ce_text_attr)*sizeof(IMTextAttrType));
		      mbstowcs(wc_text,rp->ce_text,p->string.len);
		      session->PreEditTextInfo.string.len += wslen(wc_text);
		      wscpy(session->PreEditTextInfo.string.Text_data.text_wc
			      +session->PreEditTextInfo.chg_top, wc_text);
		      cmAttr2IMTextAttr(session->PreEditTextInfo.string.attr
					+session->PreEditTextInfo.chg_top,
					rp->ce_text_attr,
					session->PreEditTextInfo.string.len,
					rp->ce_text);
		      wsncpy(wc_text,
			       session->PreEditTextInfo.string.Text_data.text_wc,
			       session->PreEditTextInfo.string.len );
		      p->string.Text_data.text_wc = wc_text ;
		      
		      p->string.Text_data.text_wc
			  [session->PreEditTextInfo.string.len] = 0 ;
#ifdef SVR4
		      memmove(session->PreEditTextInfo.string.attr
			    + session->PreEditTextInfo.string.len ,
			    p->string.attr,
			    sizeof(unsigned char)) ; 
#else
		      bcopy(p->string.attr, session->PreEditTextInfo.string.attr
			    + session->PreEditTextInfo.string.len ,
			    sizeof(unsigned char)) ; 
#endif /* SVR4 */
		      p->string.len = session->PreEditTextInfo.string.len ;
		      p->string.encoding_is_wchar = True ;
		      p->string.visible_pos = calc_visible_pos(rp->ce_v_pos,
							   rp->ce_text,
							   p->string.len);
		      switch(rp->ce_v_type){
			case POS_END:
			default:
			  p->string.visible_type = XIMVisiblePosEnd ;
			  break ;
			case POS_START:
			  p->string.visible_type = XIMVisiblePosStart ;
			  break ;
			case POS_MID:
			  p->string.visible_type = XIMVisiblePosMid ;
			  break ;
		      }
		      imm_trace("IMM_PREEDIT_DRAW",wc_text,p->string.len);
		      break;
		  }
	      break;
	      }
	  }
	    break ;
	  case ENV_SELECT_RESET:
	    imm_trace("IMM_RESET",0,0);
	    lp=(iml_inst*)alloc_slot(session_id, sizeof(iml_inst));
	    lp->opcode = IMM_RESET ;
		lp->next = NULL ;
	    break;
	  case ENV_SELECT:
	    if(get_current_region(session) != LOOKUP ){
		lp=(iml_inst *)alloc_slot(session_id,
			  sizeof(IMM_Region)+sizeof(iml_inst));
		lp->opcode = IMM_SET_REGION ;
		lp->next = NULL ;
		imm_trace("IMM_SET_REGION(pseudo LOOKUP)",0,0);
		lp->operand = (caddr_t) LOOKUP ;
		pseudo_packet++ ;
		put_current_region(session, LOOKUP) ;
	    } else {
		register XIMChoices *c ;
		register IMString *s ;
		register wchar_t *w ;
		register e_char **e ;
		register IMTextAttrType *a ;
		register l ;
		
		lp=(iml_inst*)alloc_choices_slot(session_id, sizeof(iml_inst) +
					 sizeof(XIMChoices) );
		lp->opcode = IMM_LOOKUP_DRAW ;
		c = (XIMChoices*) &lp->operand;
		c->choices.value = (IMString *)alloc_choices_slot(
		      session_id, rp->ce_ncandidate * sizeof(IMString)) ;
		c->n_choices = rp->ce_ncandidate ;
		e = rp->ce_candidate ;
		c->choice_per_window = c->n_choices ; /* XXX */
		s = c->choices.value ;
		c->max_len = 0 ;
		for(i = 0 ; i < c->n_choices ; i++){
		    l = strlen(e[i])*sizeof(wchar_t)+2 ;
		    w = (wchar_t *)alloc_choices_slot(session_id, l);
		    mbstowcs(w, e[i], l);
		    s[i].len = wslen(w);
		    if(s[i].len > c->max_len) {
			c->max_len = s[i].len ;
		    }
		    s[i].attr =
			(IMTextAttrType*)alloc_slot(session_id, s[i].len * sizeof(IMTextAttrType)  );
		    s[i].encoding_is_wchar = True ;
		    s[i].Text_data.text_wc = w ;
		}
		session->choices = c ;
		imm_trace("IMM_LOOKUP_DRAW",0,c->n_choices);	    
	    }
	    break;
	  case ENV_SELECT_END:
	    imm_trace("IMM_LOOKUP_DONE",0,0);
	    lp=(iml_inst*)alloc_slot(session_id, sizeof(iml_inst));
	    lp->opcode = IMM_LOOKUP_DONE ;
		lp->next = NULL ;
	    pop_current_region(session);
	    break;
	  case ENV_SELECT_NEXT:
	    imm_trace("IMM_LOOKUP_PROSSES(NEXT)",0,0);
	    lp=(iml_inst*)alloc_slot(session_id, sizeof(iml_inst));
	    lp->opcode = IMM_LOOKUP_PROCESS ;
		lp->next = NULL ;

	    break;
	  case ENV_SELECT_PREV:
	    imm_trace("IMM_LOOKUP_PROCESSPREV)",0,0);
	    lp=(iml_inst*)alloc_slot(session_id, sizeof(iml_inst));
	    lp->opcode = IMM_LOOKUP_PROCESS ;
		lp->next = NULL ;

	    break;
	  case ENV_SELECT_COMMIT:
	    size_of_operand = (strlen(rp->ce_string)+1)*sizeof(wchar_t) ;
	    lp = (iml_inst *)alloc_slot(session_id,  size_of_operand + sizeof(iml_inst) );
	    lp->opcode = IMM_LOOKUP_PROCESS ;
		lp->next = NULL ;
	    lp->operand = (caddr_t)key_event->key ;
/*     	    mbstowcs(&lp->operand,rp->ce_sel_string, size_of_operand) ;
*/
	    lp->size_of_operand = size_of_operand ;
	    imm_trace("IMM_LOOKUP_PROCESS",0,key_event->key);
	    break;
	  case ENV_SELECT_TEST:
	    IMLogicError("se_select_test(rp->ce_string)");
	    break;
	  case ENV_SET_MODE:
#ifndef notdef
	    if(!(remainder & STATUS_DRAW_REQUIRED)){
		lp=(iml_inst *)alloc_slot(session_id,
				      sizeof(IMM_Region)+sizeof(iml_inst));
		lp->opcode = IMM_SET_REGION ;
		lp->next = NULL ;
		imm_trace("IMM_SET_REGION(pseudo STATUS)",0,0);
		lp->operand = (caddr_t)STATUS ;
		pseudo_packet++ ;
		remainder |= STATUS_DRAW_REQUIRED ;
		put_current_region(session, STATUS) ;

	    } else {
		XIMStatusCBData *q ;
		size_of_operand = DEFAULTStatusStringRemainBufferSize ;
		wc_text = session->StatusStringRemainBuffer.buf ;
		lp = (iml_inst*)alloc_slot(session_id,
					   sizeof(iml_inst)+
					   sizeof(XIMStatusCBData));
		p = (IMTextInfo *)alloc_slot(session_id,
					     sizeof(IMTextInfo));
		lp->opcode = IMM_STATUS_DRAW ;
		lp->next = NULL ;
		q = (XIMStatusCBData *)&lp->operand ;
		make_status_string(session, wc_text,rp->ce_mode_list);
		/*
		 * could be re-allocated in make_status_string
		 */
		wc_text = session->StatusStringRemainBuffer.buf ; 
		q->type = TextType ;
		q->XIMStatusData.text = p ;
		p->string.len = wslen(wc_text);
		p->string.Text_data.text_wc = wc_text ;
		p->string.encoding_is_wchar = True ;
		p->string.attr = (IMTextAttrType *)alloc_slot(session_id,
				      p->string.len*sizeof(IMTextAttrType));
		imm_trace("IMM_STATUS_DRAW",wc_text,p->string.len);
		remainder &= ~STATUS_DRAW_REQUIRED ;
	    }		
#else	    
	    if(get_current_region(session) != STATUS ){
		lp=(iml_inst *)alloc_slot(session_id,
					  sizeof(IMM_Region)+sizeof(iml_inst));
		lp->opcode = IMM_SET_REGION ;
		lp->next = NULL ;
		imm_trace("IMM_SET_REGION(pseudo STATUS)",0,0);
		lp->operand = (caddr_t)STATUS ;
		put_current_region(session,STATUS) ;
		pseudo_packet++ ;
	    } else {
		XIMStatusCBData *q ;
		switch(remainder & STATUS_DONE_REQUIRED){
		  case NULL:
		    size_of_operand = (strlen(rp->ce_mode_list)+1)*sizeof(wchar_t);
		    wc_text = (wchar_t *)alloc_slot(session_id,
						    size_of_operand) ;
		    lp = (iml_inst*)alloc_slot(session_id,
					       sizeof(iml_inst)+
					       sizeof(XIMStatusCBData));
		    p = (IMTextInfo *)alloc_slot(session_id,
						 sizeof(IMTextInfo));
		    lp->opcode = IMM_STATUS_DRAW ;
		lp->next = NULL ;
		    q = (XIMStatusCBData *)&lp->operand ;
		    make_status_string(session, wc_text,rp->ce_mode_list);
		    q->type = TextType ;
		    q->XIMStatusData.text = p ;
		    p->string.len = wslen(wc_text);
		    p->string.Text_data.text_wc = wc_text ;
		    p->string.encoding_is_wchar = True ;
		    p->string.attr = (IMTextAttrType *)alloc_slot(session_id,
				  p->string.len*sizeof(IMTextAttrType));
		    imm_trace("IMM_STATUS_DRAW",wc_text,p->string.len);
		    pseudo_packet ++ ;
		    remainder |= STATUS_DONE_REQUIRED ;
		    break ;
		  case STATUS_DONE_REQUIRED:
		    remainder &= ~STATUS_DONE_REQUIRED ;
		    lp=(iml_inst*)alloc_slot(session_id, sizeof(iml_inst));
		    lp->opcode = IMM_STATUS_DONE ;
		lp->next = NULL ;
		    lp->size_of_operand = 0 ;
		    pop_current_region(session);
		    imm_trace("IMM_STATUS_DONE(pseudo)",wc_text,p->string.len);
		    break ;
		}
		
	    }
#endif	    
	    break;
	  case ENV_MISC_RESET:
	    imm_trace("IMM_NOP(ENV_MISC_RESET)",0,0);
	    lp=(iml_inst*)alloc_slot(session_id, sizeof(iml_inst));
	    lp->opcode = IMM_NOP ;
		lp->next = NULL ;
	    break;
	  case ENV_M_INTERACTIVE:
	    imm_trace("IMM_NOP(ENV_M_INTERACTIVE)",0,0);
	    lp=(iml_inst*)alloc_slot(session_id, sizeof(iml_inst));
	    lp->opcode = IMM_NOP ;
		lp->next = NULL ;
	    break;
	  case ENV_M_LABEL:
	    imm_trace("IMM_NOP(ENV_M_LABEL)",0,0);
	    lp=(iml_inst*)alloc_slot(session_id, sizeof(iml_inst));
	    lp->opcode = IMM_NOP ;
		lp->next = NULL ;
	    break;
	    break;
	  case ENV_M_MESS:
	    imm_trace("IMM_NOP(ENV_M_MESS)",0,0);
	    lp=(iml_inst*)alloc_slot(session_id, sizeof(iml_inst));
	    lp->opcode = IMM_NOP ;
		lp->next = NULL ;
	    break;
	  default :
	    imm_trace("IMM_NOP(UNKNOWN)",0 ,0);
	    lp=(iml_inst*)alloc_slot(session_id, sizeof(iml_inst));
	    lp->opcode = IMM_NOP ;
		lp->next = NULL ;
	    break;
	}
	if(count){
	    while(clp->next){
		clp = clp->next ;
	    }
	    if(clp != lp)
		clp->next = lp ;
	    if(pseudo_packet){
		pseudo_packet -- ;
		continue ;
	    }
	} else {
	    lp->next = 0 ;
	    *rrv = clp = lp ;
	    if(pseudo_packet){
		pseudo_packet -- ;
		count ++ ;
		continue ;
	    }
	}
	if (rp->ce_next != NULL) {
	    rp = rp->ce_next;
	    count++;
	    continue ;
	} else {
	    count = 0 ;
	    break;
	}
	
    }
    return(&lp->next); /* iml_inst lin last point */
}

make_status_string(session,ws,s)
IMLogic_session_t *session ; 
wchar_t *ws ;
char *s ;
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
    
    mbstowcs(s2, s, BUFSIZE);
    
    strtows(w,"(");
    list[i] = (wchar_t *) wstok(s2, w);
    for (i = 1, num = 0;
	 ((list[i] =  wstok(NULL, w)) != NULL);
	 i++, num++);
    strtows(w,")");
    for (i = 0; ((wstok(list[i], w)) != NULL); i++);

    strtows(w," ");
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
	    if (!wscmp(session->CurrentStatusString[i].name, name[j])){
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
init_status_string(session, path)
IMLogic_session_t *session ;
unsigned char         *path;
{
    FILE           *status_file;
    char           *name;
    char           *value;
    char           *p1, *p2;
    char            buf[BUFSIZE];
    wchar_t	   buf2[BUFSIZE];
   char           *index();
    register j, k;
    

    session->NStatusInFile = -1 ;
    if ((status_file = fopen(path, "r")) != NULL) {
	while ((fgets(buf, BUFSIZE, status_file)) != NULL) {
	    if (buf[0] == '#')
		continue;
	    session->NStatusInFile++;
	    p1 = buf;
	    p2 = index(p1, ':');
	    *p2 = '\0';
	    mbstowcs(session->StatusString[session->NStatusInFile].name,
		     p1, p2 - p1);
	    p1 = p2 + 1;
	    p2 = index(p1, ':');
	    *p2 = '\0';
	    mbstowcs(session->StatusString[session->NStatusInFile].value,
		     p1, p2 - p1);
	    p1 = p2 + 1;
	    p2 = index(p1, ':');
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
	IMLogicError("Status Region data file does not exist\n");
    }
}

static
eval_cm_to_env_packet(session_id, cte, rrv,key_event)
int session_id ;
register struct cm_to_env *cte;
iml_inst **rrv;
key_struct *key_event ;

{
    static previous_session_id = -1 ;
    static IMLogic_session_t *session ;

    if(previous_session_id != session_id) /* cache */{
	session = get_iml_session(session_id);
	previous_session_id = session_id;
    }
    eval_it(session_id, session, cte, rrv, key_event);
    check_implicit_commit(session_id, session, rrv, key_event);
}
check_implicit_commit(session_id, session, rrv, key_event)
int session_id ;
IMLogic_session_t *session ;
iml_inst **rrv;
key_struct *key_event ;/*Doesn't use yet because immgr looks at only opcode*/
{
    iml_inst *p = *rrv ;

    do {
	if(p->opcode == IMM_COMMIT){

	    if(p->next){
		session->remainder = p->next ;
		p->next = (iml_inst*)alloc_slot(session_id, sizeof(iml_inst));
		p = p->next ;
		p->opcode = IMM_PUT_QUEUE ;
		p->next = NULL ;
		imm_trace("IMM_PUT_QUEUE",0 ,0);
		return ;
	    }
	}
	p = p->next ;
    }while(p);
}


iml_close(session_id, rrv)
int session_id ;
iml_inst **rrv ;
{

}

iml_get_key(session_id, rrv, key)
int session_id;
iml_inst **rrv;
IML_get_key *key;
{
    IMLogic_session_t *s ;
    key_struct *d ;
    
    if(*key != CONVERSION_ON_KEY){
	IMLogicError("Warning: iml_get_key can only return CONVERSION_ON_KEY");
    }
    s = get_iml_session(session_id);
    *rrv=(iml_inst*)alloc_slot(session_id, sizeof(iml_inst) +
			     sizeof(key_struct));
    (*rrv)->opcode = IMM_KEY_INFO ;
    (*rrv)->next = NULL ;
    d =  (key_struct *) &((*rrv)->operand);
    wscpy(d->key_string,s->k);
    imm_trace("IMM_KEY_INFO",d->key_string,d->key_string);

}
iml_get_key_map(session_id, rrv, key, key_info)
int session_id;
iml_inst **rrv;
IML_get_key *key;
key_struct *key_info;
{

}

iml_set_key(session_id, rrv, key)
int session_id;
iml_inst **rrv;
IML_get_key key;
{
    IMLogic_session_t *s ;
    key_struct *d ;
    
    if(key != CONVERSION_ON_KEY){
	IMLogicError("Warning: iml_get_key can only return CONVERSION_ON_KEY");
    }
    s = get_iml_session(session_id);
    *rrv=(iml_inst*)alloc_slot(session_id, sizeof(iml_inst) +
			     sizeof(key_struct));
    (*rrv)->opcode = IMM_KEY_INFO ;
    (*rrv)->next = NULL ;
    d =  (key_struct *) &((*rrv)->operand);
    wscpy(d->key_string,s->k);

}
iml_set_key_map(session_id, rrv, key, key_info)
int session_id;
iml_inst **rrv;
IML_get_key key;
key_struct *key_info;
{

}
iml_set_keyboard_state(session_id, rrv, key_buttons)
int session_id ;
iml_inst **rrv;
IMKeyState key_buttons;
{
    IMLogic_session_t *session ;
    register IMString *s ;
    register i ;
    register iml_inst *lp, *clp;
    XIMStatusCBData *q ;
    IMTextInfo *p ;
    wchar_t *wc_text ;
    int	current_region ;

    imm_trace("IMM_SET_KEYBOARD_STATE",0,key_buttons);
    session = get_iml_session(session_id);
    current_region = get_current_region(session);
    if(key_buttons == MODE_SWITCH_ON){
	
    } else {

    }

#ifdef ALWAYS_SET_REGION_REQUIRED
    *rrv = lp =(iml_inst *)alloc_slot(session_id,
			      sizeof(IMM_Region)+sizeof(iml_inst));
    lp->opcode = IMM_SET_REGION ;
    imm_trace("IMM_SET_REGION(pseudo STATUS)",0,0);
    lp->operand = (caddr_t)STATUS ;
    lp->next = (iml_inst*)alloc_slot(session_id,
				   sizeof(iml_inst)+
				   sizeof(XIMStatusCBData));
    lp = lp->next ;
#else
    *rrv = lp = (iml_inst*)alloc_slot(session_id,
				   sizeof(iml_inst)+
				   sizeof(XIMStatusCBData));
#endif
    lp->next = NULL ;

    wc_text = session->StatusStringRemainBuffer.buf ;
    p = (IMTextInfo *)alloc_slot(session_id,
				 sizeof(IMTextInfo));
    lp->opcode = IMM_STATUS_DRAW  ;
    q = (XIMStatusCBData *)&lp->operand ;
    q->type = TextType ;
    q->XIMStatusData.text = p ;
    p->string.len = wslen(wc_text);
    p->string.Text_data.text_wc = wc_text ;
    p->string.encoding_is_wchar = True ;
    p->string.attr = (IMTextAttrType *)alloc_slot(session_id,
			  p->string.len*sizeof(IMTextAttrType));
    imm_trace("IMM_STATUS_DRAW(UPDATE)",wc_text,p->string.len);

#ifdef  ALWAYS_SET_REGION_REQUIRED
    lp->next =(iml_inst *)alloc_slot(session_id,
			      sizeof(IMM_Region)+sizeof(iml_inst));
    lp=lp->next ;
    lp->opcode = IMM_SET_REGION ;
    imm_trace("IMM_SET_REGION(resume)",0,current_region);
    lp->operand = (caddr_t)current_region ;
#endif
    lp->next = 0 ;
}

iml_reset(session_id, rrv)
int session_id ;
iml_inst **rrv ;
{

}
iml_set_choice(session_id, rrv, choice_string)
int session_id ;
iml_inst **rrv ;
wchar_t *choice_string ;
{
    IMLogic_session_t *session ;
    static struct cm_to_env cte ;
    static struct cm_to_env *ctep = &cte ;
    static struct env_to_cm etc ;
    register XIMChoices *c ;
    register IMString *s ;
    register i ;

    session = get_iml_session(session_id);
    if(!(session->engine_status & CONVERSION_ON)) {
	make_conversion_on(session_id, rrv);
    }	
    etc.ec_operation = CM_SELECT ;
    c = session->choices ;
    s = c->choices.value ;
    for (i = 0 ; i< c->n_choices; i++){
	if(!wsncmp(s[i].Text_data.text_wc, choice_string, s[i].len))
	    break ;
    }
    etc.ec_select = i ;
    etc.ec_next = NULL ;
    ctep = cm_put(session->language_engine, session_id, &etc);
    eval_cm_to_env_packet(session_id, ctep, rrv);
    release_choices_slot(session_id);
}
IMLogicError(s)
char * s;
{
    fprintf(stderr, "%s\n", s);
    abort(1);
}
static
cmAttr2IMTextAttr(p, q, len, e)
char *e ;
IMTextAttrType *p ;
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
	    p[j] |= IMAttrReverse ;
	else
	    p[j] |= IMAttrUnderline ; /* because of cm bug */
/*
 * Because of CM bug .....
	if(r == 0){
	    p[j] = IMAttrPlain ;
	    continue ;
	}
 *	if(r & ATTR_UNDERLINE) p[j] |= IMAttrUnderline ;
 */
#endif
    }
    
    iml_xdmem(p,len*sizeof(IMTextAttrType)) ;
}
static
calc_visible_pos(bpos, mbs, maxlen)
int bpos;
char *mbs;
int maxlen;
{
    register i, j, l ;

    for(i=0, j=0; i<bpos && j <= (maxlen +1);i+=l, j++){
	l=mblen(mbs+i,4);
    }
    return(j);
}
