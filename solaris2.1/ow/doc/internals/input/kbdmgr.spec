The design of ClassKeyboardMgr has undergone some close scrutiny from Owen
and Craig in the past week or two, resulting in a number of changes.  At
Craig's request, I am writing up a fairly formal description of the inter-
face I now believe it will present, along with a sketch of the implementa-
tion, to lend artistic verisimilitude to an otherwise bald and unconvincing
narrative.


The goals of this work are:
  more efficient distribution of keyboard input --
    in particular, to eliminate the keystroke distributor process
  allow client-choice of modifier keys: the canonical example is
    to allow one client to Meta-shift its characters while another does not.

Two new goals have been added to these in the last week:
  support uniform treatmnt of modifiers for mouse & keyboard
    That is, we want the same mechanism to support shifted button clicks as
    is used for shifted keystrokes.
  allow clients the choice of whether to fork an event manager or do
    their own awaitevent -- XNeWS is particularly concerned for this,
    and Owen has been pushing for this level of factoring as well.

Quick sketch of approach

  (A background sketch of NeWS' event-distribution semantics appears at
  the end of this document, as an aid for non-initiates.)
  
  A client creates interests in focus, some shift keys, and some other keys.
  (Factoring creation of interests from their expression is covered below.)
  A focus manager sends notification events when a client receives the focus.
  These carry enough keystate for the client to determine the current shift-
  state by whatever rules it wishes to apply.  The client also expresses
  global interests in shift- and regular-keys at the time it becomes the focus
  (and revokes those interests when it loses focus).

  Thereafter, the client maintains its own shift-state.  A change in shift-
  state provokes a change in the regular-key interest: its Name field is
  adjusted to hold a dict which maps raw keycodes to the character (or other
  value) appropriate for the current shift-state.  Sharing of dicts conserves
  space.

This approach uses 3 kinds of interests, and a number of data structures:

  A focusinterest catches notifications that a canvas has gotten or lost
    the input focus.  When it is matched, library code computes the current
    shift-state, and uses that to establish the current keymapping, and
    expresses two other kinds of interests.  A focusinterest's  ClientData
    is a dict of shiftinterests belonging to this canvas.

  A shiftinterest is a global interest whose Name is a shiftdict,
    described below.  Its Action is a dict in which /DownTransition and
    /UpTransition are mapped to a procedure which updates the shift-state.
    Its ClientData is a shiftset, described below.

  A keyinterest is a global interest whose Name keymap (described below);
    its Action is a dict in which /DownTransition and/or /UpTransition
    are mapped to client callback procedures.  Its ClientData is a dict
    which holds back-pointers to the shiftinterest and focusinterest
    this keyinterest belongs to (or null, if it is not yet installed).

  A shiftdict is a dict which specifies the interpretation of a set of
    shift keys.  The value in the dict corresponding to a key will be
    either a small int, indicating a bit position in the shift-state toggled
    by that key, or a literal array which can be converted to be executable,
    and which will perform some more complicated state transformation
    (e.g. accounting for one of several shift keys, or for a locking
    key like Caps).

  A shiftset is a dict which is stored in the ClientData of a shiftinterest.
    It holds the variables required to maintain shift-state, a back-pointer
    to the focusinterest this shiftinterest belongs to (or null, if it is not
    yet installed), another reference to the shiftdict which is in the Name of
    the associated shiftinterest, and a dict of the keysets (described below)
    associated with this shiftinterest.

  A keyset is a dict which contains a keymaparray and a keyinterest.

  A keymaparray is an array of 2^n keymaps, where n is the number of bits
    in the shift-state defined by the associated shiftdict.

  A keymap is a dict which specifies a set of keys to be reported to the
    client; for each key, the corresponding value in the dict is what is
    to be provided to the client.

    (Characters will be the most common values, but other values such as
    strings, names, etc. are equally valid.  Executable values may also
    be used; they should *not* consume the event they will find on the
    stack.) 

  A keysuite is a dict which collects all the information pertaining
    to a particular keyinterest.  It contains a canvas, a keymaparray,
    a shiftdict, a downproc (a client callback procedure for reporting
    down transitions) and an upproc (ditto for up transitions).  This
    is a convenience package -- it gets pulled apart as interests are
    actually installed.

