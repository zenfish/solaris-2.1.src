/*
 * ttmon.c 
 * 
 * ToolTalk Message Monitor: monitors ToolTalk messages and 
 * displays configurable attributes on ttmon's textsw.  User
 * can define the incoming message patterns and displays.  User 
 * also has the ability to send messages to other applications.
 *
 */

#include <stdio.h>
#include <sys/param.h>
#include <sys/types.h>
#include <xview/xview.h>
#include <xview/panel.h>
#include <xview/textsw.h>
#include <xview/xv_xrect.h>
#include <desktop/tt_c.h>
#include "ttmon_ui.h"

/*
 * Instance XV_KEY_DATA key.  An instance is a set of related
 * user interface objects.  A pointer to an object's instance
 * is stored under this key in every object.  This must be a
 * global variable.  Note however, it is not used in this code.  It
 * is declared here only to satisfy the needs of DevGuide.
 */
Attr_attribute	INSTANCE;

void pattern_apply_proc();
void receive_tt_message();
void display_line();

ttmon_base_window_objects	*ttmon_base_window;
ttmon_pattern_props_objects	*ttmon_pattern_props;
ttmon_display_props_objects     *ttmon_display_props;
ttmon_message_props_objects     *ttmon_message_props;


Tt_pattern  pat;


void
main(argc, argv)
     int		argc;
     char		**argv;
{
	int ttfd;
	
	/*
	 * Initialize XView.
	 */
	xv_init(XV_INIT_ARGC_PTR_ARGV, &argc, argv, 0);
	
	/*
	 * Initialize user interface components.
	 */
	ttmon_base_window = ttmon_base_window_objects_initialize(NULL, NULL);
	ttmon_pattern_props = ttmon_pattern_props_objects_initialize(NULL, ttmon_base_window->base_window);
        ttmon_display_props = ttmon_display_props_objects_initialize(NULL, ttmon_base_window->base_window);
        ttmon_message_props = ttmon_message_props_objects_initialize(NULL, ttmon_base_window->base_window);
	
	/*
	 * Set a basic set of Display settings
	 */
	
	xv_set(ttmon_display_props->display_address_box,
	       PANEL_VALUE, TRUE, 0);
	xv_set(ttmon_display_props->display_class_box,
	       PANEL_VALUE, TRUE, 0);
	xv_set(ttmon_display_props->display_operation_box,
	       PANEL_VALUE, TRUE, 0);
	xv_set(ttmon_display_props->display_scope_box,
	       PANEL_VALUE, TRUE, 0);
	xv_set(ttmon_display_props->display_state_box,
	       PANEL_VALUE, TRUE, 0);

	xv_set(ttmon_base_window->textsw,
	       TEXTSW_BROWSING, TRUE,
	       TEXTSW_DISABLE_LOAD, TRUE,
	       TEXTSW_IGNORE_LIMIT, TEXTSW_INFINITY,
	       0);
	
	/*
	 * Initialize ToolTalk, using the initial default session,
	 * and obtain the file descriptor that will become active
	 * whenever ToolTalk has a message for this process.
	 */
	
	tt_open();
	
	/*
	 * Join the default session
	 */

	tt_session_join(tt_default_session());
	
	/*
	 * Arrange for xview to call receive_tt_message when the ToolTalk
	 * file descriptor becomes active.
	 */
	
	ttfd = tt_fd();
	notify_set_input_func(ttmon_base_window->base_window,
			      (Notify_func)receive_tt_message,
			      ttfd);
	
	/* 
	 * Create a minimal pattern by presetting defaults into
	 * the pattern property sheet and generating the pattern.
	 * 
	 * Pattern is not registered
	 * until the user presses the Start button.
         */
	
	xv_set(ttmon_pattern_props->scope_choice, PANEL_VALUE, 1, 0);
	xv_set(ttmon_pattern_props->session_box, PANEL_VALUE, 1, 0);
	xv_set(ttmon_pattern_props->session_field,
	       PANEL_VALUE, tt_default_session(), 0);
	pattern_apply_proc((Panel_item)0, (Event *)0);

	
	xv_set(ttmon_base_window->base_window,
	       FRAME_LEFT_FOOTER, "ToolTalk Monitor Off",0);
	
	/*
	 * Turn control over to XView.
	 */
	xv_main_loop(ttmon_base_window->base_window);
	tt_close();  /* allows TT to clean up  */
	exit(0);
}



