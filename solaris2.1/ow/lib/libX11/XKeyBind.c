#include "copyright.h"
/* $XConsortium: XKeyBind.c,v 11.66 91/05/04 13:51:17 rws Exp $ */
/* Copyright 1985, 1987, Massachusetts Institute of Technology */

/* Beware, here be monsters (still under construction... - JG */

#define NEED_EVENTS
#include <X11/Xlibint.h>
#include <X11/Xutil.h>
#include <X11/Xresource.h>
#define XK_MISCELLANY
#define XK_LATIN1
#define XK_LATIN2
#define XK_LATIN3
#define XK_LATIN4
#include <X11/keysymdef.h>
#include <stdio.h>

/* Sun: compose sequence support (state = chars_matched in XComposeStatus) */
#include <X11/Suncompose.h>
#include <X11/Sunkeysym.h>
#define REJECTED        -1
#define START           0
#define ACCEPTED1       1
#define ACCEPTED2       2
#define ACCEPTED3       3

/* OWv2 compatibility */
static int kb_V2_compat;
#define	XK_Dead_Grave	0x1000FF00
#define	XK_Dead_Circum	0x1000FF01
#define	XK_Dead_Tilde	0x1000FF02
#define XK_Dead_Diaeresis      168
#define XK_Dead_Acute	       180
#define XK_Dead_Cedilla	       184


#define AllMods (ShiftMask|LockMask|ControlMask| \
		 Mod1Mask|Mod2Mask|Mod3Mask|Mod4Mask|Mod5Mask)

static ComputeMaskFromKeytrans();
static int Initialize();
static void XConvertCase();
static int DoCompose();
static int HandleComposeSequence();

struct XKeytrans {
	struct XKeytrans *next;/* next on list */
	char *string;		/* string to return when the time comes */
	int len;		/* length of string (since NULL is legit)*/
	KeySym key;		/* keysym rebound */
	unsigned int state;	/* modifier state */
	KeySym *modifiers;	/* modifier keysyms you want */
	int mlen;		/* length of modifier list */
};

static KeySym
KeyCodetoKeySym(dpy, keycode, col)
    register Display *dpy;
    KeyCode keycode;
    int col;
{
    register int per = dpy->keysyms_per_keycode;
    register KeySym *syms;
    KeySym lsym, usym;

    if ((col < 0) || ((col >= per) && (col > 3)) ||
        (keycode < (KeyCode) dpy->min_keycode) || 
        (keycode > (KeyCode) dpy->max_keycode))
      return NoSymbol;

    syms = &dpy->keysyms[(keycode - dpy->min_keycode) * per];
    if (col < 4) {
	if (col > 1) {
	    while ((per > 2) && (syms[per - 1] == NoSymbol))
		per--;
	    if (per < 3)
		col -= 2;
	}
	if ((per <= (col|1)) || (syms[col|1] == NoSymbol)) {
	    XConvertCase(dpy, syms[col&~1], &lsym, &usym);
	    if (!(col & 1))
		return lsym;
	    else if (usym == lsym)
		return NoSymbol;
	    else
		return usym;
	}
    }
    return syms[col];
}

#if NeedFunctionPrototypes
KeySym
XKeycodeToKeysym(Display *dpy,
#if NeedWidePrototypes
		 unsigned int kc,
#else
		 KeyCode kc,
#endif
		 int col)
#else
KeySym
XKeycodeToKeysym(dpy, kc, col)
    Display *dpy;
    KeyCode kc;
    int col;
#endif
{
    if ((! dpy->keysyms) && (! Initialize(dpy)))
	return NoSymbol;
    return KeyCodetoKeySym(dpy, kc, col);
}

KeyCode
XKeysymToKeycode(dpy, ks)
    Display *dpy;
    KeySym ks;
{
    register int i, j;

    if ((! dpy->keysyms) && (! Initialize(dpy)))
	return (KeyCode) 0;
    for (j = 0; j < dpy->keysyms_per_keycode; j++) {
    for (i = dpy->min_keycode; i <= dpy->max_keycode; i++) {
	    if (KeyCodetoKeySym(dpy, (KeyCode) i, j) == ks)
		return i;
	}
    }
    return 0;
}