Note that there may be multiple keyinterests associated with a shiftinterest
(multiple banks of keys which share the same shift-key semantics), and
multiple shiftinterests associated with a focusinterest (banks of keys
with distinct shift-key semantics -- e.g. ASCII keys which support a META
shift, and number-pad keys which support NumLock, but not META).  Finally,
a single event manager may manage focus clients on more than one canvas.


Here are the procedures in the client interface:

NEWKBDCLIENT
	canvas  =>  focusinterest

    creates a focusinterest for canvas and registers canvas as a focus
    client with the focus manager.  Thereafter, receipt of a focus event
    will trigger interest expression or revocation (depending on the
    notification) of all the shift- & keyinterests that have been associated
    with this client at the time the Focus event is received.  

DESTROYKBDCLIENT
	focusinterest  =>  --

    explicitly revokes a focus interest, unregisters the focus client,
    and frees all resources associated with the focus interest.
    Obsolescence of a canvas results in the automatic destruction of
    any focus clients on it.

NEWKEYSUITE
	downproc upproc keymaparray shiftdict canvas  =>  keysuite

    creates a keysuite collecting its arguments.  This does not in
    itself express any interests; the keysuite must be installed in
    an instance of ClassKeyboardMgr, or added to a focusinterest,
    before it takes effect.
    
    Only canvas must be non-null; a null proc indicates that transition
    is not to be reported, while a null keymap or shiftdict indicates a
    default value.  The default shiftdict includes left- and right-Shift,
    Control, and CapsLock, either on a Caps key or F1.  The default
    keymap selects the standard ASCII character portion of the keyboard,
    shifted by the default shiftdict's rules.
    
DESTROYKEYSUITE
	keysuite  =>  --

    removes a keyset from a kbdclient's data structures (revoking
    its keyinterest if there is one), and freeing all data asssociated
    with it.  If this is the last keyset for a shiftinterest, that
    shiftinterest is likewise removed, and if it was the last shift-
    interest for a kbdclient, the client will also be destroyed.

(The following procedures rely on the eventmgr interface storing its
callback procs less directly than in the interest's ClientData --
either implementing full magic dicts for events, or storing a dict in
ClientData, will suffice. But either is a change from the current code.)

ADDKEYS
	downproc upproc keymaparray shiftdict canvas focusinterest  =>  --

    Add a set of keys to be reported when canvas becomes the focus.
    The arguments have the same meaning as for newkeysuite.  

REMOVEKEYS
	keymaparray shiftdict focusinterest  =>  --

    a keyset containing keymap and associated with a shiftinterest
    whose Name is shiftdict is removed from focusinterest.  The
    shiftinterest and focusinterest are not destroyed, even if this
    action leaves them empty.

ADDKEYSUITE
	keysuite focusinterest  =>  --

    same effect as addkeys, but for data already encapsulated in a keysuite.
  
REMOVEKEYSUITE
	keysuite  =>  --

    same effect as removekeys, but for data already encapsulated in a keysuite