/* Receive ToolTalk messages.  Every attribute selected 
 * in the Display Attributes Prop sheet gets displayed in the
 * TTMon's textsw.  Display Attribute selections are 
 * enabled/disabled at the moment the attribute box is checked.
 */
void
receive_tt_message()
{
	Tt_message msg;
	int mark;
	int tt_int;
	char *tt_msg;  
	char tt_msg_int[128];
	Tt_class tt_msg_class;
	Tt_address tt_msg_address;
	Tt_state tt_msg_state;
	Tt_mode tt_msg_arg_mode;
	Tt_scope tt_msg_scope;
	Tt_disposition tt_msg_disposition;
	Tt_pattern tt_msg_pattern;
	
	ttmon_display_props_objects	*tdp;
	
	tdp = ttmon_display_props;
	msg = tt_message_receive();
	
	/* 
	 * Just return if there really isn't a message.
	 */
	if (msg == NULL) return;
	
	mark = tt_mark();
	
	/*
	 *  ADDRESS
	 */
	if(xv_get(tdp->display_address_box, PANEL_VALUE)){
		tt_msg_address = tt_message_address(msg);
		if(tt_msg_address == TT_PROCEDURE)
			tt_msg = "TT_PROCEDURE";
		else if(tt_msg_address == TT_OBJECT)
			tt_msg = "TT_OBJECT";
		else if(tt_msg_address == TT_HANDLER)
			tt_msg = "TT_HANDLER";
		else if(tt_msg_address == TT_OTYPE)
			tt_msg = "TT_OTYPE";
		else
			tt_msg = "Null";
		display_line("ADDRESS:       ", tt_msg);
	}
	
	/*
	 *  CLASS
	 */
	if(xv_get(tdp->display_class_box, PANEL_VALUE)){
		tt_msg_class = tt_message_class(msg);
		if(tt_msg_class == TT_NOTICE) {
			tt_msg = "TT_NOTICE";
		} else if(tt_msg_class == TT_REQUEST) {
			tt_msg = "TT_REQUEST";
		} else {
			tt_msg = "Null";
		}
		display_line("CLASS:         ", tt_msg);
	}
	
	/*
	 *  DISPOSITION
	 */
	if(xv_get(tdp->display_disposition_box, PANEL_VALUE)){
		tt_msg_disposition = tt_message_disposition(msg);
		if(tt_msg_disposition == TT_QUEUE)
			tt_msg = "TT_QUEUE";
		else if(tt_msg_disposition == TT_START)
			tt_msg = "TT_START";
		else if(tt_msg_disposition == TT_QUEUE+TT_START)
			tt_msg = "TT_QUEUE+TT_START";
		else
			tt_msg = "Null";
		display_line("DISPOSITION:   ", tt_msg);
	}
	
	/*
	 *  FILE
	 */
	if(xv_get(tdp->display_file_box, PANEL_VALUE)){
		tt_msg = tt_message_file(msg);
		if(tt_msg == NULL) tt_msg = "Null";
		display_line("FILE:          ", tt_msg);
	}
	
	/*
	 *  GID 				
	 */
	if(xv_get(tdp->display_gid_box, PANEL_VALUE)){
		tt_int = tt_message_gid(msg);
		(void)sprintf(tt_msg_int,"%d",tt_int);
		tt_msg = tt_msg_int;
		display_line("GID:           ", tt_msg);
	}
	
	/*
	 *  HANDLER
	 */
	if(xv_get(tdp->display_handler_box, PANEL_VALUE)){
		tt_msg = tt_message_handler(msg);
		if(tt_msg == NULL) tt_msg = "Null";
		display_line("HANDLER:       ", tt_msg);
	}
	
	/*
	 *  HANDLER PTYPE
	 */
	if(xv_get(tdp->display_handler_ptype_box, PANEL_VALUE)){
		tt_msg = tt_message_handler_ptype(msg);
		if(tt_msg == NULL) tt_msg = "Null";
		display_line("HANDLER PTYPE: ", tt_msg);
	}
	
	/*
	 *  OBJECT
	 */
	if(xv_get(tdp->display_object_box, PANEL_VALUE)){
		tt_msg = tt_message_object(msg);
		if(tt_msg == NULL) tt_msg = "Null";
		display_line("OBJECT:        ", tt_msg);
	}
	
	/*
	 *  OPERATION
	 */
	if(xv_get(tdp->display_operation_box, PANEL_VALUE)){
		tt_msg = tt_message_op(msg);
		if(tt_msg == NULL) tt_msg = "Null";
		display_line("OPERATION:     ", tt_msg);
	}
	
	/*
	 *  OTYPE
	 */
	if(xv_get(tdp->display_otype_box, PANEL_VALUE)){
		tt_msg = tt_message_otype(msg);
		if(tt_msg == NULL) tt_msg = "Null";
		display_line("OTYPE:         ", tt_msg);
	}
	
	/*
	 *  SCOPE
	 */
	if(xv_get(tdp->display_scope_box, PANEL_VALUE)){
		tt_msg_scope = tt_message_scope(msg);
		if(tt_msg_scope == TT_SESSION)
			tt_msg = "TT_SESSION";
		else if(tt_msg_scope == TT_FILE)
			tt_msg = "TT_FILE";
		else if(tt_msg_scope == TT_BOTH)
			tt_msg = "TT_BOTH";
		else if(tt_msg_scope == TT_FILE_IN_SESSION)
			tt_msg = "TT_FILE_IN_SESSION";
		else
			tt_msg = "Null";
		display_line("SCOPE:         ", tt_msg);
	}
	
	/*
	 *  SENDER
	 */
	if(xv_get(tdp->display_sender_box, PANEL_VALUE)){
		tt_msg = tt_message_sender(msg);
		if(tt_msg == NULL) tt_msg = "Null";
		display_line("SENDER:        ", tt_msg);
	}
	
	/*
	 *  SENDER PTYPE
	 */
	if(xv_get(tdp->display_sender_ptype_box, PANEL_VALUE)){
		tt_msg = tt_message_sender_ptype(msg);
		if(tt_msg == NULL) tt_msg = "Null";
		display_line("SENDER PTYPE:  ", tt_msg);
	}
	
	/*
	 *  SESSION 	
	 */	
	if(xv_get(tdp->display_session_box, PANEL_VALUE)){
		tt_msg = tt_message_session(msg);
		display_line("SESSION:       ", tt_msg);
	}
	
	/*
	 *  STATE
	 */
	if(xv_get(tdp->display_state_box, PANEL_VALUE)){
		tt_msg_state = tt_message_state(msg);
		if(tt_msg_state == TT_CREATED)
			tt_msg = "TT_CREATED";
		else if(tt_msg_state == TT_SENT)
			tt_msg = "TT_SENT";
		else if(tt_msg_state == TT_HANDLED)
			tt_msg = "TT_HANDLED";
		else if(tt_msg_state == TT_FAILED)
			tt_msg = "TT_FAILED";
		else if(tt_msg_state == TT_QUEUED)
			tt_msg = "TT_QUEUED";
		else if(tt_msg_state == TT_STARTED)
			tt_msg = "TT_STARTED";
		else if(tt_msg_state == TT_REJECTED)
			tt_msg = "TT_REJECTED";
		else
			tt_msg = "Null";
		display_line("STATE:         ", tt_msg);
	}
	
	/*
	 *  STATUS 
	 */	
	if(xv_get(tdp->display_status_box, PANEL_VALUE)){
		tt_int = tt_message_status(msg);
		(void)sprintf(tt_msg_int,"%d",tt_int);
		tt_msg = tt_msg_int;
		display_line("STATUS:        ", tt_msg);
	}
	
	/*
	 *  STATUS STRING
	 */
	if(xv_get(tdp->display_status_string_box, PANEL_VALUE)){
		tt_msg = tt_message_status_string(msg);
		if(tt_msg == NULL) tt_msg = "Null";
		display_line("STATUS STRING: ", tt_msg);
	}
	
	/*
	 *  UID
	 */
	if(xv_get(tdp->display_uid_box, PANEL_VALUE)){
		tt_int = tt_message_uid(msg);
		(void)sprintf(tt_msg_int,"%d",tt_int);
		tt_msg = tt_msg_int;
		display_line("UID:           ", tt_msg);
	}
	
	display_line("               ","");
	tt_message_destroy(msg);
	tt_release(mark);
	return;
}




