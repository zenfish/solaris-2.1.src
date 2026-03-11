/* 
 *     @(#)imlogic_slot_manage.c 1.15 91/07/12  
 * $@$3$N15:05:22!%$%k$O4A;z$r4^$_$^$9(J 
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
#include "imlogic_protocol.h"
#include "imlogic_private.h"

extern struct cm_to_env *cm_put();
/*
 * IMLogic_session link terminal
 */
extern IMLogic_session_t *IMLogic_session ;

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
slot_manager(action, session_id, size)
slot_op_t action ;
int session_id ;
int size ; /* available only in ALLOC_SLOT */
{
    static Iml_inst_slot_t *free_slot ;
    Iml_inst_slot_t *new, *p ;
    register IMLogic_session_t *session ;
    register Iml_inst_slot_t *next_slot ;
    int link_depth = 0;

    session = get_iml_session(session_id);
    next_slot = session->slot_terminal ;

    switch(action){
      case ALLOC_SLOT:
	/* to avoid memory trash bug temporary */
	size = (((size + SLOTMINSIZE)/SLOTMINSIZE)*SLOTMINSIZE)  ;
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
	    session->slot_terminal = new ;
	}
#ifdef SVR4
	memset(new->ptr, 0, new->size); 
#else
	bzero(new->ptr, new->size); 
#endif /* SVR4 */
	iml_slot_trace("alloc", session, new, new->ptr, new->size, link_depth);
	return((void *)new->ptr) ;
	break ;

      case RELEASE_SLOT:
	if(free_slot){ 
	    p = free_slot ;
	    while(p->next){
		p = p->next ;
	    }
	    p->next = next_slot ;
	} else {
	    p=free_slot = next_slot ;
	}
	session->slot_terminal = 0 ;

	while(p->next){
	    p = p->next ;
	    p->busy = FREE ;
	    iml_slot_trace("release", session, p, p->ptr,
			   p->size, link_depth);
	    link_depth ++ ;
	}
	break ;
    }
}
void * 
choices_slot_manager(action, session_id, size)
slot_op_t action ;
int session_id ;
int size ;
{
    static Iml_inst_slot_t *free_slot ;
    Iml_inst_slot_t *new, *p ;
    register IMLogic_session_t *session ;
    register Iml_inst_slot_t *next_slot ;
    int link_depth = 0;

    session = get_iml_session(session_id);
    next_slot = session->choices_slot_terminal ;

    switch(action){
      case ALLOC_SLOT:
	size = (((size + BUFSIZE)/BUFSIZE)*BUFSIZE) *4  ;
	/* to avoid memory trash bug temporary */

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
	    session->choices_slot_terminal = new ;
	}
#ifdef SVR4
	memset(new->ptr, 0, new->size);
#else
	bzero(new->ptr, new->size);
#endif /* SVR4 */
	iml_slot_trace("alloc", session, new, new->ptr, new->size, link_depth);
	return((void*)new->ptr) ;
	break ;

      case RELEASE_SLOT:
	if(free_slot){ 
	    p = free_slot ;
	    while(p->next){
		p = p->next ;
	    }
	    p->next = next_slot ;
	} else {
	    p=free_slot = next_slot ;
	}
	session->choices_slot_terminal = 0 ;

	while(p->next){
	    p = p->next ;
	    p->busy = FREE ;
	    iml_slot_trace("release", session, p, p->ptr,
			   p->size, link_depth);
	    link_depth ++ ;
	}
	break ;
    }
}
#ifdef notdef
Iml_inst_slot_t * 
choices_slot_manager(action, session_id, size)
slot_op_t action ;
int session_id ;
int size ;
{
    static Iml_inst_slot_t *free_slot ;
    Iml_inst_slot_t *new, *p ;
    register IMLogic_session_t *session ;
    register Iml_inst_slot_t *next_slot ;

    session = get_iml_session(session_id);
    next_slot = session->choices_slot_terminal ;

    switch(action){
      case ALLOC_SLOT:
	if(free_slot){
	    p = new = free_slot ;
	    while(new && new->size < size ){
		p = new ;
		new = new->next ;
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
	    new->busy = NULL ;
	} else {
allocate_new:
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
	    session->choices_slot_terminal = new ;
	}
#ifdef SVR4
	memset(new->ptr, 0, new->size);
#else
	bzero(new->ptr, new->size);
#endif /* SVR4 */ 
	return((void *)new->ptr) ;
	break ;

      case RELEASE_SLOT:
	if(free_slot){
	    p = free_slot ;
	    while(p->next){
		p = p->next ;
	    }
	    p->next = next_slot ;
	} else {
	    p=free_slot = next_slot ;
	}
	session->choices_slot_terminal = 0 ;
	p->busy = FREE ;
	while(p->next){
	    p = p->next ;
	    p->busy = FREE ;
	}
	break ;
    }
}

/*
 * 
 */ 
#endif
