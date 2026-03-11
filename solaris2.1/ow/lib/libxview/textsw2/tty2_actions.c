#ifndef lint
#ifdef sccs
static char     sccsid[] = "@(#)tty2_actions.c 1.10 92/02/24";
#endif
#endif

/*
 * (c) Copyright 1991 Sun Microsystems, Inc. Sun design patents pending in
 * the U.S. and foreign countries. See LEGAL NOTICE file for terms of the
 * license.
 */

/*
 * tty2_action.c	-- this reads the input stream and converts it into
 * higher-level actions for the textsw to interpret.
 * 
 */

/*
 * The following set of functions are those that are defined in the termcap
 * entry for the types of terminals that we handle. the two types are defined
 * as `sun' and `sun-cmd'. the termcap entry for the two are as follows:
 * 
 * Mu|sun|Sun Microsystems Workstation console:\
 * :am:bs:km:mi:ms:pt:li#34:co#80:cl=^L:cm=\E[%i%d;%dH:\ :ce=\E[K:cd=\E[J:\
 * :so=\E[7m:se=\E[m:us=\E[4m:ue=\E[m:rs=\E[s:\ :md=\E[1m:mr=\E[7m:me=\E[m:\
 * :al=\E[L:dl=\E[M:im=:ei=:ic=\E[@:dc=\E[P:\
 * :AL=\E[%dL:DL=\E[%dM:IC=\E[%d@:DC=\E[%dP:\
 * :up=\E[A:nd=\E[C:ku=\E[A:kd=\E[B:kr=\E[C:kl=\E[D:\
 * :k1=\E[224z:k2=\E[225z:k3=\E[226z:k4=\E[227z:k5=\E[228z:\
 * :k6=\E[229z:k7=\E[230z:k8=\E[231z:k9=\E[232z:
 * 
 * M+|sun-cmd|Sun Microsystems Workstation console with scrollable history:\
 * :te=\E[>4h:ti=\E[>4l:tc=sun:
 * 
 * The various operations that are defined in the termcap are documented as:
 * 
 * auto_right_margin	am	am	Terminal has automatic margins
 * has_meta_key		km	km      Has a meta key (shift, sets parity bit)
 * move_insert_mode	mir	mi      Safe to move while in insert mode
 * move_standout_mode	msgr	ms      Safe to move in standout modes
 * lines		lines	li      Number of lines on screen or page
 * columns		cols	co	Number of columns in a line
 * clear_screen		clear	cl	Clear screen and home cursor (*)
 * cursor_address	cup	cm	Cursor motion to row #1 col #2 (G)
 * clr_eol		el	ce	Clear to end of line
 * clr_eos		ed	cd	Clear to end of display (*)
 * enter_standout_mode	smso	so	Begin standout mode
 * exit_standout_mode	rmso	se      End standout mode
 * enter_underline_mode	smul	us      Start underscore mode
 * exit_underline_mode  rmul	ue      End underscore mode
 * enter_bold_mode	bold	md      Turn on bold (extra bright) mode
 * enter_reverse_mode	rev	mr      Turn on reverse video mode
 * exit_attribute_mode	sgr0	me      Turn off all attributes
 * insert_line		il1	al      Add new blank line (*)
 * delete_line		dl1	dl      Delete line (*)
 * parm_delete_line	dl	DL      Delete #1 lines (G*)
 * enter_insert_mode	smir	im      Insert mode (enter);
 * exit_insert_mode	rmir	ei      End insert mode;
 * insert_character	ich1	ic      Insert character
 * delete_character	dch1	dc      Delete character (*)
 * parm_insert_line	il	AL      Add #1 new blank lines (G*)
 * parm_ich		ich	IC      Insert #1 blank chars (G*)
 * parm_dch		dch	DC      Delete #1 chars (G*)
 * cursor_up		cuu1	up      Upline (cursor up)
 * parm_up_cursor	cuu	UP      Move cursor up #1 lines. (G*)
 * up_half_line		hu	hu      Half-line up (reverse 1/2 line-feed)
 * cursor_right		cuf1	nd      Non-destructive space (cursor right)
 * key_up		kcuu1	ku      KEY_UP sent by terminal up-arrow
 * key_down		kcud1	kd	KEY_DOWN Sent by terminal down-arrow
 * key_right		kcuf1	kr	KEY_RIGHT Sent by terminal right-arrow
 * key_left		kcub1	kl      KEY_LEFT Sent by terminal left-arrow
 * key_f1		kf1	k1      KEY_F(1) Sent by function key f1
 * key_f2		kf2	k2      KEY_F(2) Sent by function key f2
 * key_f3		kf3	k3      KEY_F(3) Sent by function key f3
 * key_f4		kf4	k4      KEY_F(4) Sent by function key f4
 * key_f5		kf5	k5      KEY_F(5) Sent by function key f5
 * key_f6		kf6	k6      KEY_F(6) Sent by function key f6
 * key_f7		kf7	k7      KEY_F(7) Sent by function key f7
 * key_f8		kf8	k8      KEY_F(8) Sent by function key f8
 * key_f9		kf9	k9	KEY_F(9) Sent by function key f9
 * exit_ca_mode		rmcup	te      String to end programs that use cup
 * enter_ca_mode	smcup	ti      String to begin programs that use cup
 * 
 * 
 * The strategy that is used with the termcap entries is to encode the
 * action of the keys or escape codes into subactions of a major
 * TEXT_ACTION_TTY_COMMAND action. once this is passed on to the display
 * engine the function that is defined for the subaction is dispatched
 * internal to the engine.
 * 
 * The following code is used to decode the stream of information that comes
 * from the pty and turn it into information sets that consist of the major
 * command action of TEXT_ACTION_TTY_COMMAND with the appropriate subclass of
 * the defined action and any additional information the needs to be passed on
 * to the package that will be managing the subaction defined.
 */