KeySym
XLookupKeysym(event, col)
    register XKeyEvent *event;
    int col;
{
    if ((! event->display->keysyms) && (! Initialize(event->display)))
	return NoSymbol;
    return KeyCodetoKeySym(event->display, event->keycode, col);
}

static int
InitModMap(dpy)
    Display *dpy;
{
    register XModifierKeymap *map;
    register int i, j, n;
    KeySym sym;
    register struct XKeytrans *p;

    if (! (dpy->modifiermap = map = XGetModifierMapping(dpy)))
	return 0;
    if ((! dpy->keysyms) && (! Initialize(dpy)))
	return 0;

    LockDisplay(dpy);
    /* If any Lock key contains Caps_Lock, then interpret as Caps_Lock,
     * else if any contains Shift_Lock, then interpret as Shift_Lock,
     * else ignore Lock altogether.
     */
    dpy->lock_meaning = NoSymbol;
    /* Lock modifiers are in the second row of the matrix */
    n = 2 * map->max_keypermod;
    for (i = map->max_keypermod; i < n; i++) {
	for (j = 0; j < dpy->keysyms_per_keycode; j++) {
	    sym = KeyCodetoKeySym(dpy, map->modifiermap[i], j);
	    if (sym == XK_Caps_Lock) {
		dpy->lock_meaning = XK_Caps_Lock;
		break;
	    } else if (sym == XK_Shift_Lock) {
		dpy->lock_meaning = XK_Shift_Lock;
	    }
	}
    }
    /* Now find any Mod<n> modifier acting as the Group modifier */
    dpy->mode_switch = 0;
    n *= 4;
    for (i = 3*map->max_keypermod; i < n; i++) {
	for (j = 0; j < dpy->keysyms_per_keycode; j++) {
	    sym = KeyCodetoKeySym(dpy, map->modifiermap[i], j);
	    if (sym == XK_Mode_switch)
		dpy->mode_switch |= 1 << (i / map->max_keypermod);
	}
    }
    for (p = dpy->key_bindings; p; p = p->next)
	ComputeMaskFromKeytrans(dpy, p);
    UnlockDisplay(dpy);

    return 1;
}

XRefreshKeyboardMapping(event)
    register XMappingEvent *event;
{

    if(event->request == MappingKeyboard) {
	/* XXX should really only refresh what is necessary
	 * for now, make initialize test fail
	 */
	LockDisplay(event->display);
	if (event->display->keysyms) {
	     Xfree ((char *)event->display->keysyms);
	     event->display->keysyms = NULL;
	}
	UnlockDisplay(event->display);
    }
    if(event->request == MappingModifier) {
	LockDisplay(event->display);
	if (event->display->modifiermap) {
	    XFreeModifiermap(event->display->modifiermap);
	    event->display->modifiermap = NULL;
	}
	UnlockDisplay(event->display);
	/* go ahead and get it now, since initialize test may not fail */
	(void) InitModMap(event->display);
    }
}

static int
Initialize(dpy)
    Display *dpy;
{
    int per, n;
    KeySym *keysyms;
    char *V2_compat_resource;

    /* get V2 compatibility resource */
    V2_compat_resource = XGetDefault(dpy, "OpenWindows", "V2KeyboardCompatibility");

    if (V2_compat_resource == NULL) {
	/* resource not found -- Compatibility is on by default */
	kb_V2_compat = 1; 

    } else {
	if ((strcmp(V2_compat_resource, "True") == 0) ||
	      (strcmp(V2_compat_resource, "true") == 0)) {
	    kb_V2_compat = 1;
	} else {
	     kb_V2_compat =0;
	}
    }
	
    /* 
     * lets go get the keysyms from the server.
     */
    if (!dpy->keysyms) {
	n = dpy->max_keycode - dpy->min_keycode + 1;
	keysyms = XGetKeyboardMapping (dpy, (KeyCode) dpy->min_keycode,
				       n, &per);
	/* keysyms may be NULL */
	if (! keysyms) return 0;

	LockDisplay(dpy);
	dpy->keysyms = keysyms;
	dpy->keysyms_per_keycode = per;
	UnlockDisplay(dpy);
    }
    if (!dpy->modifiermap)
        return InitModMap(dpy);
    return 1;
}

