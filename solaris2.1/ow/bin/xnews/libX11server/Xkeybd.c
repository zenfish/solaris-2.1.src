#ident "@(#)Xkeybd.c	24.24 92/01/29 LIBX11SERVER SMI"

/*
 *   ----------------------------------------------------------------- 
 *          Copyright (C) 1986,1991  Sun Microsystems, Inc
 *                      All rights reserved. 
 *            Notice of copyright on this source code 
 *            product does not indicate publication. 
 *   
 *                    RESTRICTED RIGHTS LEGEND: 
 *   Use, duplication, or disclosure by the Government is subject 
 *   to restrictions as set forth in subparagraph (c)(1)(ii) of 
 *   the Rights in Technical Data and Computer Software clause at 
 *   DFARS 52.227-7013 and in similar clauses in the FAR and NASA 
 *   FAR Supplement. 
 *   ----------------------------------------------------------------- 
 */


/*
 *	Xkeybd.c - Handles the X side of Keyboard input.
 */

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>  

#define NEED_EVENTS
#define NEED_REPLIES
#include <X11/X.h>
#include <X11/Xproto.h>
#include <X11server/misc.h>
#include <X11server/resource.h>
#include <X11server/windowstr.h>
#include <X11server/X11.h>
#include <X11server/input.h>
#include <X11server/cursorstr.h>
#include <X11server/cache.h>
#include <X11server/dixstruct.h>
#include <X11/keysym.h>

#include <NeWS/environ.h>
#include <NeWS/PostScript.h>
#include <nucleus/time.h>
#include <nucleus/keyboard.h>
#include <palloc/palloc.h>

#define AllModifiersMask ( \
	ShiftMask | LockMask | ControlMask | \
	Mod1Mask | Mod2Mask | Mod3Mask | Mod4Mask | Mod5Mask )

#define NoMask ((CARD16) 0)

/* REMIND: need to put these in a per-keyboard structure */
extern KeySymsRec curKeySyms;
extern KeyCode  *modifierKeyMap;
extern CARD16	maxKeysPerModifier;
extern CARD16	keyModifiersList[];
extern CARD8	autorepeatKeyMap[];				/* bitmap */
extern KeySym	LEDmap[];

extern void	(*ReplySwapVector[256])();
extern void	CopySwap32Write();

extern void	SendMappingNotify();
extern void	SendNeWSMappingNotify();

extern struct object keysymmap_keyword;
extern struct object modifiermap_keyword;

int
ProcGetModifierMapping(client)
    ClientPtr client;
{
    xGetModifierMappingReply rep;
    REQUEST(xReq);

    REQUEST_SIZE_MATCH(xReq);
    rep.type = X_Reply;
    rep.numKeyPerModifier = maxKeysPerModifier;
    rep.sequenceNumber = client->sequence;

    /* length counts 4 byte quantities - there are 8 modifiers 1 byte big */
    rep.length = 2*maxKeysPerModifier;

    WriteReplyToClient(client, sizeof(xGetModifierMappingReply), &rep);

    /* Reply with the map that SetModifierMapping passed in */
    WriteToClient(client, 8*maxKeysPerModifier, modifierKeyMap);

    return client->noClientException;
}