#include <xview_private/txt2_impl.h>
#include <xview_private/tty2_actions.h>

extern short    txt_pty_debug;	/* outputs the pty/tty stream	 */

/* these are used by the decode/read routines global to this file */
static Ttysw   *gttysw;
static int      paction;
static Tty_subaction psaction;
static char     cchar;
static char     ptext[PTEXT_LEN];
static int      pval1;
static int      pval2;

static short    done;
static int      status;

static void     debug_print_cchar();
static void     decode_add_render_mode();
static void     decode_escape();
static void     decode_function_key();
static void     decode_misc();
static void     decode_normal();
static void     decode_numeric();
static void	decode_t_sequence();
static int      get_number();
static void     real_get_next_character();


/*
 * since we want the getting of a character to be as painless as possible,
 * mask the routine to get a character in a macro.
 */
#define	get_next_character()	\
	           {if( !gttysw->cur_read_char ||  \
		        !(cchar = *gttysw->cur_read_char++) ) \
			    real_get_next_character(); \
			    if( status == TTY_SUCCESS && \
			        txt_pty_debug ) debug_print_cchar();}

#define	unget_last_character()	\
	           {gttysw->cur_read_char--;}

#define MAX_ESCAPE_TEXT_SIZE 128


/*
 * this is the master routine that reads the byte stream coming from the pty
 * read buffer mechanism and interprets the data and escape sequences. it
 * converts the myriad of sequences to higher-level actions and provides the
 * value information needed for each sequence. all the information that is
 * read is both returned to the user and tucked into the body of the ttysw
 * object.
 * 
 * Note that this file is one place where there are expected side effects from
 * the use and global setting of variables that are defined above and are set
 * internal to any of the routines that are within this module.
 */
Pkg_private int
tty2_read_action(ttysw)
    Ttysw          *ttysw;
{
    /* reset all the globals that we may change */
    gttysw = ttysw;
    paction = TEXT_ACTION_NULL;
    psaction = none;
    pval1 = 0;
    pval2 = 0;
    done = FALSE;
    status = TTY_SUCCESS;

    XV_BZERO(ptext, sizeof(ptext));

    /* loop until something of interest is read, or nothing available */
    do {
	get_next_character();

	/* if we have one determine what we need to do */
	if (status == TTY_SUCCESS) {

	    /* see if we are normal or composing something */
	    switch (gttysw->pty_state) {
	      case normal:
		decode_normal();
		break;
	      case escape:
		decode_escape();
		break;
	    }

	    /* if the subaction is set then we are done */
	    if (psaction != none) {
		paction = TEXT_ACTION_TTY_COMMAND;
		done = TRUE;
	    }
	}
    }
    while (done == FALSE && status == TTY_SUCCESS);

    /* return the values in the body of the object also */
    if (status == TTY_SUCCESS) {
	ttysw->action = paction;
	ttysw->subaction = (int) psaction;
	ttysw->action_data[0] = pval1;
	ttysw->action_data[1] = pval2;

	strcpy(ttysw->action_text, ptext);
    }
    return status;
}


