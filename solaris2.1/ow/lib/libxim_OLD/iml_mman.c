/* 
 *     @(#)iml_mman.c 1.8 91/07/12  
 * $@$3$N15:04:46!%$%k$O4A;z$r4^$_$^$9(J 
 * This file contains Kanji code.
 */
#include <stdio.h>
#include <euc.h>
#include <widec.h>
#include <locale.h>
#include <sys/types.h>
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
static void *slot_manager();
static void *choices_slot_manager();
extern struct cm_to_env *cm_put();
/*
 * IMLogic_session link terminal
 */
extern imlogic_session_t *imlogic_session ;

static char *
im_memalign(align, size)
int align ;
int size  ;
{
	caddr_t p ;
	
	p = (caddr_t)malloc(size + align);
	p = (caddr_t)((((long)p+align-1)/align)*align) ;
	return((char*)p) ;
}
	
	
/*
 * This function is invoked from alloc/release slot macro.
 * This function can be invoked after "create_session()" is called.
 */
void *
alloc_slot(session_id, size)
int session_id ;
int size ; 
{
    register imlogic_session_t *session ;
    session = get_iml_session(session_id);
    /* to avoid memory trash bug temporary */
    size = (((size + SLOTMINSIZE)/SLOTMINSIZE)*SLOTMINSIZE)  ;
    return(slot_manager(0, ALLOC_SLOT, session, size));
}
void *
alloc_choices_slot(session_id, size)
int session_id ;
int size ; 
{
    register imlogic_session_t *session ;
    session = get_iml_session(session_id);
    /* to avoid memory trash bug temporary */
    size = (((size + SLOTMINSIZE)/SLOTMINSIZE)*SLOTMINSIZE)  ;
    return(slot_manager(1, ALLOC_SLOT, session, size));
}
void *
release_choices_slot(session_id)
int session_id ;
{
    register imlogic_session_t *session ;
    session = get_iml_session(session_id);
    return(slot_manager(1, RELEASE_SLOT, session, 0));
}

void *
release_slot(session_id)
int session_id ;
{
    register imlogic_session_t *session ;
    session = get_iml_session(session_id);
    return(slot_manager(0, RELEASE_SLOT, session, 0));
}
/*
 * Faster interface
 */

void *
salloc_slot(session, size)
imlogic_session_t *session ;
int size ; 
{
    /* to avoid memory trash bug temporary */
    size = (((size + SLOTMINSIZE)/SLOTMINSIZE)*SLOTMINSIZE)  ;
    return(slot_manager(0, ALLOC_SLOT, session, size));
}
void *
salloc_choices_slot(session, size)
imlogic_session_t *session ;
int size ; 
{
    /* to avoid memory trash bug temporary */
    size = (((size + SLOTMINSIZE)/SLOTMINSIZE)*SLOTMINSIZE)  ;
    return(slot_manager(1, ALLOC_SLOT, session, size));
}
void *
srelease_choices_slot(session)
imlogic_session_t *session ;
{
    return(slot_manager(0, RELEASE_SLOT, session, 0));
}

void *
srelease_slot(session)
imlogic_session_t *session ;
{
    return(slot_manager(0, RELEASE_SLOT, session, 0));
}

Iml_inst_slot_t *free_slot_q1 ; /* general */
Iml_inst_slot_t *free_slot_q2 ; /* lookup */

static void *
slot_manager(luc, action, session, size)
int luc ;
slot_op_t action ;
register imlogic_session_t *session ;
int size ; /* available only in ALLOC_SLOT */
{
    Iml_inst_slot_t *free_slot ;
    Iml_inst_slot_t *new, *p ;
    register Iml_inst_slot_t *next_slot ;
    int link_depth = 0;

    if(luc){
	next_slot = session->choices_slot_terminal ;
	free_slot = free_slot_q2 ;
    } else {
	next_slot = session->slot_terminal ;    
	free_slot = free_slot_q1 ;
    }
    switch(action){
      case ALLOC_SLOT:
	if(free_slot){
	    p = new = free_slot ;
	    while(new && new->size < size ){
		iml_slot_trace("search", session, new, new->ptr,
			       new->size, link_depth);
		p = new ;
		new = new->next ;
		link_depth++ ;
	    }
	    if (!new) {
		goto allocate_new ;
	    } else if (p != new ) {
		p->next = new->next ;
	    } else /* p == new means got top of free_slot */ {
		if (free_slot->next) {
		    free_slot = free_slot->next ;
		} else {
		    free_slot = 0 ;
		}
	    }
	    new->next = NULL ;
	} else {
allocate_new:
	    link_depth = -1 ;
	    new = (Iml_inst_slot_t *)im_memalign( sizeof(Iml_inst_slot_t *),sizeof(Iml_inst_slot_t));
	    new->size = size ;
	    new->ptr = im_memalign(max(sizeof(int),sizeof(wchar_t)), size);
	    new->next = 0 ;
	}
    	new->busy = BUSY ;
	if(next_slot) {
	    while(next_slot->next){
		next_slot = next_slot->next ;
	    }
	    next_slot->next = new ;
	} else {
	    if(luc){
		next_slot = session->choices_slot_terminal = new ;
	    } else {
		next_slot = session->slot_terminal = new ;
	    }
	}
#ifdef SVR4
	memset(new->ptr, 0, new->size); 
#else
	bzero(new->ptr, new->size); 
#endif /* SVR4 */
	iml_slot_trace("alloc", session, new, new->ptr, new->size, link_depth);
	if(luc){
	    free_slot_q2 = free_slot ;
	} else {
	    free_slot_q1 = free_slot ;
	}
	return((void *)new->ptr) ;
	break ;

      case RELEASE_SLOT:
	if(free_slot){ 
	    p = free_slot ;
	    while(p && p->next){
		p = p->next ;
	    }
	    p->next = next_slot ;
	} else {
	    p=free_slot = next_slot ;
	}
	if(luc){
	    session->choices_slot_terminal = NULL ;
	} else {
	    session->slot_terminal = NULL ;
	}
	while(p && p->next){
	    p = p->next ;
	    p->busy = FREE ;
	    iml_slot_trace("release", session, p, p->ptr,
			   p->size, link_depth);
	    link_depth ++ ;
	}
	break ;
    }
    if(luc){
	free_slot_q2 = free_slot ;
    } else {
	free_slot_q1 = free_slot ;
    }
    return((void *)0);
}