int 
ProcSetModifierMapping(client)
    ClientPtr client;
{
    xSetModifierMappingReply rep;
    REQUEST(xSetModifierMappingReq);
    KeyCode *inputMap;
    int inputMapLen;
    int i;

    REQUEST_AT_LEAST_SIZE(xSetModifierMappingReq);

    if (stuff->length != ((stuff->numKeyPerModifier<<1)
			+ (sizeof(xSetModifierMappingReq)>>2)))
	return(BadLength);

    inputMapLen = 8*stuff->numKeyPerModifier;
    inputMap = (KeyCode *)&stuff[1];

    i = inputMapLen;   
    while (i--) {
	if (inputMap[i] && (
	   (inputMap[i] < curKeySyms.minKeyCode) || 
	   (inputMap[i] > curKeySyms.maxKeyCode)
	)) {
	    return(BadValue);
	}
    }

    rep.type = X_Reply;
    rep.length = 0;
    rep.sequenceNumber = client->sequence;
    rep.success = MappingSuccess;

    /* None of the modifier keys may be down while we change the mapping. */
    if (get_mod_mask((struct corpus *) 0) & (AllModifiersMask))
	rep.success = MappingBusy;

/* REMIND: should we check for valid modifier? why restrict?
 *
 *  for (i=inputMapLen; i--; ) {
 *      if (inputMap[i] && ! is_valid_modifier(inputMap[i]))
 *          rep.success = MappingFailed;
 *  }
 */

    if (rep.success == MappingSuccess) {
        if (SetXModifierKeyMap(inputMap, stuff->numKeyPerModifier) < 0)
	    return(BadAlloc);
	SetNeWSModifierKeyMap();
        SetNeWSLedMap();
    }

    if (rep.success == MappingSuccess) {
        SendMappingNotify(MappingModifier, 0, 0);
        SendNeWSMappingNotify(&modifiermap_keyword);
    }
    WriteReplyToClientViaEvent(client, sizeof(xSetModifierMappingReply), &rep);

    return(client->noClientException);
}

int
SetXModifierKeyMap(inputMap, numKeyPerModifier)
    KeyCode *inputMap;
    int numKeyPerModifier;
{
    KeyCode kc, *newMap;   
    KeySym ks;
    int i, inputMapLen;

    inputMapLen = 8*numKeyPerModifier;

    if (numKeyPerModifier > (int) maxKeysPerModifier) {
	/* need more space */
        if (!(newMap = (KeyCode *)palloc(X_server_pool, inputMapLen)))
	    return(-1);
        if (modifierKeyMap)
	    pfree(modifierKeyMap);
        modifierKeyMap = newMap;
    }
    xnewscopy((char *)modifierKeyMap, (char *)inputMap, inputMapLen);

    maxKeysPerModifier = numKeyPerModifier;

    for (i = 0; i < MAXMAPLENGTH; i++)
	keyModifiersList[i] = NoMask;

    /*
     * Clear out lock_keys structure so lock keys can be remapped
     * All modifiers are up or we would've returned earlier so no
     * need to turn LEDs off
     */
    init_lock_keys();

    for (i = 0; i < inputMapLen; i++) {
	if ((kc = inputMap[i]) != NoSymbol) {
	    keyModifiersList[kc] |= (1<<(i/(int)maxKeysPerModifier));
	    ks = curKeySyms.map[curKeySyms.mapWidth * (kc - MINKEYCODE)];
	    if (is_pseudolockkey(kc))
		add_lock_key(kc, ks);
	}
    }
    return(0);
}


int
ProcGetKeyboardMapping(client)
    ClientPtr client;
{
    xGetKeyboardMappingReply rep;
    int keycnt, firstKeyCode;

    REQUEST(xGetKeyboardMappingReq);
    REQUEST_SIZE_MATCH(xGetKeyboardMappingReq);

    if ((stuff->firstKeyCode < curKeySyms.minKeyCode) ||
        (stuff->firstKeyCode > curKeySyms.maxKeyCode)) {
        client->errorValue = stuff->firstKeyCode;
        return BadValue;
    }
    if ((int)(stuff->firstKeyCode+stuff->count) > (int)curKeySyms.maxKeyCode+1){
        client->errorValue = stuff->count;
        return BadValue;
    }

    /* Save some of the values from the request, in the case of shared memory
       transport, the WriteReplyToClient call will overwrite these values. */
    keycnt = stuff->count;
    firstKeyCode = stuff->firstKeyCode;

    rep.type = X_Reply;
    rep.sequenceNumber = client->sequence;
    rep.keySymsPerKeyCode = curKeySyms.mapWidth;
    rep.length = (curKeySyms.mapWidth * stuff->count);
    WriteReplyToClient(client, sizeof(xGetKeyboardMappingReply), &rep);
    client->pSwapReplyFunc = CopySwap32Write;
    WriteSwappedDataToClient(
	client,
	curKeySyms.mapWidth * keycnt * sizeof(KeySym),
	&curKeySyms.map[(firstKeyCode - curKeySyms.minKeyCode)
					* curKeySyms.mapWidth]);

    return(client->noClientException);
}