/*ARGSUSED*/
static void
XConvertCase(dpy, sym, lower, upper)
    Display *dpy;
    register KeySym sym;
    KeySym *lower;
    KeySym *upper;
{
    *lower = sym;
    *upper = sym;
    switch(sym >> 8) {
    case 0:
	if ((sym >= XK_A) && (sym <= XK_Z))
	    *lower += (XK_a - XK_A);
	else if ((sym >= XK_a) && (sym <= XK_z))
	    *upper -= (XK_a - XK_A);
	else if ((sym >= XK_Agrave) && (sym <= XK_Odiaeresis))
	    *lower += (XK_agrave - XK_Agrave);
	else if ((sym >= XK_agrave) && (sym <= XK_odiaeresis))
	    *upper -= (XK_agrave - XK_Agrave);
	else if ((sym >= XK_Ooblique) && (sym <= XK_Thorn))
	    *lower += (XK_oslash - XK_Ooblique);
	else if ((sym >= XK_oslash) && (sym <= XK_thorn))
	    *upper -= (XK_oslash - XK_Ooblique);
	break;
#ifdef XK_LATIN2
    case 1:
	/* Assume the KeySym is a legal value (ignore discontinuities) */
	if (sym == XK_Aogonek)
	    *lower = XK_aogonek;
	else if (sym >= XK_Lstroke && sym <= XK_Sacute)
	    *lower += (XK_lstroke - XK_Lstroke);
	else if (sym >= XK_Scaron && sym <= XK_Zacute)
	    *lower += (XK_scaron - XK_Scaron);
	else if (sym >= XK_Zcaron && sym <= XK_Zabovedot)
	    *lower += (XK_zcaron - XK_Zcaron);
	else if (sym == XK_aogonek)
	    *upper = XK_Aogonek;
	else if (sym >= XK_lstroke && sym <= XK_sacute)
	    *upper -= (XK_lstroke - XK_Lstroke);
	else if (sym >= XK_scaron && sym <= XK_zacute)
	    *upper -= (XK_scaron - XK_Scaron);
	else if (sym >= XK_zcaron && sym <= XK_zabovedot)
	    *upper -= (XK_zcaron - XK_Zcaron);
	else if (sym <= XK_Racute && sym <= XK_Tcedilla)
	    *lower += (XK_racute - XK_Racute);
	else if (sym <= XK_racute && sym <= XK_tcedilla)
	    *upper -= (XK_racute - XK_Racute);
	break;
#endif
#ifdef XK_LATIN3
    case 2:
	/* Assume the KeySym is a legal value (ignore discontinuities) */
	if (sym >= XK_Hstroke && sym <= XK_Hcircumflex)
	    *lower += (XK_hstroke - XK_Hstroke);
	else if (sym >= XK_Gbreve && sym <= XK_Jcircumflex)
	    *lower += (XK_gbreve - XK_Gbreve);
	else if (sym >= XK_hstroke && sym <= XK_hcircumflex)
	    *upper -= (XK_hstroke - XK_Hstroke);
	else if (sym >= XK_gbreve && sym <= XK_jcircumflex)
	    *upper -= (XK_gbreve - XK_Gbreve);
	else if (sym >= XK_Cabovedot && sym <= XK_Scircumflex)
	    *lower += (XK_cabovedot - XK_Cabovedot);
	else if (sym >= XK_cabovedot && sym <= XK_scircumflex)
	    *lower += (XK_cabovedot - XK_Cabovedot);
	break;
#endif
#ifdef XK_LATIN4
    case 3:
	/* Assume the KeySym is a legal value (ignore discontinuities) */
	if (sym >= XK_Rcedilla && sym <= XK_Tslash)
	    *lower += (XK_rcedilla - XK_Rcedilla);
	else if (sym >= XK_rcedilla && sym <= XK_tslash)
	    *upper -= (XK_rcedilla - XK_Rcedilla);
	else if (sym == XK_ENG)
	    *lower = XK_eng;
	else if (sym == XK_eng)
	    *upper = XK_ENG;
	else if (sym >= XK_Amacron && sym <= XK_Umacron)
	    *lower += (XK_amacron - XK_Amacron);
	else if (sym >= XK_amacron && sym <= XK_umacron)
	    *upper -= (XK_amacron - XK_Amacron);
	break;
#endif
    }
}