/*  
 *  PROPS_PROC()
 *
 *  Show the Pattern Attributes Props Sheet 
 */
void
props_proc(item, event)
     Panel_item      item;
     Event           *event;
{
	xv_set(ttmon_pattern_props->pattern_props, WIN_SHOW, TRUE, NULL);
}



/*
 *  PATTERN_APPLY_PROC()
 *
 *  Refines the pattern to the user specified attributes from 
 *  the Pattern Attributes Prop sheet.
 */
void
pattern_apply_proc(item, event)
     Panel_item      item;
     Event           *event;
{
	int pv;
	int mark;
	ttmon_pattern_props_objects	*tpp;

	mark = tt_mark();
	tpp = ttmon_pattern_props;
	
	
	/*
	 * Get rid of previous pattern if any.  Automatically unregisters
	 * pattern if it was registered.
	 */

	if (pat) {
		tt_pattern_destroy(pat);
	}

	/*	
	 *  Always start off by observing everything.  Then set
	 *  the attributes that the user has selected.
	 */
	pat = tt_pattern_create();
	tt_pattern_category_set(pat, TT_OBSERVE);
	
	/*  ADDRESS */
	
	if(xv_get(tpp->address_box, PANEL_VALUE)) {
		pv = xv_get(tpp->address_choice, PANEL_VALUE);
		if (pv == 0) tt_pattern_address_add(pat,TT_HANDLER);
		else if (pv == 1) tt_pattern_address_add(pat,TT_OBJECT);
		else if (pv == 2) tt_pattern_address_add(pat,TT_OTYPE);
		else if (pv == 3) tt_pattern_address_add(pat,TT_PROCEDURE);
	}
	
	/*  CLASS  */
	
	if(xv_get(tpp->class_box, PANEL_VALUE)) {
		pv = xv_get(tpp->class_choice, PANEL_VALUE);
		if (pv == 0)
			tt_pattern_class_add(pat,TT_NOTICE);
		else if(pv == 1)
			tt_pattern_class_add(pat,TT_REQUEST);
	}
	
	/*  DISPOSITION */
	
	if(xv_get(tpp->disposition_box, PANEL_VALUE)) {
		pv = xv_get(tpp->disposition_choice, PANEL_VALUE);
		if (pv == 0)
			tt_pattern_disposition_add(pat,TT_QUEUE);
		else if (pv == 1)
			tt_pattern_disposition_add(pat,TT_START);
		else if (pv == 2)
			tt_pattern_disposition_add(pat, TT_QUEUE+TT_START);
	}
	
	/*  FILE  */
	
	if(xv_get(tpp->file_box, PANEL_VALUE)) {
		tt_pattern_file_add(pat,
				    (char *)xv_get(tpp->file_field,
						   PANEL_VALUE));
	}
	
	/*  OBJECT  */
	
	if(xv_get(tpp->object_box, PANEL_VALUE)) {
		tt_pattern_object_add(pat,
				      (char *)xv_get(tpp->object_field,
						     PANEL_VALUE));
	}
	
	/*  OPERATION  */
	
	if(xv_get(tpp->operation_box, PANEL_VALUE)) {
		tt_pattern_op_add(pat,
				  (char *)xv_get(tpp->operation_field,
						 PANEL_VALUE));
	}
	
	/*  OTYPE  */
	
	if(xv_get(tpp->otype_box, PANEL_VALUE)) {
		tt_pattern_otype_add(pat,
				     (char *)xv_get(tpp->otype_field,
						    PANEL_VALUE));
	}
	
	/*  SCOPE: Every pattern needs a Scope. */
	
	pv = xv_get(tpp->scope_choice, PANEL_VALUE);
	if (pv == 0) tt_pattern_scope_add(pat,TT_FILE);
	else if (pv == 1) tt_pattern_scope_add(pat,TT_SESSION);
	else if (pv == 2) tt_pattern_scope_add(pat,TT_BOTH);
	else if (pv == 3) tt_pattern_scope_add(pat,TT_FILE_IN_SESSION);
	
	/*  SENDER  */
	
	if(xv_get(tpp->sender_box, PANEL_VALUE)) {
		tt_pattern_sender_add(pat,
				      (char *)xv_get(tpp->sender_field,
						     PANEL_VALUE));
	}
	
	/*  SENDER PTYPE  */
	
	if(xv_get(tpp->sender_ptype_box, PANEL_VALUE)) {
		tt_pattern_sender_ptype_add(pat,
					    (char *)
					    xv_get(tpp->sender_ptype_field,
						   PANEL_VALUE));
	}
	
	/*  SESSION  */
	
	if(xv_get(tpp->session_box, PANEL_VALUE)) {
		tt_pattern_session_add(pat,
			     	  (char *)xv_get(tpp->session_field,
						      PANEL_VALUE));
	}
		
	/*  STATE  */
	
	if(xv_get(tpp->state_box, PANEL_VALUE)) {
		pv = xv_get(tpp->state_choice, PANEL_VALUE);
		if (pv == 0) tt_pattern_state_add(pat,TT_CREATED);
		else if (pv == 1) tt_pattern_state_add(pat,TT_FAILED);
		else if (pv == 2) tt_pattern_state_add(pat,TT_HANDLED);
		else if (pv == 3) tt_pattern_state_add(pat,TT_REJECTED);
		else if (pv == 4) tt_pattern_state_add(pat,TT_SENT);
		else if (pv == 5) tt_pattern_state_add(pat,TT_STARTED);
		else if (pv == 6) tt_pattern_state_add(pat,TT_QUEUED);
	}
	
	tt_pattern_register(pat);
	tt_session_join(tt_default_session());
	tt_release(mark);
}