static void
real_get_next_character()
{
    /* get the next buffer pointer of character stream */
    status = tty2_read_buffer_ptr(gttysw);

    /* if we got something, get next character */
    if (status == TTY_SUCCESS) {

	get_next_character();

	/* if the next character is still null, fail */
	if (cchar == '\0')
	    status = TTY_FAILURE;
    }
}



static void
debug_print_cchar()
{
    if (isprint(cchar))
	printf("%c", cchar);
    else if (cchar == 0xd)
	printf("\n");
    else
	printf("#%x#", cchar);

    fflush(stdout);
}


static void
decode_normal()
{
    int             index = 0;

    /* is it a normal printing character? */
    if (TNormal(cchar)) {

	/* yes, get as many as we can */
	psaction = char_to_insert;

	/* copy over characters while they are normal, return last */
	do {
	    ptext[index++] = cchar;

	    get_next_character();
	}
	while (status == TTY_SUCCESS &&
	       TNormal(cchar) &&/* this is all handled */
	       index < (PTEXT_LEN - 1));

	/* the last character needs to be stuffed back for next time */
	if (status == TTY_SUCCESS) {
	    unget_last_character();
	} else
	    status = TTY_SUCCESS;
    } else {
	switch (cchar) {
	  case TBell:
	    psaction = ring_bell;
	    break;
	  case TFormfeed:
	    psaction = form_feed;
	    break;
	  case TEscape:
	    gttysw->pty_state = escape;
	    break;
	  case TBackSpace:
	    psaction = key_left;
	    break;
	  default:
	    /* printf("unprocessed key (%d)\n", cchar ); */
	    break;
	}
    }
}


/*
 * this determines what the escape sequence is,  by decoding a  char at a
 * time note  that there will be   problems  if there  is  not a complete
 * sequence that has come from the pty yet. The underlying  routines will
 * handle any buffering that needs to be done to get  the characters that we
 * expect.
 * 
 */

static void
decode_escape()
{
    char	    bracket_char;

    /* the next character should be `[' or ']' for legal escape sequence */
    if (cchar == '[' || cchar == ']') {
	bracket_char = cchar;
	get_next_character();	/* store next character in 'cchar' */
    } else {
	/* put it back for next time */
	unget_last_character();
	gttysw->pty_state = normal;
    }

    /* the escape code has already been loaded, and we are at the next char */

    while (gttysw->pty_state == escape) {

	/* decode as needed, including sub-routines that handle specials */
	if (bracket_char == '[') {
	    switch (cchar) {
	      case 'A':		/* up & ku */
		psaction = key_up;
		break;
	      case 'B':		/* kd */
		psaction = key_down;
		break;
	      case 'C':		/* nd & kr */
		psaction = key_right;
		break;
	      case 'D':		/* kl */
		psaction = key_left;
		break;
	      case 'H':		/* ho */
		psaction = key_home;
		break;
	      case 'J':		/* cd */
		psaction = clr_eos;
		break;
	      case 'K':		/* ce */
		psaction = clr_eol;
		break;
	      case 'L':		/* al */
		psaction = insert_line;
		break;
	      case 'M':		/* dl */
		psaction = delete_line;
		break;
	      case 'P':		/* dc */
		psaction = delete_character;
		break;
	      case '@':		/* ic */
		psaction = insert_character;
		break;
	      case '>':		/* te | ti */
		decode_t_sequence();
		break;
	      case 'm':		/* se & ue & me */
		psaction = exit_attr_mode;
		break;
	      case 's':		/* rs */
		psaction = reset_all;
		break;
	      default:
		if (isdigit(cchar))
		    decode_numeric();
		else
		    decode_misc();
		break;
	    }
	} else {
	    /* bracket character is ']' */
	    char	cmd_char;/* command character after bracket character */
	    char	escape_text[MAX_ESCAPE_TEXT_SIZE];
	    Frame	frame;
	    int		i = 0;

	    cmd_char = cchar;
	    get_next_character(); /* store next char in 'cchar' */
	    while (cchar != '\033') {
		if (i < MAX_ESCAPE_TEXT_SIZE)
		    escape_text[i++] = cchar;
		get_next_character(); /* store next char in 'cchar' */
	    };
	    get_next_character(); /* throw away the '\' */
	    escape_text[i] = 0;
	    frame = xv_get(TEXTSW_PUBLIC(gttysw->parent_textsw), WIN_FRAME);
	    switch (cmd_char) {
	      case 'l':
		/* Set the frame's label to <escape_text> */
		xv_set(frame, FRAME_LABEL, escape_text, 0);
		break;
	      case 'I':
		/* Set icon to the icon contained in <escape_text> */
		break;
	      case 'L':
		/* Set the icon's label to <escape_text> */
		break;
	    }
	}

	gttysw->pty_state = normal;
    }
}