static int
XTranslateKey(dpy, keycode, modifiers, modifiers_return, keysym_return)
    register Display *dpy;
    KeyCode keycode;
    register unsigned int modifiers;
    unsigned int *modifiers_return;
    KeySym *keysym_return;
{
    int per;
    register KeySym *syms;
    KeySym sym, lsym, usym;
    int i, column, KeypadKey;

    if ((! dpy->keysyms) && (! Initialize(dpy)))
	return 0;

    *modifiers_return = (ShiftMask|LockMask) | (dpy->mode_switch);

    if ((keycode < (KeyCode)dpy->min_keycode) || 
        (keycode > (KeyCode)dpy->max_keycode))  {
	*keysym_return = NoSymbol;
	return 1;
    }

    per = dpy->keysyms_per_keycode;
    syms = &dpy->keysyms[(keycode - dpy->min_keycode) * per];
    
    while ((per > 2) && (syms[per - 1] == NoSymbol))
	per--;
    
    /* Sun: Japanese keypad support */
    KeypadKey = 0;
    for (i=0; i < per; i++) {
        if (IsKeypadKey(syms[i]))
            KeypadKey = 1;
    }
 
    if ((per > 2) && (modifiers & dpy->mode_switch)) {
        /* Sun: ModeSwitch does not apply to function keys (Japanese kbd) */
        if (!KeypadKey) {
	syms += 2;
	per -= 2;
    }
	    }	    

    if (!(modifiers & ShiftMask) &&
	(!(modifiers & LockMask) || (dpy->lock_meaning == NoSymbol))) {
        /* no Shift, no CapsLock, no Shiftlock */
	if ((per == 1) || (syms[1] == NoSymbol))
	    XConvertCase(dpy, syms[0], keysym_return, &usym);
	else
	    *keysym_return = syms[0];
    } else if (!(modifiers & LockMask) || (dpy->lock_meaning != XK_Caps_Lock)) {
        /* no CapsLock, but Shift is on */
	    if ((per == 1) || ((usym = syms[1]) == NoSymbol))
	        XConvertCase(dpy, syms[0], &lsym, &usym);
	    *keysym_return = usym;
    } else {
        /* CapsLock is on and possibly shift is on */
	    if ((per == 1) || ((sym = syms[1]) == NoSymbol))
	        sym = syms[0];
	    XConvertCase(dpy, sym, &lsym, &usym);
	    if (!(modifiers & ShiftMask) && (sym != syms[0]) &&
	            ((sym != usym) || (lsym == usym)))
	        XConvertCase(dpy, syms[0], &lsym, &usym);
	    *keysym_return = usym;
	}

    if (*keysym_return == XK_VoidSymbol)
	*keysym_return = NoSymbol;
    return 1;
}