Those procedures provide support for independent client handling of events.
Alternatively, the client may generate an instance of ClassKeyboardMgr, and
(after having created a focusinterest and keysuites with the routines above,
use the following messages to handle events in an object-oriented fashion.
The first is sent to ClassKeyboardMgr; the rest are sent to an instance (a
keyboardmgr).

/new
	[canvas|focusinterest... ]  =>  keyboardmgr

    An event manager is forked which is listening for Focus events.  The
    argument is an array whose elements are focusinterests as constructed
    by newkbdclient, or canvases (from which focusinterests with no
    shiftinterests will be constructed).  A keyboardmgr instance is returned.

/destroy
	--  =>  --

    The process associated with keyboardmgr is killed, and all its
    data released.

/addkbdclient
	canvas|focusinterest  =>  focusinterest

    Another focus client is added to an existing keyboardmgr.
    If the argument is a focusinterest with keysets under it, they become
    active immediately.

/removekbdclient
	canvas|focusinterest  =>  --

    The focus client identified by canvas/focusinterest is destroyed;
    all data associated with it is released.

/installkeysuite
	keysuite  =>  --

    A keyset (described by keysuite) is added to an existing keyboardmgr.
    If necessary, a kbdclient corresponding to the keysuite's canvas,
    and/or a shiftinterest corresponding to its shiftdict, will be created
    to hold the keysuite's keymaparray and keyinterest.

/deletekeysuite
	keysuite  =>  --

    A keyset (described by keysuite) is removed from an existing keyboardmgr.
    If this reduces a shiftinterest and/or kbdclient to having no
    contents, they too will be destroyed.

/keysuites
	--  =>  [ keysuite... ]

    An array or keysuites is returned, which describes al the keysets
    for an existing keyboardmgr.

			Chart of Data Structures

An Instance of ClassKeyboardMgr has one instance variable:

KeyboardClients	dict[
    canvas: FocusInterest
]

FocusInterest	event(
    /Name	FocusIntDict (constant for class)
    /ShiftSets (ClientData)
		dict[ShiftDict: ShiftInterest]
)

ShiftInterest	event(
    /Name	ShiftDict
    /Action	ShiftIntDict (constant for class)
    /ShiftSet (ClientData)
		ShiftSet
)

ShiftSet	dict[
    /FocusInterest	FocusInterest
    /ShiftDict		ShiftDict
    /KeySets		dict[KeyMapArray: KeyInterest]
    /ShiftState		int
    /LockState		int
]

KeyMapArray	array[KeyMap...]

KeyInterest	event(
    /Name	KeyMap
    /Action	dict[ transition-name: proc ]
    /KeySet	KeySet
)

KeySet	dict[
    /ShiftInterest	ShiftInterest
    /FocusInterest	FocusInterest
    /KeyMaps		KeyMapArray
    /DownTransition	null|proc
    /UpTransition	null|proc
]

KeySuite	dict[
    /Canvas	canvas
    /ShiftDict		ShiftDict
    /KeyMaps		KeyMapArray
    /UpProc		null|proc
    /DownProc		null|proc
    /KeyInterest	KeyInterest		? This may be a mistake
    /ShiftInterest	ShiftInterest		? This may be a mistake
]

Background on NeWS event matching
  This section presents a quick sketch of the material in Chapter 3 of
  the NeWS Manual on how events are distributed to clients, as an aid to
  understanding the descriptions above.
  
  For an event to be delivered to a client, two things must have happened:
  - the client must have expressed an interest, and
  - the NeWS server must have determined that an event being distributed
    matched an interest expressed by the client.

  An interest is simply another event, which is passed to the expressinterest
  primitive.  Thereafter, the awaitevent primitive will block until the
  server distributes an event to the invoking process; thereupon, the
  awaitevent will return the distributed event.

  An interest will match a single distributed event if it has exactly the
  same values in its Name & Action fields.  But, more frequently, the
  interest is constructed to match any of a class of events.  This is done
  by putting an array of values to be matched in the Name and/or Action
  of the interest, or by putting a dict whose keys are the values to be
  matched in those fields.

  When an event matches an interest with a dict in its Name and/or Action,
  the value in the delivered event is a key in the dict, and it has an
  associated value.  Commonly, the value will be non-executable; in this
  case it specifies a translation -- the value from the dict replaces the
  original value in the delivered event.  This is how keycodes are translated
  to characters -- the keyinterest's Name is a keymap dict, which (typically)
  maps keycodes to characters.

  Alternatively, the value in the interest's dict may be executable.
  In this case (an "executable match"), the value in the delivered
  event is not changed; instead, the dict value is executed as the
  awaitevent returns.   The Action of a keyinterest will be such a
  dict, with client callbackprocedures defined as the value of
  /DownTransition and/or /UpTransition in it.

  Thus, when a keystroke event is matched against a keyinterest, the
  keycode in the event's Name is translated to a character by the
  match in the keymap n the interest's Name; and then the event is
  delivered to the client by its callback (as specified by the executable
  match in the Action.

