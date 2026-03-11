/* 
 *     @(#)iml_proto.h 1.8 91/06/27  
 * $@$3$N15:08:26!%$%k$O4A;z$r4^$_$^$9(J 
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
 * 5) IMM->IML IML_SEND_RESULTS (wchar_t of usr's choice)
 *    sequence 3-4-5 might be repeated until commit key is typed
 * 6) IMM<-IML IMM_LOOKUP_DONE
 * 7) IMM<-IML IMM_COMMIT
 */

#ifndef xim_imlogic_DEFINED
#define xim_imlogic_DEFINED
#ifndef Private
#define Private static
#define Public /**/
#endif  Private


/*
 * IMM to IML opcode
 */
typedef unsigned int  IML_Opcode;

#define IML_OPEN  0                /* Create a conversion context IC */
                                 /* Operand: NIL */
                                 /* return.opcode: NIL. */
                                 /* Status>0?Session ID:ERROR reason */
#define IML_CLOSE  1               /* Close the IC */
                                 /* Operand: NIL*/
                                 /* return.opcode: NIL. */
#define IML_RESET  2               /* Reset the IC */
                                 /* Operand: NIL*/
                                 /* return.opcode: NIL. */
#define IML_GET_KEY  3             /* Get a key */
                                 /* Operand: ActionKey*/
                                 /* return.opcode: KEY_INFO */
                                 /* return.operand: Keysym */
#define IML_GET_KEY_MAP  4         /* Get keymap */
                                 /* Operand: NIL*/
                                 /* List of returns and each is:  */
                                 /* return.opcode: KEY_INFO  */
                                 /* return.operand: Keysym */
#define IML_SET_KEY  5             /* Set a key */
                                 /* Operand:  */
                                 /* return.opcode: KEY_INFO */
#define IML_SET_KEY_MAP  6         /* Set keymap */
                                 /* Operand: NIL*/
                                 /* return.opcode: NIL. */

#define IML_SEND_EVENT  7          /* Send a key event */
                                 /* Operand: key_struct*/
                                 /* List of returns and each is:  */
                                 /* return.opcode:   */
                                 /* return.operand:  */

#define IML_SET_KEYBOARD_STATE  8  /* Set global keyboard state  */
                                 /* Operand: IMKeyState */
                                 /* return.opcode: NIL. */
/*#define IML_SET_CHOICE  9  	 /* Send the usr's choice to IMLogic */
                                 /* Operand: wchar_t */
                                 /* return.opcode: IMM_LOOKUP_DONE */
                                 /* return.operand: NIL */
                                 /* return.opcode: IMM_COMMIT */
                                 /* return.operand: wchar_t (usr's choice)*/
#define IML_CONVERSION_ON  10      /* Tell IMLogic I got conversion on key */
                                 /* Operand:  */
                                 /* return.opcode: IMM_SET_REGION */
                                 /* return.operand: STATUS */
                                 /* return.opcode: IMM_STATUS_OPEN */
                                 /* return.operand: NIL */
                                 /* return.opcode: IMM_STATUS_DRAW */
                                 /* return.operand: XIMStatusCBData */
	
#define IML_SEND_RESULTS  11	 /* Send a CB results */
				 /* Operand can be anything passed from IML */
				 /* return.opcode: can be anything */

#define IML_COMMIT  	12	 /* Request IM to commit intermediate text */
				 /* Operand: */
				 /* return.opcode: IMM_COMMIT */
                                 /* return.operand: multibyte string */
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
    XKeyEvent *event ;
    int length;			/* length of the keystring */
    wchar_t key_string[2];      /* size "2" is dummy, variable length */
}	key_struct ;		/* 2 sould be enough but just in case, */
				/* it increased */

/*
 * IML to IMM opcode 
 */
typedef unsigned int  IMM_Opcode ;

#define IMM_NOP                  0 /* Nop */
                                   /* operand : */
#define IMM_RESET                1 /* Reset the IC */
                                   /* operand : */
#define IMM_COMMIT               2 /* Returning a committed string */
                                   /* operand : IMM_Commit_Data */
#define IMM_CONVERSION_OFF       3 /* Conversion off */
                                   /* operand : NIL */
#define IMM_PREEDIT_START        4 /* Call the preedit_start callback */
                                   /* operand: XIMPreEditCBData */
#define IMM_PREEDIT_DRAW         5 /* Call the preedit_draw callback */
                                   /* operand : im_textinfo */
#define IMM_PREEDIT_CARET        6 /* Call the preedit_caret callback */
#define IMM_PREEDIT_DONE         7 /* Call the preedit_done call back */
                                   /* operand: NIL */
#define IMM_LOOKUP_START         8 /* Call the preedit_start callback */
                                   /* operand: XIMLookupCBData */
#define IMM_LOOKUP_DRAW          9 /* Call the lookup_draw callback */
                                   /* list of 
                                   /* operand : wchar_t *choice*/
#define IMM_LOOKUP_PROCESS      10 /* Call the lookup_process callback */
                                   /* operand : keysym */
#define IMM_LOOKUP_DONE         11 /* Call the lookup_done callback */
                                   /* operand : NIL */
#define IMM_KEY_INFO            12 /* Return the key that corresponds to */
				   /* specified function*/
                                   /* operand : */
#define IMM_PUT_QUEUE           13 /* Put the string back to X queue */
                                   /* operand : */
#define IMM_STATUS_START        14 /* Call the preedit_start callback */
                                   /* operand: XIMPreEditCBData */
#define IMM_STATUS_DRAW         15 /* Call the status_draw callback */
                                   /* operand :  XIMStatusCBData */
#define IMM_STATUS_DONE         16 /* Call the status_draw callback */
                                   /* operand : NIL */
#define IMM_AUX_START           17 /* Call the Aux_start callback */
                                   /* operand: XIMAuxCBData */
#define IMM_AUX_DRAW            18 /* Call the aux_draw callback */
                                   /* list of 
                                   /* operand : wchar_t *choice*/
#define IMM_AUX_PROCESS         19 /* Call the aux_process callback */
                                   /* operand : keysym */
#define IMM_AUX_DONE            20 /* Call the aux_done callback */

#define IMM_CB_RESULT_REQUIRED  0x80000000 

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
 * IMM_COMMIT operand
 */
        /*
         * the space of member 'string' for committed text can not
         * be used just as it is. Arbitrary length of commit string
         * is allocated dynamically, this is used only for reference
         * and terminator, i.e. NULL.
         */
/* 
 * Copied from XSunIMProt.h in 2nd generation XIM
 */
typedef struct {
    Status status ;             /* XBufferOverFlow XLookupNone XLookupChars
                                 *  XLookupKeySym XLookupBoth */
    KeySym keysym ;             /* keysym return */
    char   string[4] ;          /* 4 is dummy size. variable length */
} committed_string_t ;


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
 * some day this needs to be removed.
 */

typedef enum {
    different_transaction = 0 ,
    same_transaction = 0x1025 
} IMTransaction ;

#endif  xim_imlogic_DEFINED
