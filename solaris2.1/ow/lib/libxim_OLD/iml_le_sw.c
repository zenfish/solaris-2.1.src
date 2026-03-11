/* 
 *     @(#)iml_le_sw.c 1.9 91/06/18
 * This file contains Kanji code.
 *
 * imlogic language engine swich mechanithm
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


extern imlogic_session_t *imlogic_session ;

#define HOW_MANY_LES 2
#define JLE103

#ifdef JLE103
/*
 * Jle103 functions
 */
int jle103_open();
int jle103_close();
int jle103_reset();
int jle103_get_key();
int jle103_get_key_map();
int jle103_set_key();
int jle103_set_key_map();
int jle103_send_event();
int jle103_set_keyboard_state();
int jle103_conversion_on();
int jle103_send_results();
int jle103_send_commit();
#endif
#ifdef WNN403
/*
 * Wnn403 functions
 */
int wnn403_open();
int wnn403_close();
int wnn403_reset();
int wnn403_get_key();
int wnn403_get_key_map();
int wnn403_set_key();
int wnn403_set_key_map();
int wnn403_send_event();
int wnn403_set_keyboard_state();
int wnn403_conversion_on();
int wnn403_send_results();
int wnn403_send_commit();
#endif

typedef struct _iml_le_sw {
    int (*iml_open)();
    int (*iml_close)();
    int (*iml_reset)();
    int (*iml_get_key)();
    int (*iml_get_key_map)();
    int (*iml_set_key)();
    int (*iml_set_key_map)();
    int (*iml_send_event)();
    int (*iml_set_keyboard_state)();
    int (*iml_conversion_on)();
    int (*iml_send_results)();
    int (*iml_send_commit)();
} iml_le_sw_t ;

iml_le_sw_t *iml_le_sw ;

iml_configure(){
    imlogic_session=(imlogic_session_t *)calloc(
				1,sizeof(imlogic_session_t));
    imlogic_session->next = (void *)-1 ;
    iml_le_sw = (iml_le_sw_t *)calloc(HOW_MANY_LES, sizeof(iml_le_sw_t));
#ifdef JLE103
    jle103configure(iml_le_sw, 0);
#endif
#ifdef WNN403    
    wnn403configure(iml_le_sw, 1);
#endif
}
#ifdef JLE103
jle103configure(iml_le_sw, id)
iml_le_sw_t *iml_le_sw ;
int id ;
{
    iml_le_sw += id ;
    iml_le_sw->iml_open = jle103_open ;
    iml_le_sw->iml_close = jle103_close ;
    iml_le_sw->iml_reset = jle103_reset ;
    iml_le_sw->iml_get_key = jle103_get_key ;
    iml_le_sw->iml_get_key_map = jle103_get_key_map ;
    iml_le_sw->iml_set_key = jle103_set_key ;
    iml_le_sw->iml_set_key_map = jle103_set_key_map ;
    iml_le_sw->iml_send_event = jle103_send_event ;
    iml_le_sw->iml_set_keyboard_state = jle103_set_keyboard_state ;
    iml_le_sw->iml_conversion_on = jle103_conversion_on ;
    iml_le_sw->iml_send_results = jle103_send_results ;
    iml_le_sw->iml_send_commit = jle103_send_commit ;
}    
#endif
#ifdef WNN403
wnn403configure(iml_le_sw, id)
iml_le_sw_t *iml_le_sw ;
int id ;
{
    iml_le_sw += id ;
    iml_le_sw->iml_open = wnn403_open ;
    iml_le_sw->iml_close = wnn403_close ;
    iml_le_sw->iml_reset = wnn403_reset ;
    iml_le_sw->iml_get_key = wnn403_get_key ;
    iml_le_sw->iml_get_key_map = wnn403_get_key_map ;
    iml_le_sw->iml_set_key = wnn403_set_key ;
    iml_le_sw->iml_set_key_map = wnn403_set_key_map ;
    iml_le_sw->iml_send_event = wnn403_send_event ;
    iml_le_sw->iml_set_keyboard_state = wnn403_set_keyboard_state ;
    iml_le_sw->iml_conversion_on = wnn403_conversion_on ;
    iml_le_sw->iml_send_results = wnn403_send_results ;
    iml_le_sw->iml_send_commit = wnn403_send_commit ;
}    
#endif
iml_open(id, rv)
int id ;
iml_inst **rv;
{
   return((* iml_le_sw[id].iml_open)(id, rv));
}

iml_close(session, rv)
imlogic_session_t *session;
iml_inst **rv;
{
    return((* iml_le_sw[session->language_engine].iml_close)(session, rv));
}

iml_reset(session, rv)
imlogic_session_t *session;
iml_inst **rv;
{
    return((* iml_le_sw[session->language_engine].iml_reset)(session, rv));
}

iml_get_key(session, rv, p1)
imlogic_session_t *session;
iml_inst **rv;
void *p1;
{
    return((* iml_le_sw[session->language_engine].iml_get_key)(session, rv, p1));
}

iml_get_key_map(session, rv, p1, p2)
imlogic_session_t *session;
iml_inst **rv;
void *p1, *p2 ;
{
    return((* iml_le_sw[session->language_engine].iml_get_key_map)(session, rv, p1, p2));
}

iml_set_key(session, rv, p1, p2)
imlogic_session_t *session;
iml_inst **rv;
void *p1, *p2 ;
{
    return((* iml_le_sw[session->language_engine].iml_set_key)(session, rv, p1, p2));
}

iml_set_key_map(session, rv, p1, p2)
imlogic_session_t *session;
iml_inst **rv;
void *p1, *p2 ;
{
        (* iml_le_sw[session->language_engine].iml_set_key_map)(session, rv, p1, p2);
}

iml_send_event(session, rv, p1)
imlogic_session_t *session;
iml_inst **rv;
void *p1;
{
    return((* iml_le_sw[session->language_engine].iml_send_event)(session, rv, p1));
}

iml_set_keyboard_state(session, rv, p1, p2)
imlogic_session_t *session;
iml_inst **rv;
void *p1, *p2 ;
{
    return((* iml_le_sw[session->language_engine].iml_set_keyboard_state)(session, rv, p1));
}

iml_conversion_on(session,rv)
imlogic_session_t *session;
iml_inst **rv;
{
    return((* iml_le_sw[session->language_engine].iml_conversion_on)(session, rv));
}

iml_send_results(session,rv,p1)
imlogic_session_t *session;
iml_inst **rv;
void *p1;
{
    return((* iml_le_sw[session->language_engine].iml_send_results)(session, rv, p1));
}

iml_send_commit(session,rv,p1)
imlogic_session_t *session;
iml_inst **rv;
void *p1;
{
    return((* iml_le_sw[session->language_engine].iml_send_commit)(session, rv));
}