/*
 *  MESSAGE_SEND_PROC()
 *
 *  Allows the user to create and send a message by setting
 *  attributes in the Message Attributes Prop Sheet.
 *
 */
void
message_send_proc(item, event)
     Panel_item      item;
     Event           *event;
{
	
	Tt_message msg;
	int mark,tt_rc;
	int int_msg;
	int pv;
	char char_msg[128];
	
	ttmon_message_props_objects     *tmp;
	tmp = ttmon_message_props;
	
	msg = tt_pnotice_create(TT_SESSION, "test_message");
	
	
	/*  ADDRESS */
	
	pv = xv_get(tmp->message_address_choice, PANEL_VALUE);
	if(pv == 0)
		tt_message_address_set(msg,TT_HANDLER);
	else if(pv == 1)
		tt_message_address_set(msg,TT_OBJECT);
	else if(pv == 2)
		tt_message_address_set(msg,TT_OTYPE);
	else if(pv == 3)
		tt_message_address_set(msg,TT_PROCEDURE);
	
	/*  CLASS  */
	
	if(xv_get(tmp->message_class_choice, PANEL_VALUE) == 0)
		tt_message_class_set(msg,TT_NOTICE);
	else if(xv_get(tmp->message_class_choice, PANEL_VALUE) == 1)
		tt_message_class_set(msg,TT_REQUEST);
	
	/*  DISPOSITION */
	

	if(xv_get(tmp->message_disposition_box, PANEL_VALUE)) {
		pv = xv_get(tmp->message_disposition_choice, PANEL_VALUE);
		if(pv == 0)
			tt_message_disposition_set(msg,TT_QUEUE);
		else if(pv == 1)
			tt_message_disposition_set(msg,TT_START);
		else if(pv == 2)
			tt_message_disposition_set(msg,"TT_QUEUE+START");
	}
	
	/*  FILE  */
	
        if(xv_get(tmp->message_file_box, PANEL_VALUE)) {
		tt_message_file_set(msg,
				    (char *)xv_get(tmp->message_file_field,
						   PANEL_VALUE));
	}
	
	/*  HANDLER  */
	
        if(xv_get(tmp->message_handler_box, PANEL_VALUE)) {
		tt_message_handler_set(msg,
				       (char *)
				       xv_get(tmp->message_handler_field,
					      PANEL_VALUE));
	}		
	
	/*  HANDLER PTYPE  */
	
        if(xv_get(tmp->message_handler_ptype_box, PANEL_VALUE)) {
		tt_message_handler_ptype_set
		(msg,
		 (char *)xv_get(tmp->message_handler_ptype_field,
				PANEL_VALUE));
	}
	
	/*  OBJECT  */
	
        if(xv_get(tmp->message_object_box, PANEL_VALUE)) {
		tt_message_object_set(msg,
				      (char *)xv_get(tmp->message_object_field,
						     PANEL_VALUE));
	}	
	
	/*  OPERATION  */
	
        if(xv_get(tmp->message_operation_box, PANEL_VALUE)) {
		tt_message_op_set(msg,
				  (char *)xv_get(tmp->message_operation_field,
						 PANEL_VALUE));
	}
	
	/*  OTYPE  */
	
        if(xv_get(tmp->message_otype_box, PANEL_VALUE)) {
		tt_message_otype_set(msg,
				     (char *)xv_get(tmp->message_otype_field,
						    PANEL_VALUE));
	}
	
	/*  SCOPE: every message needs a scope. */
	
	pv = xv_get(tmp->message_scope_choice, PANEL_VALUE);
	if (pv == 0) tt_message_scope_set(msg,TT_FILE);
	else if (pv == 1) tt_message_scope_set(msg,TT_SESSION);
	else if (pv == 2) tt_message_scope_set(msg,TT_BOTH);
	else if (pv == 3) tt_message_scope_set(msg,TT_FILE_IN_SESSION);
	
	/*  SESSION  */
	
        if(xv_get(tmp->message_session_box, PANEL_VALUE)) {
		tt_message_session_set(msg,
				       (char *)
				       xv_get(tmp->message_session_field,
					      PANEL_VALUE));
	}
	
        tt_rc = tt_message_send(msg);
	if(tt_rc != TT_OK) {
		xv_set(ttmon_base_window->base_window,
		       FRAME_RIGHT_FOOTER,
		       tt_status_message(tt_message_status(msg)),
		       0);
		return;
	}
	
	/* 
	 * Since we don't expect a reply, we don't need the handle any longer. 
	 */
	tt_message_destroy(msg); 
	
	xv_set(ttmon_base_window->base_window,
	       FRAME_RIGHT_FOOTER, "Message Sent",
	       0);
}