static int
XTranslateKeySym(dpy, keysym, modifiers, buffer, nbytes, event, status)
    Display *dpy;
    KeySym *keysym;
    unsigned int modifiers;
    char *buffer;
    int nbytes;
    XKeyEvent *event;
    XComposeStatus *status;
{
    register struct XKeytrans *p; 
    int length;
    unsigned long hiBytes;
    unsigned long is_V2_FA_key;
    register unsigned char c;
    register KeySym  symbol;
    int		return_val;

    if (!keysym)
	return 0;
    else
        symbol = *keysym;

    /* see if symbol rebound, if so, return that string. */
    for (p = dpy->key_bindings; p; p = p->next) {
	if (((modifiers & AllMods) == p->state) && (symbol == p->key)) {
	    length = p->len;
	    if (length > nbytes) length = nbytes;
	    bcopy (p->string, buffer, length);
	    return length;
	}
    }

    /* try to convert to Latin-1, handling control */
    hiBytes = (symbol >> 8) & 0x00ffffff;
    /*
     * The check for 0x100500 <= hiBytes < 0x100600 is Sun-specific.
     * This represents Sun's registered range of vendor-specific keysyms.
     * We need the check so that Sun specific keysyms will pass 
     * through this check and onto to be handled by HandleComposeSequence.
     */
    /* check for V2 compat */
    is_V2_FA_key = (kb_V2_compat && 
	              (hiBytes == 0x1000FF) ||
	              ((symbol == XK_Dead_Diaeresis) || (symbol == XK_Dead_Acute) ||
	               (symbol == XK_Dead_Cedilla)));
		    
    if (! (nbytes && 
           ( (hiBytes == 0) || 
	   ((0x100500 <= hiBytes) && (hiBytes < 0x100600)) ||
	   /* Added for OWv2 compatibility */
	   (is_V2_FA_key) ||
	   ((hiBytes == 0xFF) &&
              ( ((symbol >= XK_BackSpace) && (symbol <= XK_Clear)) ||
	     (symbol == XK_Multi_key) ||
	     (symbol == XK_Return) ||
	     (symbol == XK_Escape) ||
	     (symbol == XK_KP_Space) ||
	     (symbol == XK_KP_Tab) ||
	     (symbol == XK_KP_Enter) ||
	     ((symbol >= XK_KP_Multiply) && (symbol <= XK_KP_9)) ||
	     (symbol == XK_KP_Equal) ||
                (symbol == XK_Delete)
              )
             )
             )
           )
       ) {
	return 0;
    }

    /*
     * if this is a compose sequence, then HandleComposeSequence already
     * deals w/ this. This is Sun-specific.
     */
    if (HandleComposeSequence(symbol, buffer, keysym, status, &return_val, event)) {
	return return_val;
    }

    /* if X keysym, convert to ascii by grabbing low 7 bits */
    if (symbol == XK_KP_Space)
	c = XK_space & 0x7F; /* patch encoding botch */
    else if (hiBytes == 0xFF)
	c = symbol & 0x7F;
    else
	c = symbol & 0xFF;

    /* only apply Control key if it makes sense, else ignore it */
    if (modifiers & ControlMask) {
	/* Sun: map control characters with high bit set */
        if ((c >= (unsigned char)'\300' && c <= (unsigned char)'\377')) c &= 0x9F;
	/* MIT "standard" control character handling */
        else if ((c >= '@' && c < '\177') || c == ' ') c &= 0x1F;
	else if (c == '2') c = '\000';
	else if (c >= '3' && c <= '7') c -= ('3' - '\033');
	else if (c == '8') c = '\177';
	else if (c == '/') c = '_' & 0x1F;
    }
    buffer[0] = c;
    return 1;
}
  
/*ARGSUSED*/
int
XLookupString (event, buffer, nbytes, keysym, client_status)
    register XKeyEvent *event;
    char *buffer;	/* buffer */
    int nbytes;	/* space in buffer for characters */
    KeySym *keysym;
    XComposeStatus *client_status;      
{
    unsigned int modifiers;
    KeySym symbol;

    if(! XTranslateKey(event->display, event->keycode, event->state,
		  &modifiers, &symbol))
	return 0;

    if (keysym) {
	*keysym = symbol;
        return XTranslateKeySym(event->display, keysym, event->state,
			        buffer, nbytes, event, client_status);
    } else {
        return XTranslateKeySym(event->display, &symbol, event->state,
			        buffer, nbytes, event, client_status);
    }
}

