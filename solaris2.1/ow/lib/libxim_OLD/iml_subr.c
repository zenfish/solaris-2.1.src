/* 
 *     @(#)iml_subr.c 1.12 91/07/03
 */
#include <stdio.h>
#include <stdlib.h>
#include <euc.h>
#include <widec.h>
#include <ctype.h>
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

 
#ifdef notdef
#define SPECIAL_MALLOC 1
#define DEBUG 1
#endif
int imlogic_trace = 0x40 ;



/*
 * IMLogic_session link terminal
 */
imlogic_session_t *imlogic_session = 0 ;
/*
 * 
 */

imlogic_session_t *
   get_iml_session(session_id)
int session_id ;
{
    register imlogic_session_t *session ;

    session = imlogic_session ;
    if(!session){
	return((void *)-1);
    }
    while(session){
	if(session->session_id == session_id){
	    return(session);
	} else if (session->next){
	    session = session->next;
	} else {
	    return((void *)-1);
	}
    }
    
}

Public Status
_iml_make_commit_inst(s, rrv, l, mbcs)
iml_session_t *s ;
iml_inst **rrv ;
int l ; /* length of Lookuped string */
char *mbcs ; /* Multi byte committed string */
{
    iml_inst *rv ;
    int sz = l+sizeof(committed_string_t)+1;
    committed_string_t *cs ;

    if(l<=0){
        return -1;
    }
    rv = *rrv = (iml_inst*)_iml_new(s,sizeof(iml_inst) + sz );
    rv->opcode = IMM_COMMIT ;
    rv->next = NULL ;
    rv->size_of_operand = sz ;
    cs = (committed_string_t *)&rv->operand ;
    if(l>0){
        if(s->keysym == NoSymbol){
            cs->status = XLookupChars ;
        } else {
            cs->status = XLookupBoth ;
        }
    } else {
        if(s->keysym == NoSymbol){
            cs->status = XLookupNone ;
        } else {
            cs->status = XLookupKeySym ;
        }
    }
    cs->keysym = s->keysym ;
    strncpy(cs->string, mbcs, l) ;
    cs->string[l] = '\0' ;
    _imm_trace("IMM_COMIT",cs->string,sz);

    return 0;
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

IMM_Region
get_current_region(s)
imlogic_session_t *s ;
{
    iml_region_stack_t *cr = & s->current_region ;
    
    while(cr->next){
	cr = cr->next ;
    }
    return(cr->region);
}

put_current_region(s,r)
imlogic_session_t *s ;
IMM_Region r ;
{
    iml_region_stack_t *cr = & s->current_region ;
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
	cr->next = (iml_region_stack_t *)
	    calloc(1, sizeof(iml_region_stack_t));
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
imlogic_session_t *s;
{
    iml_region_stack_t *cr = & s->current_region ;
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
/*
 * post processor of the packets which passes to immgr
 */
iml_post_proc(session_id, session, rrv, key_event)
int session_id ;
imlogic_session_t *session ;
iml_inst **rrv;
key_struct *key_event ;/*Doesn't use yet because immgr looks at only opcode*/
{
    iml_inst *p = *rrv ;
    iml_inst *pp = 0;
    iml_inst *lp = 0;
    int HowManyPacket = 0 ;

    do {
	HowManyPacket ++ ;
	switch((p->opcode) & (~IMM_CB_RESULT_REQUIRED )){
	  case IMM_NOP :
	    break ;
	  case IMM_RESET :
	    iml_inst_trace(session_id," RESET");
	    break ;
	  case IMM_COMMIT :
	    iml_inst_trace(session_id," COMMIT");
	    if(p->next){
		session->remainder = p->next ;
		p->next = (iml_inst*)alloc_slot(session_id, sizeof(iml_inst));
		p = p->next ;
		p->opcode = IMM_PUT_QUEUE ;
		p->next = NULL ;
		imm_trace(" PUT_QUEUE",0 ,0);
		return ;
	    }
	    break ;
	  case IMM_CONVERSION_OFF :
	    iml_inst_trace(session_id," CONVERSION_OFF");
	    break ;
/*
 * PREEDIT REGION POST PROCCESS
 */
	  case IMM_PREEDIT_START :
	    if(session->active_regions & PREEDIT_IS_ACTIVE){
		p->opcode = IMM_NOP ;
	    } else {
		iml_inst_trace(session_id," PREEDIT_START");
		session->active_regions |= PREEDIT_IS_ACTIVE ;
	    }
	    break ;
	  case IMM_PREEDIT_CARET :
	    iml_inst_trace(session_id," PREEDIT_CARET");
	    goto post_preedit;
	  case IMM_PREEDIT_DRAW :
	    iml_inst_trace(session_id," PREEDIT_DRAW");
post_preedit:	    
	    if(!(session->active_regions & PREEDIT_IS_ACTIVE)){
		lp=(iml_inst*)alloc_slot(session_id, sizeof(iml_inst));
		lp->operand = (caddr_t)IMM_PREEDIT_START ;
		lp->next = p ;
		if(pp){
		    pp->next = lp ;
		} else {
		    p = *rrv = lp ;
		}
		session->active_regions |= PREEDIT_IS_ACTIVE ;
	    }
	    break ;
	  case IMM_PREEDIT_DONE:
	    if(!(session->active_regions & PREEDIT_IS_ACTIVE)){
		p->opcode = IMM_NOP ;
	    } else {
		session->active_regions &= ~PREEDIT_IS_ACTIVE;
		iml_inst_trace(session_id," PREEDIT_DONE");
	    }
	    break;
/*
 * AUX REGION POST PROCCESS
 */
	  case IMM_AUX_START :
	    if(session->active_regions & AUX_IS_ACTIVE){
		p->opcode = IMM_NOP ;
	    } else {
		iml_inst_trace(session_id," AUX_START");
		session->active_regions |= AUX_IS_ACTIVE ;
	    }
	    break ;
	  case IMM_AUX_DRAW :
	    iml_inst_trace(session_id," AUX_DRAW");
	    goto post_aux;
	    break ;
	  case IMM_AUX_PROCESS :
	    iml_inst_trace(session_id," AUX_PROCESS");
post_aux:	    
	    if(!(session->active_regions & AUX_IS_ACTIVE)){
		iml_inst_trace(session_id,"<It might be crash>");
		lp=(iml_inst*)salloc_slot(session, sizeof(iml_inst));
		lp->operand = (caddr_t)IMM_AUX_START ;
		lp->next = p ;
		if(pp){
		    pp->next = lp ;
		} else {
		    p = *rrv = lp ;
		}
		session->active_regions |= AUX_IS_ACTIVE ;
	    }
	    break ;
	  case IMM_AUX_DONE :
	    if(!(session->active_regions & AUX_IS_ACTIVE)){
		p->opcode = IMM_NOP ;
	    } else {
		session->active_regions &= ~AUX_IS_ACTIVE;
		iml_inst_trace(session_id," AUX_DONE");
	    }
	    break ;
/*
 * LOOKUP REGION POST PROCCESS
 */
	  case IMM_LOOKUP_START :
	    if(session->active_regions & LOOKUP_IS_ACTIVE){
               /* Nothing */
	    } else {
		session->active_regions |= LOOKUP_IS_ACTIVE ;
		iml_inst_trace(session_id," LOOKUP_START");
	    }
	    break ;
	  case IMM_LOOKUP_DRAW :
	    iml_inst_trace(session_id," LOOKUP_DRAW");
	    goto post_lookup;
	    break ;
	  case IMM_LOOKUP_PROCESS :
	    iml_inst_trace(session_id," LOOKUP_PROCESS");
post_lookup:
	    if(!(session->active_regions & LOOKUP_IS_ACTIVE)){
		XIMLookupStartCallbackStruct *ls;

		/*
		 * XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX
		 * XXXXXXX Assume always CBIsMaster XXXXXXXXXXX
		 */
		iml_inst_trace(session_id,"<It might be crash>");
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
		if(pp){
		    pp->next = lp ;
		} else {
		    p = *rrv = lp ;
		}
		session->active_regions |= LOOKUP_IS_ACTIVE ;
	    }
	    break ;
	  case IMM_LOOKUP_DONE :
	    if(!(session->active_regions & LOOKUP_IS_ACTIVE)){
		p->opcode = IMM_NOP ;
	    } else {
		iml_inst_trace(session_id," LOOKUP_DONE");
		session->active_regions &= ~LOOKUP_IS_ACTIVE;
	    }
	    break ;
/*
 * STATUS REGION POST PROCCESS
 */
	  case IMM_STATUS_START :
	    if(session->active_regions & STATUS_IS_ACTIVE){
		p->opcode = IMM_NOP ;
	    } else {
		iml_inst_trace(session_id," STATUS_START");
		session->active_regions |= STATUS_IS_ACTIVE ;
	    }
	    break ;
	  case IMM_STATUS_DRAW :
	    iml_inst_trace(session_id," STATUS_DRAW");
	    break ;
	  case IMM_STATUS_DONE :
	    if(!(session->active_regions & STATUS_IS_ACTIVE)){
		p->opcode = IMM_NOP ;
	    } else {
		iml_inst_trace(session_id," STATUS_DONE");
		session->active_regions &= ~STATUS_IS_ACTIVE;
	    }
	    break ;
/*
 * MISCELLANEOUS POST PROCCESS
 */
	  case IMM_KEY_INFO :
	    iml_inst_trace(session_id," KEY_INFO");
	    break ;
	  case IMM_PUT_QUEUE :
	    iml_inst_trace(session_id," PUT_QUEUE");
	    break ;
	  default:
	    iml_inst_trace(session_id,"UNKNOWN");
	    break ;
	}
	pp = p ;
	p = p->next ;
    }while(p);
    iml_inst_trace(session_id,"\n");
}


iml_generic_get_key(session, rrv, key)
imlogic_session_t *session;
iml_inst **rrv;
IML_get_key *key;
{
    imlogic_session_t *s ;
    key_struct *d ;
    
    if(*key != CONVERSION_ON_KEY){
	IMLogicError("Warning: iml_get_key can only return CONVERSION_ON_KEY");
    }
    *rrv=(iml_inst*)salloc_slot(session, sizeof(iml_inst) +
			     sizeof(key_struct));
    (*rrv)->opcode = IMM_KEY_INFO ;
    (*rrv)->next = NULL ;
    d =  (key_struct *) &((*rrv)->operand);
    wscpy(d->key_string,session->k);
    imm_trace("IMM_KEY_INFO",d->key_string,(unsigned short)d->key_string);

}

iml_generic_get_key_map(session, rrv, key, key_info)
imlogic_session_t *session;
iml_inst **rrv;
IML_get_key *key;
key_struct *key_info;
{

}

iml_generic_set_key(session, rrv, key)
imlogic_session_t *session;
iml_inst **rrv;
IML_get_key key;
{
    key_struct *d ;
    
    if(key != CONVERSION_ON_KEY){
	IMLogicError("Warning: iml_get_key can only return CONVERSION_ON_KEY");
    }
    *rrv=(iml_inst*)salloc_slot(session, sizeof(iml_inst) +
			     sizeof(key_struct));
    (*rrv)->opcode = IMM_KEY_INFO ;
    (*rrv)->next = NULL ;
    d =  (key_struct *) &((*rrv)->operand);
    wscpy(d->key_string,session->k);

}
iml_generic_set_key_map(session, rrv, key, key_info)
imlogic_session_t *session;
iml_inst **rrv;
IML_get_key *key;
key_struct *key_info;
{

}

iml_generic_set_keyboard_state(session, rrv, key_buttons)
imlogic_session_t *session ;
iml_inst **rrv;
IMKeyState *key_buttons;
{
    register XIMText *s ;
    register i ;
    register iml_inst *lp, *clp;
    XIMStatusDrawCallbackStruct *q ;
    XIMText *p ;
    wchar_t *wc_text ;
    int	current_region ;

    imm_trace("IMM_SET_KEYBOARD_STATE",0,key_buttons);
    current_region = get_current_region(session);
    if(*key_buttons == MODE_SWITCH_ON){
	
    } else {

    }

#ifdef ALWAYS_SET_REGION_REQUIRED
    *rrv = lp =(iml_inst *)salloc_slot(session,
			      sizeof(IMM_Region)+sizeof(iml_inst));
    lp->opcode = IMM_SET_REGION ;
    imm_trace("IMM_SET_REGION(pseudo STATUS)",0,0);
    lp->operand = (caddr_t)STATUS ;
    lp->next = (iml_inst*)salloc_slot(session,
				   sizeof(iml_inst)+
				   sizeof(XIMStatusCBData));
    lp = lp->next ;
#else
    *rrv = lp = (iml_inst*)salloc_slot(session,
				   sizeof(iml_inst)+
				   sizeof(XIMStatusDrawCallbackStruct));
#endif
    lp->next = NULL ;

    wc_text = session->StatusStringRemainBuffer.buf ;
    p = (XIMText *)salloc_slot(session,
				 sizeof(XIMText));
    lp->opcode = IMM_STATUS_DRAW  ;
    q = (XIMStatusDrawCallbackStruct *)&lp->operand ;
    q->type = XIMTextType ;
    q->data.text = p ;
    p->length = wslen(wc_text);
    p->string.wide_char = wc_text ;
    p->encoding_is_wchar = True ;
    p->feedback = (XIMFeedback *)salloc_slot(session,
			  p->length*sizeof(XIMFeedback));
    imm_trace("IMM_STATUS_DRAW(UPDATE)",wc_text,p->length);

#ifdef  ALWAYS_SET_REGION_REQUIRED
    lp->next =(iml_inst *)salloc_slot(session,
			      sizeof(IMM_Region)+sizeof(iml_inst));
    lp=lp->next ;
    lp->opcode = IMM_SET_REGION ;
    imm_trace("IMM_SET_REGION(resume)",0,current_region);
    lp->operand = (caddr_t)current_region ;
#endif
    lp->next = 0 ;
}

IMLogicError(s)
char * s;
{
    fprintf(stderr, "%s\n", s);
    abort();
}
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


/*
 * TRACE ROUTINES
 */

iml_inst_trace(id,s)
int id ;
char *s ;
{
#ifdef DEBUG
    static neednl ;
    if(imlogic_trace & 0x40) {
	if(*s == '\n'){
	    if(neednl){
		fprintf(stderr,"%s",s);
	    }
	    neednl = 0 ;
	} else {
	    neednl++;
	    fprintf(stderr,"%s%d",s,id);
	}
    }
#endif
}

iml_trace(id,s,s2)
int id ;
char *s ;
wchar_t *s2 ;
{
#ifdef DEBUG
    if(imlogic_trace & 0x1) {
	fprintf(stderr,"M->L(%d): %s",id, s);
	if(s2){
	    fprintf(stderr," %ws - 0x%x ",s2, *s2);
	}
	fprintf(stderr,"\n");	
    }
#ifdef CALL_MALLOC_VERIFY
    if(imlogic_trace & 0x10 )
	if(!malloc_verify())
	    fprintf(stderr,"MALLOC_VERIFY RETURNS 0\n");
#endif
#endif
}

imm_trace(s1,s2,d)
char *s1 ;
wchar_t *s2 ;
unsigned short d;
{
#ifdef DEBUG
    if(imlogic_trace & 0x1)  {
	fprintf(stderr,"L->M: %s ",s1);
	if(s2 == NULL){
	    fprintf(stderr,"- ");
	} else {
	    fprintf(stderr,"'%ws' ",s2);
	}
	fprintf(stderr,"0x%x\n",d);
    }
#ifdef CALL_MALLOC_VERIFY
    if(imlogic_trace & 0x10 )
	if(!malloc_verify())
	    fprintf(stderr,"MALLOC_VERIFY RETURNS 0\n");
#endif    
#endif
    
}
iml_slot_trace(s, session, new, ptr, size, link_depth)
char *s ;
imlogic_session_t *session ;
Iml_inst_slot_t *new ;
char *ptr ;
{
#ifdef DEBUG
    if(imlogic_trace & 0x4) 
	fprintf(stderr,
		"%s session0x%x slot:0x%x adrress:0x%x size:0x%x link depth %d\n",
		s, session, new, ptr, size, link_depth
		);
#ifdef CALL_MALLOC_VERIFY
    if(imlogic_trace & 0x10 )
	if(!malloc_verify())
	    fprintf(stderr,"MALLOC_VERIFY RETURNS 0\n");
#endif    
#endif    
}    

static int byte_of_line = 16 ;

iml_xdmem(top, len)
char *	top;
int	len;
{
    register	char *i,*j;
    register 	print_len ;
    
    if(!(imlogic_trace & 0x2)) return;
    j = top + len ;
    i = top ;
    while ( (print_len = j-i) >0 ) {
	if(print_len > byte_of_line){
	    fmtprt(i, i, byte_of_line);
	    i+=byte_of_line ;
	} else {
	    fmtprt(i, i, print_len);
	    break ;
	}
    }
    fflush(stderr);
}
static
    fmtprt(data, offset, lsize)
char   *data;
long    offset;
short   lsize;
{
    short   n;
    char	linebuf[BUFSIZE];
    char	*line = linebuf, *p;
    
    sprintf(line, "  %08lx   ", offset);
    p = line + 13;
    for (n = 0; n < byte_of_line; n++) {
	*p++ = ' ';
	if (n >= lsize) {
	    sprintf(p, "    ");
	    p += 4;
	    ++n;
	} else {
	    sprintf(p, "%02x", *((unsigned char *)data + n));
	    p += 2;
	    if ((++n) == lsize)
		sprintf(p, "  ");
	    else
		sprintf(p, "%02x", *((unsigned char *)data + n));
	    p += 2;
	}
    }
    sprintf(p, "     ");
    p += 5;
    for (n = 0; n < byte_of_line; n++) {
	if (n >= lsize)
	    *p++ = ' ';
	else if (*(data + n) < 0x20 )
	    /*	else if (!isprint(*((unsigned char *)data + n)))*/
	    *p++ = '.';
	else
	    *p++ = *(data + n);
    }
    *p = '\0';
    fprintf(stderr,"%s\n", line);
}
static
    long 
    htoi(p)
register char *p;		/* hex mojiretsu e no pointer */
{
    register long n = 0;
    
    if (upper(p) == -1)
	return (-1);
    while (*p >= '0' && *p <= '9' || *p >= 'A' && *p <= 'F')
	n = n * 16 + (*p++ >= 'A' ? *(p - 1) - 7 : *(p - 1)) - '0';
    return (n);
}

static
    upper(p)
register char *p;		/* hex mojiretsu e no pointer */
{
    register char *pp;
    
    for (pp = p; *pp; ++pp) {
	*pp = 'a' <= *pp && 'z' >= *pp ? *pp + 'A' - 'a' : *pp;
	if (!isxdigit(*pp))
	    return (-1);
    }
}

static
    char   *
    itoa(i, a)
int     i;		/* mojiretsu ni henkan suru binary (8-32 bit)  */
register char *a;	/* decimal mojiretsu o kakunou area no address */
{
    register int c = 0;
    register int b = 0;
    int     s;
    register char d;
    
    i = (s = i < 0) ? (-i) : i;
    do {
	*(a + c++) = i % 10 + '0';
    } while ((i /= 10) > 0);
    *(a + c++) = s ? '-' : '\0';
    *(a + c++) = '\0';
    for (c = strlen(a) - 1; b < c; d = *(a + b), *(a + b++) = *(a + c), *(a + c--) = d);
    return (a);
}