/*
 * enter and exit ca mode flags
 */
static void
decode_t_sequence()
{
    /* this should be `4' followed by `l' or `h' */
    get_next_character();

    /* ignore if there is something unknown */
    if (cchar == '4') {

	get_next_character();

	switch (cchar) {
	  case 'l':		/* ti */
	    psaction = enter_ca_mode;
	    break;
	  case 'h':		/* te */
	    psaction = exit_ca_mode;
	    break;
	}
    }
}


/*
 * there is a numeric argument followed by a char identifier
 */
static void
decode_numeric()
{
    /* load the number that we have up to the first character */
    pval1 = get_number();

    /* see if there is a secondary number available */
    if (cchar == ';') {
	get_next_character();
	pval2 = get_number();
    }
    /* see what the function that started it all consists */
    switch (cchar) {
      case 'H':		/* cm */
	psaction = key_address;
	break;
      case 'L':		/* AL */
	psaction = parm_insert_line;
	break;
      case 'M':		/* DL */
	psaction = parm_delete_line;
	break;
      case '@':		/* IC */
	psaction = parm_ich;
	break;
      case 'P':		/* DC */
	psaction = parm_dch;
	break;
      case 'm':		/* render mode */
	decode_add_render_mode();
	break;
      case 'z':		/* function key */
	decode_function_key();
	break;
    }
}

/*
 * anything that escapes should end up here
 */
static void
decode_misc()
{
    printf("?char %d ", cchar);
}

/*
 * this is used when the user changes the mode for rendering (I believe that
 * there is a meta mode setter, but not currently handled)
 * 
 */

static void
decode_add_render_mode()
{
    /* determine which mode depending on the numeric value specified */
    if (pval1 == 1)
	psaction = enter_bold_mode;	/* md */
    else if (pval1 == 4)
	psaction = enter_underline_mode;	/* us */
    else if (pval1 == 7)
	psaction = enter_reverse_mode;	/* mr & so */

    /* reset it */
    pval1 = 0;
}

/*
 * this determines which function key the user has struck. they are all
 * incremental in nature starting at TFirstFunc, so we have an array.
 */
static void
decode_function_key()
{
    static Tty_subaction fkeys[] =
    {key_f1, key_f2, key_f3, key_f4, key_f5, key_f6, key_f7, key_f8, key_f9};

    /* ignore number that are out of range */
    if (pval1 >= TFirstFunc && pval1 <= TLastFunc)
	psaction = fkeys[pval1 - TFirstFunc];

    /* reset it */
    pval1 = 0;
}


/*
 * return the value of the number in the input stream to the caller
 */
static int
get_number()
{
    int             count = 0;

    while (status == TTY_SUCCESS && isdigit(cchar)) {

	count = count * 10 + (int) (cchar - '0');

	get_next_character();
    }

    return count;
}