int
ProcChangeKeyboardMapping(client)
    ClientPtr client;
{
    REQUEST(xChangeKeyboardMappingReq);
    unsigned len;
    int count;
    KeySymsRec keysyms;

    REQUEST_AT_LEAST_SIZE(xChangeKeyboardMappingReq);

    len = stuff->length - (sizeof(xChangeKeyboardMappingReq) >> 2);  
    if (len != (stuff->keyCodes * stuff->keySymsPerKeyCode))
        return(BadLength);

    count = len / stuff->keySymsPerKeyCode;
    if ((stuff->firstKeyCode < curKeySyms.minKeyCode) ||
	(stuff->firstKeyCode + count - 1 > (CARD32) curKeySyms.maxKeyCode) ||
	(stuff->keySymsPerKeyCode == 0))
	return(BadValue);

    keysyms.minKeyCode = stuff->firstKeyCode;
    keysyms.maxKeyCode = stuff->firstKeyCode + count - 1;
    keysyms.mapWidth = stuff->keySymsPerKeyCode;
    keysyms.map = (KeySym *)&stuff[1];

    if (SetXKeySymsMap(&keysyms) < 0)
	return(BadAlloc);

    SetNeWSKeySymsMap();
    SetNeWSLedMap();

    SendMappingNotify(MappingKeyboard, stuff->firstKeyCode, (CARD8)count);
    SendNeWSMappingNotify(&keysymmap_keyword);

    return(client->noClientException);
}


int
SetXKeySymsMap(pKeySyms)
    KeySymsPtr pKeySyms;
{
    int i, j;
    int rowDif = pKeySyms->minKeyCode - curKeySyms.minKeyCode;

    /*
     * if keysym map size decreases, adjust keysyms
     * else if keysym map size increases, grow map
     * else if no change in size, do nothing
     * then copy in new map
     */

    if (pKeySyms->mapWidth < curKeySyms.mapWidth) {
        for (i=(int)pKeySyms->minKeyCode; i<=(int)pKeySyms->maxKeyCode; i++) {
#define SI(r, c) (((r-pKeySyms->minKeyCode)*pKeySyms->mapWidth) + (c))
#define DI(r, c) (((r - curKeySyms.minKeyCode)*curKeySyms.mapWidth) + (c))
	    for (j = 0; j < pKeySyms->mapWidth; j++)
		curKeySyms.map[DI(i, j)] = pKeySyms->map[SI(i, j)];
	    for (j = pKeySyms->mapWidth; j < curKeySyms.mapWidth; j++)
		curKeySyms.map[DI(i, j)] = NoSymbol;
#undef SI
#undef DI
	}
	return(0);
    }
    else if (pKeySyms->mapWidth > curKeySyms.mapWidth) {
        KeySym *map;
	int bytes = sizeof(KeySym) * pKeySyms->mapWidth *
               (curKeySyms.maxKeyCode - curKeySyms.minKeyCode + 1);
        if ((map = (KeySym *) palloc(X_server_pool, bytes)) == NULL)
	    return(-1);
	memset((char *)map, 0, bytes);
        if (curKeySyms.map) {
            for (i=0; i<=(int)(curKeySyms.maxKeyCode-curKeySyms.minKeyCode);i++)
		xnewscopy(
		    (char *)&map[i*pKeySyms->mapWidth],
		    (char *)&curKeySyms.map[i*curKeySyms.mapWidth],
		    curKeySyms.mapWidth * sizeof(KeySym));
	    pfree(curKeySyms.map);
	}
	curKeySyms.mapWidth = pKeySyms->mapWidth;
        curKeySyms.map = map;
    }

    xnewscopy(
	(char *)&curKeySyms.map[rowDif * curKeySyms.mapWidth],
	(char *)pKeySyms->map,
	(int)((pKeySyms->maxKeyCode - pKeySyms->minKeyCode + 1) *
	    curKeySyms.mapWidth * sizeof(KeySym)));
    return(0);
}