#if NeedFunctionPrototypes
XRebindKeysym (
    Display *dpy,
    KeySym keysym,
    KeySym *mlist,
    int nm,		/* number of modifiers in mlist */
    const unsigned char *str,
    int nbytes)
#else
XRebindKeysym (dpy, keysym, mlist, nm, str, nbytes)
    Display *dpy;
    KeySym keysym;
    KeySym *mlist;
    int nm;		/* number of modifiers in mlist */
    unsigned char *str;
    int nbytes;
#endif
{
    register struct XKeytrans *tmp, *p;
    int nb;

    if ((! dpy->keysyms) && (! Initialize(dpy)))
	return;
    LockDisplay(dpy);
    tmp = dpy->key_bindings;
    nb = sizeof(KeySym) * nm;

    if ((! (p = (struct XKeytrans *) Xmalloc( sizeof(struct XKeytrans)))) ||
	((! (p->string = (char *) Xmalloc( (unsigned) nbytes))) && 
	 (nbytes > 0)) ||
	((! (p->modifiers = (KeySym *) Xmalloc( (unsigned) nb))) &&
	 (nb > 0))) {
	if (p) {
	    if (p->string) Xfree(p->string);
	    if (p->modifiers) Xfree((char *) p->modifiers);
	    Xfree((char *) p);
	}
	UnlockDisplay(dpy);
	return;
    }

    dpy->key_bindings = p;
    p->next = tmp;	/* chain onto list */
    bcopy ((char *) str, p->string, nbytes);
    p->len = nbytes;
    bcopy ((char *) mlist, (char *) p->modifiers, nb);
    p->key = keysym;
    p->mlen = nm;
    ComputeMaskFromKeytrans(dpy, p);
    UnlockDisplay(dpy);
    return;
}

_XFreeKeyBindings (dpy)
    Display *dpy;
{
    register struct XKeytrans *p, *np;

    for (p = dpy->key_bindings; p; p = np) {
        np = p->next;
        Xfree(p->string);
        Xfree((char *)p->modifiers);
        Xfree((char *)p);
    }   
}

/*
 * given a KeySym, returns the first keycode containing it, if any.
 */
static CARD8
FindKeyCode(dpy, code)
    register Display *dpy;
    register KeySym code;
{

    register KeySym *kmax = dpy->keysyms + 
	(dpy->max_keycode - dpy->min_keycode + 1) * dpy->keysyms_per_keycode;
    register KeySym *k = dpy->keysyms;
    while (k < kmax) {
	if (*k == code)
	    return (((k - dpy->keysyms) / dpy->keysyms_per_keycode) +
		    dpy->min_keycode);
	k += 1;
	}
    return 0;
}

	
/*
 * given a list of modifiers, computes the mask necessary for later matching.
 * This routine must lookup the key in the Keymap and then search to see
 * what modifier it is bound to, if any.  Sets the AnyModifier bit if it
 * can't map some keysym to a modifier.
 */
static
ComputeMaskFromKeytrans(dpy, p)
    Display *dpy;
    register struct XKeytrans *p;
{
    register int i;
    register CARD8 code;
    register XModifierKeymap *m = dpy->modifiermap;

    p->state = AnyModifier;
    for (i = 0; i < p->mlen; i++) {
	/* if not found, then not on current keyboard */
	if ((code = FindKeyCode(dpy, p->modifiers[i])) == 0)
		return;
	/* code is now the keycode for the modifier you want */
	{
	    register int j = m->max_keypermod<<3;

	    while ((--j >= 0) && (code != m->modifiermap[j]))
		;
	    if (j < 0)
		return;
	    p->state |= (1<<(j/m->max_keypermod));
	}
    }
    p->state &= AllMods;
}


