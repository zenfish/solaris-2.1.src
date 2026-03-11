/* 
 *     @(#)imlogic_protocol.h 1.9 91/03/29  
 * $@$3$N00:06:23!%$%k$O4A;z$r4^$_$^$9(J 
 * This file contains Kanji code.
 */

/*
 * Lookup choices protocol
 *
 * 0) IMM->IML IML_SEND_EVENT (to start lookup choices region)
 * 1) IMM<-IML IMM_SET_REGION
 * 2) IMM<-IML IMM_LOOKUP_DRAW
 * 3) IMM->IML IML_SEND_EVENT (whole key event)
 * 4) IMM<-IML IMM_LOOKUP_PROCESS (with keysym)
 * 5) IMM->IML IML_SET_CHOICE (wchar_t of usr's choice)
 *    sequence 3-4-5 might be repeated until commit key is typed
 * 6) IMM<-IML IMM_LOOKUP_DONE
 * 7) IMM<-IML IMM_COMMIT
 */

#ifndef xim_imlogic_DEFINED
#define xim_imlogic_DEFINED


/*
 * IMM to IML opcode
 */
typedef enum {
    IML_OPEN = 0,                /* Create a conversion context IC */
                                 /* Operand: NIL */
                                 /* return.opcode: NIL. */
                                 /* Status>0?Session ID:ERROR reason */
    IML_CLOSE = 1,               /* Close the IC */
                                 /* Operand: NIL*/
                                 /* return.opcode: NIL. */
    IML_RESET = 2,               /* Reset the IC */
                                 /* Operand: NIL*/
                                 /* return.opcode: NIL. */
    IML_GET_KEY = 3,             /* Get a key */
                                 /* Operand: ActionKey*/
                                 /* return.opcode: KEY_INFO */
                                 /* return.operand: Keysym */
    IML_GET_KEY_MAP = 4,         /* Get keymap */
                                 /* Operand: NIL*/
                                 /* List of returns and each is:  */
                                 /* return.opcode: KEY_INFO  */
                                 /* return.operand: Keysym */
    IML_SET_KEY = 5,             /* Set a key */
                                 /* Operand:  */
                                 /* return.opcode: KEY_INFO */
    IML_SET_KEY_MAP = 6,         /* Set keymap */
                                 /* Operand: NIL*/
                                 /* return.opcode: NIL. */

    IML_SEND_EVENT = 7,          /* Send a key event */
                                 /* Operand: key_struct*/
                                 /* List of returns and each is:  */
                                 /* return.opcode:   */
                                 /* return.operand:  */

    IML_SET_KEYBOARD_STATE = 8 , /* Set global keyboard state  
                                 /* Operand: IMKeyState */
                                 /* return.opcode: NIL. */
    IML_SET_CHOICE = 9 , 	 /* Send the usr's choice to IMLogic */
                                 /* Operand: wchar_t */
                                 /* return.opcode: IMM_LOOKUP_DONE */
                                 /* return.operand: NIL */
                                 /* return.opcode: IMM_COMMIT */
                                 /* return.operand: wchar_t (usr's choice)*/
    IML_CONVERSION_ON = 10,      /* Tell IMLogic I got conversion on key */
                                 /* Operand:  */
                                 /* return.opcode: IMM_SET_REGION */
                                 /* return.operand: STATUS */
                                 /* return.opcode: IMM_STATUS_OPEN */
                                 /* return.operand: NIL */
                                 /* return.opcode: IMM_STATUS_DRAW */
                                 /* return.operand: XIMStatusCBData */
	
} IML_Opcode;

/*
 * IML_SET_KEYBOARD_STATE operand
 */
typedef enum {
    MODE_SWITCH_ON = 0,
    MODE_SWITCH_OFF = 1,
} IMKeyState ;

/*
 * IML_GET_KEY operand
 */
typedef enum {
    CONVERSION_ON_KEY = 0 ,
} IML_get_key ;

/*
 * IML_GET_KEY operand
 * IML_SEND_EVENT operand
 */

typedef struct {
    KeySym key;
    wchar_t key_string[2];      /* size "2" is dummy, variable length */
}	key_struct ;		/* 1 sould be enough but just in case, */
				/* it increased */

/*
 * IML to IMM opcode 
 */
typedef enum {
    IMM_NOP = 0,                 /* Nop */
                                 /* operand : */
    IMM_RESET = 1,               /* Reset the IC */
                                 /* operand : */
    IMM_COMMIT = 2,              /* Returning a commited string */
                                 /* operand : wchar_t *comitted_string */
    IMM_CONVERSION_OFF = 3,      /* Conversion off */
                                 /* operand : NIL */
    IMM_PREEDIT_DRAW = 4,        /* Call the preedit_draw callback */
                                 /* operand : im_textinfo */
    IMM_PREEDIT_DONE = 5,	 /* Call the preedit_done call back */
    				 /* operand: NIL */
    IMM_LOOKUP_DRAW = 6,         /* Call the lookup_draw callback */
                                 /* list of 
                                 /* operand : wchar_t *choice*/
    IMM_LOOKUP_PROCESS = 7,      /* Call the lookup_process callback */
                                 /* operand : keysym */
    IMM_LOOKUP_DONE = 8,         /* Call the lookup_done callback */
                                 /* operand : NIL */
    IMM_SET_REGION = 9,          /* Set region according to operand */
                                 /* operand : */
    IMM_KEY_INFO = 10,            /* Return the key that corresponds to specified function*/
                                 /* operand : */
    IMM_PUT_QUEUE = 11,           /* Put the string back to X queue */
                                 /* operand : */
    IMM_STATUS_DRAW = 12 ,       /* Call the status_draw callback */
				 /* operand :  XIMStatusCBData */
    IMM_STATUS_DONE = 13 ,       /* Call the status_draw callback */				     		/* operand : NIL */
} IMM_Opcode;

/*
 * IMM_SET_REGION operand
 */

typedef enum {
    PREEDIT = 0,       
    LOOKUP = 1,         
    STATUS = 2,         
    AUX = 3,      	
}    IMM_Region ;

/*
 * iml_inst structure
 */
typedef struct _iml_inst {
    struct      _iml_inst        *next;
    int				size_of_operand ; 
    IMM_Opcode                  opcode;
    caddr_t                     operand;
} iml_inst;

/*
 * IMM_UPDATE_ALL_STATUS
 */

#endif  xim_imlogic_DEFINED