int
ProcQueryKeymap(client)
    ClientPtr client;
{
    xQueryKeymapReply rep;

    rep.type = X_Reply;
    rep.sequenceNumber = client->sequence;
    rep.length = 2;
    build_keymap((char *)rep.map);
    WriteReplyToClient(client,
         sizeof(xQueryKeymapReply), (unsigned char *)&rep);
    return(Success);
}


void
QueryMinMaxKeyCodes(minCode, maxCode)
    KeyCode *minCode, *maxCode;
{
    *minCode = curKeySyms.minKeyCode;
    *maxCode = curKeySyms.maxKeyCode;
}


int
ProcChangeKeyboardControl (client)
    ClientPtr client;
{
#define DO_ALL    (-1)

    REQUEST(xChangeKeyboardControlReq);
    XID *vlist;
    int t;
    int keybd, kbd_mask;
    int click, bell, bell_pitch, bell_duration, leds, autoRepeat;
    int led = DO_ALL;
    int key = DO_ALL;
    int mapchanged;

    REQUEST_AT_LEAST_SIZE(xChangeKeyboardControlReq);
    if (stuff->length !=(sizeof(xChangeKeyboardControlReq)>>2) + Ones(stuff->mask))
	return BadLength;
    vlist = (XID *)&stuff[1];		/* first word of values */

    if ((keybd = findfirstenvironment(keyboard_type)) < 0)
        return(BadValue);               /* not the correct error msg XXX */

    /* BUG: ProcChangeKeyboardControl is mixing fracts and ints */

    click = currentenvironment[keybd].env.keybd.click;
    bell = currentenvironment[keybd].env.keybd.bell;
    bell_duration = currentenvironment[keybd].env.keybd.bell_duration;
    bell_pitch = currentenvironment[keybd].env.keybd.bell_pitch;
    leds = currentenvironment[keybd].env.keybd.leds;
    autoRepeat = currentenvironment[keybd].env.keybd.autoRepeat;

    if (stuff->mask & KBKeyClickPercent)
    {
	t = (INT8)*vlist;
	vlist++;
	if (t == -1)
            t = DEFAULT_KEYBOARD_CLICK;
	else if (t < 0 || t > 100)
	    return BadValue;
        click = t;
	kbd_mask = KEYBOARD_CLICKFLAG;
    }
    if (stuff->mask & KBBellPercent)
    {
	t = (INT8)*vlist;
	vlist++;
	if (t == -1)
            t = DEFAULT_BELL;
	else if (t < 0 || t > 100)
	    return BadValue;
        bell = t;
    }
    if (stuff->mask & KBBellPitch)
    {
	t = (INT16)*vlist;
	vlist++;
	if (t == -1)
            t = DEFAULT_BELL_PITCH;
	else if (t < 0)
	    return BadValue;
        bell_pitch = t;
    }
    if (stuff->mask & KBBellDuration)
    {
	t = (INT16)*vlist;
	vlist++;
	if (t == -1)
            t = DEFAULT_BELL_DURATION;
	else if (t < 0)
	    return BadValue;
        bell_duration = t;
    }
    if (stuff->mask & KBLed)
    {
	led = (CARD8)*vlist;
	vlist++;
	if (led < 1 || led > 32)
	    return BadValue;
	if (!(stuff->mask & KBLedMode))
	    return BadMatch;
	kbd_mask = KEYBOARD_LEDSFLAG;
    }
    if (stuff->mask & KBLedMode)
    {
	t = (CARD8)*vlist;
	vlist++;
	if (t == LedModeOff)
	{
	    if (led == DO_ALL)
                leds = 0x0;
	    else
                leds &= ~(1 << (led - 1)); /* assumes 32-bit longs XXX */
	}
	else if (t == LedModeOn)
	{
	    if (led == DO_ALL)
                leds = DO_ALL;
	    else
                leds |= (1 << (led - 1));
	}
	else
	    return BadValue;
	kbd_mask = KEYBOARD_LEDSFLAG;
    }
    if (stuff->mask & KBKey)
    {
	key = (KeyCode)*vlist;
	vlist++;
	if (key < MINKEYCODE || key > MAXKEYCODE)
	    return BadValue;
	if (!(stuff->mask & KBAutoRepeatMode))
	    return BadMatch;
    }
    if (stuff->mask & KBAutoRepeatMode)
    {
	t = (CARD8)*vlist;
	vlist++;

	mapchanged = 0;
	if (t == AutoRepeatModeOff)
	{
	    if (key == DO_ALL)
                autoRepeat = FALSE;
	    else {
                autorepeatKeyMap[key / 8] &= ~(1 << (key % 8));
		mapchanged = 1;
	    }
	}
	else if (t == AutoRepeatModeOn)
	{
	    if (key == DO_ALL)
                autoRepeat = TRUE;
	    else {
		autorepeatKeyMap[key / 8] |= (1 << (key % 8));
		mapchanged = 1;
	    }
	}
	else if (t == AutoRepeatModeDefault)
	{
	    if (key == DO_ALL)
                autoRepeat = DEFAULT_AUTOREPEAT;
	    else if (DEFAULT_AUTOREPEAT) {
		autorepeatKeyMap[key / 8] |= (1 << (key % 8));
		mapchanged = 1;
	    }
	    else {
                autorepeatKeyMap[key / 8] &= ~(1 << (key % 8));
		mapchanged = 1;
	    }
	}
	else
	    return BadValue;

	if (mapchanged)
	    SetNeWSRepeatKeyMap();
    }

    currentenvironment[keybd].env.keybd.click = click;
    currentenvironment[keybd].env.keybd.bell = bell;
    currentenvironment[keybd].env.keybd.bell_pitch = bell_pitch;
    currentenvironment[keybd].env.keybd.bell_duration = bell_duration;
    currentenvironment[keybd].env.keybd.leds = leds;
    currentenvironment[keybd].env.keybd.autoRepeat = autoRepeat;

    osi_devicecontrol(keybd, kbd_mask);

    return Success;
#undef DO_ALL
} 