/*
 * Called from XTranslateKeySym
 * Look at compose sequence and dead key sequence and try to get a 
 * Latin-1 character out of it.  Return 1 if it is able to resolve
 * the lookup based on the info it has, return 0 if it can't, then
 * XTranslateKeySym needs to do further processing.
 */
static int
HandleComposeSequence(symbol, buffer, keysym, status, return_val, event)
KeySym	symbol, *keysym;
char 	*buffer;
int	*return_val;
XKeyEvent	*event;
XComposeStatus	*status;
{
    static char    compose_sequence[5];         /* initialized to NULL */
    static KeyCode last_composed_keycode;       /* initialized to NULL */
    static KeySym  last_composed_keysym;        /* initialized to NULL */
    static int     compose_state = START;
    static char    watching_keypresses = 0;
    static int     initialized = 0;
    int            ret_val;
    int 	   is_V2_FA_key;

    /*
     * Even if the caller doesn't pass us a compose structure, we'll still
     * support compose sequence processing. Note that the client won't be able
     * to support multiple compose sequence clients within a single application.
     */

    /* must come first */
    if (status != (XComposeStatus *) NULL) {
        /*
         * The caller provided a structure so we'll track his state
         * (if reasonable) and we'll point him at our private
         * compose_sequence (at bottom).  This allows him to implement
         * multiple compose sequence clients within a single application.
         */
        if (! initialized) {            /* start him out right */
            compose_state = START;
            initialized = 1;
        } else {                        /* then track him */
            compose_state = status->chars_matched;
            if (compose_state < START || compose_state > ACCEPTED3)
                compose_state = START;
        }
    }

    /* must come second */
    if (event->type == KeyPress) {
        /* if we've ever seen a KeyPress, we're watching KeyPresses */
        watching_keypresses = 1;
    } else if (event->type == KeyRelease && watching_keypresses) {
        /*
         * don't let someone watching both KeyPresses and KeyReleases
         * screw us unwittingly.  Try to return the right thing.
         */
        *return_val = 0;
        if (compose_state > START) {
            if (compose_state == ACCEPTED3 && event->keycode == last_composed_keycode) {
                buffer[0] = last_composed_keysym;
                *keysym = last_composed_keysym;
                *return_val = 1;
            }
            return(1);
        }
	
	/* OWv2 compatibility */
	is_V2_FA_key = (kb_V2_compat &&
                       ((*keysym >= XK_Dead_Grave)  && (*keysym <= XK_Dead_Tilde)) ||
	               ((*keysym == XK_Dead_Diaeresis) || (*keysym == XK_Dead_Acute) ||
	               (*keysym == XK_Dead_Cedilla)));
		       
        if ((*keysym == XK_Multi_key)    ||
            ((*keysym >= SunXK_FA_Grave) && (*keysym <= SunXK_FA_Cedilla)) ||
	    (is_V2_FA_key)) {
            return(1);
	}
        return(0);
    }

    if (compose_state == ACCEPTED3)
        compose_state = START;

    /* now we're ready */
    switch (compose_state) {
        case START:
            if (*keysym ==  XK_Multi_key) {
                compose_state = ACCEPTED1;
            } else if ((*keysym == SunXK_FA_Grave) || 
		       (kb_V2_compat && *keysym == XK_Dead_Grave)) {
                compose_sequence[0] = '`';
                compose_state = ACCEPTED2;
            } else if ((*keysym == SunXK_FA_Circum) || 
		       (kb_V2_compat && *keysym == XK_Dead_Circum)) {
                compose_sequence[0] = '^';
                compose_state = ACCEPTED2;
            }
            else if ((*keysym == SunXK_FA_Tilde) || 
		     (kb_V2_compat && *keysym == XK_Dead_Tilde)) {
                compose_sequence[0] = '~';
                compose_state = ACCEPTED2;
            }
            else if ((*keysym == SunXK_FA_Acute) || 
		     (kb_V2_compat && *keysym == XK_Dead_Acute)) {
                compose_sequence[0] = '\'';
                compose_state = ACCEPTED2;
            }
            else if ((*keysym == SunXK_FA_Diaeresis) || 
		      (kb_V2_compat && *keysym == XK_Dead_Diaeresis)) {
                compose_sequence[0] = '"';
                compose_state = ACCEPTED2;
            }
            else if ((*keysym == SunXK_FA_Cedilla) || 
		     (kb_V2_compat && *keysym == XK_Dead_Cedilla)) {
                compose_sequence[0] = ',';
                compose_state = ACCEPTED2;
            }
            /* else don't change state */
            break;

        case ACCEPTED1:                 /* Got Compose last time */
            if (*keysym < ASCII_SET_SIZE) {
                if (compose_map[*keysym] >= 0) {
                    compose_sequence[0] = *keysym;
                    compose_state = ACCEPTED2;
                }
                else
                    compose_state = REJECTED;
            }
            else
                compose_state = REJECTED;
            break;

        case ACCEPTED2:                 /* Got Compose + composable char */
            if (*keysym < ASCII_SET_SIZE) {
                if (compose_map[*keysym] >= 0) {
                    compose_sequence[1] = *keysym;
                    if (compose_sequence[0] <= compose_sequence[1])
                        ret_val = DoCompose(compose_sequence[0],
                                        compose_sequence[1], keysym);
                    else
                        ret_val = DoCompose(compose_sequence[1],
                                        compose_sequence[0], keysym);
                    if (ret_val == 1) {
                        compose_state = ACCEPTED3;
                        compose_sequence[2] = *keysym;
                    }
                    else
                        compose_state = REJECTED;
                }
                else
                    compose_state = REJECTED;
            }
            else
                compose_state = REJECTED;
            break;

        default:
            compose_state = START;
            break;
    }

    if (compose_state == REJECTED)
        compose_state = START;

    if (status != (XComposeStatus *) NULL) {
        /*
         * Ok, since the caller provided a compose structure,
         * we need to point him at our private compose_sequence
         * and copy the new state back to him.
         */
        status->compose_ptr = compose_sequence;
        status->chars_matched = compose_state;
    }
    /* OWv2 compatibility */
    is_V2_FA_key = (kb_V2_compat &&
                   ((*keysym >= XK_Dead_Grave)  && (*keysym <= XK_Dead_Tilde)) ||
                   ((*keysym == XK_Dead_Diaeresis) || (*keysym == XK_Dead_Acute) ||
                   (*keysym == XK_Dead_Cedilla)));

    if (compose_state == START) {
        compose_sequence[0] = '\0';
        last_composed_keycode = 0;
        last_composed_keysym = 0;
        if ((*keysym == XK_Multi_key)    ||
            ((*keysym >= SunXK_FA_Grave) && (*keysym <= SunXK_FA_Cedilla)) ||
	    (is_V2_FA_key)) {
            *return_val = 0;
            return(1);
	}
        return(0);
    }

    compose_sequence[compose_state-1] = '\0';
    last_composed_keycode = event->keycode;
    last_composed_keysym = *keysym;

    if (compose_state == ACCEPTED3) {
        buffer[0] = *keysym;
        *return_val = 1;
    }
    else {
        *return_val = 0;
    }

    return(1);
}
/*
 * DoCompose - put result in keysym
 */
static int
DoCompose(first_keysym, second_keysym, result_keysym)
    KeySym        first_keysym, second_keysym;
    KeySym        *result_keysym;
{
    ComposeTableEntry *ptr;

        /* Note:  this code presumes first_keysym rangecheck has
         * been done in invoking routine.
         */
    ptr = &compose_table[compose_map[first_keysym]];
    while (ptr->first == first_keysym) {
        if (ptr->second == second_keysym) {
            *result_keysym = ptr->result;
            return (1);
        }
        ptr++;
    }
    return (0);
}