/*
 *  START_STOP_PROC()
 *
 *  Toggle activity of TT Monitor using the Start/Stop button. 
 */ 
void 
start_stop_proc() 
{
	int mark;

	mark = tt_mark();

	if (0==strcmp("Start",
		      (char *)xv_get(ttmon_base_window->start_stop,
				     PANEL_LABEL_STRING))) {
		tt_pattern_register(pat);
		tt_session_join(tt_default_session());
		xv_set(ttmon_base_window->start_stop,
		       PANEL_LABEL_STRING, "Stop",0);
		xv_set(ttmon_base_window->base_window,
		       FRAME_LEFT_FOOTER, "ToolTalk Monitor On",0);
	} else {
		tt_pattern_unregister(pat);
		xv_set(ttmon_base_window->start_stop,
		       PANEL_LABEL_STRING, "Start",0);
		xv_set(ttmon_base_window->base_window,
		       FRAME_LEFT_FOOTER, "ToolTalk Monitor Off",0);
	}
	tt_release(mark);
}



/*
 *  DISPLAY_PROC()
 * 
 *  Show the Display Attributes Prop Sheet 
 */
void
display_proc(item, event)
     Panel_item      item;
     Event           *event;
{
	xv_set(ttmon_display_props->display_props, WIN_SHOW, TRUE, NULL);
}



/*
 *  MESSAGE_PROC()
 *
 *  Show the Message Attributes Prop Sheet 
 */
void
message_proc(item, event)
     Panel_item      item;
     Event           *event;
{
	xv_set(ttmon_message_props->message_props, WIN_SHOW, TRUE, NULL);
}

/*
 * add a attribute label and value line to the end of the textsw.
 */

void
display_line(lab, text)
     char *lab;
     char *text;
{
	textsw_insert(ttmon_base_window->textsw, lab, 15);
	textsw_insert(ttmon_base_window->textsw, text, strlen(text));
	textsw_insert(ttmon_base_window->textsw, "\n", 1);
}