int
ProcGetKeyboardControl(client)
    ClientPtr client;
{
    xGetKeyboardControlReply rep;
    int keybd;
    REQUEST(xReq);

    REQUEST_SIZE_MATCH(xReq);

    if ((keybd = findfirstenvironment(keyboard_type)) < 0)
        return BadAccess;

    rep.type = X_Reply;
    rep.length = 5;
    rep.sequenceNumber = client->sequence;

    rep.globalAutoRepeat = currentenvironment[keybd].env.keybd.autoRepeat;
    rep.keyClickPercent  = currentenvironment[keybd].env.keybd.click;
    rep.bellPercent      = currentenvironment[keybd].env.keybd.bell;
    rep.bellPitch        = currentenvironment[keybd].env.keybd.bell_pitch;
    rep.bellDuration     = currentenvironment[keybd].env.keybd.bell_duration;
    rep.ledMask          = currentenvironment[keybd].env.keybd.leds;

    xnewscopy((char *)rep.map, (char *)autorepeatKeyMap, 32);

    WriteReplyToClient(client, sizeof(xGetKeyboardControlReply),
                                         (unsigned char *)&rep);
    return(Success);
} 

int
ProcBell(client)
    ClientPtr client;
{
    int kbenv;
    int base;
    int newpercent;
    int pitch;
    int duration;

    REQUEST(xBellReq);
    REQUEST_SIZE_MATCH(xBellReq);

    if (stuff->percent < -100 || stuff->percent > 100)
	return(BadValue);

    kbenv      = findfirstenvironment(keyboard_type);

    if (kbenv < 0) {
        base     = DEFAULT_BELL;
        pitch    = DEFAULT_BELL_PITCH;
        duration = DEFAULT_BELL_DURATION;
    } else {
        base     = currentenvironment[kbenv].env.keybd.bell;
        pitch    = currentenvironment[kbenv].env.keybd.bell_pitch;
        duration = currentenvironment[kbenv].env.keybd.bell_duration;
    }
    newpercent = (base * stuff->percent) / 100;

    if (stuff->percent < 0)
        newpercent = base + newpercent;
    else
    	newpercent = base - newpercent + stuff->percent;

    if (base > 0)
    	osi_bell(newpercent, pitch, duration);

    return(Success);
} 

