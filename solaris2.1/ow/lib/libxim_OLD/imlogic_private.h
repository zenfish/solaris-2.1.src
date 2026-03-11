/* 
 *     @(#)imlogic_private.h 1.14 91/03/29  
 * $@$3$N00:06:19!%$%k$O4A;z$r4^$_$^$9(J 
 * This file contains Kanji code.
 */
#ifndef xim_imlogic_private_DEFIND
#define xim_imlogic_private_DEFIND

#define min(a,b) (((a) < (b)) ? (a) : (b))
#define max(a,b) (((a) > (b)) ? (a) : (b))

char * memalign();
char * calloc();

typedef enum 
{
    RELEASE_SLOT = 0 ,
    ALLOC_SLOT = 1 
} slot_op_t;

typedef struct _iml_inst_slot {
    struct _iml_inst_slot *next ;
    enum { FREE, BUSY } busy ; 
    int size ;
    char *ptr ;
} Iml_inst_slot_t;

#define release_slot(id) slot_manager(RELEASE_SLOT,(id))
#define alloc_slot(id,size) slot_manager(ALLOC_SLOT,(id),(size))
#define release_choices_slot(id) choices_slot_manager(RELEASE_SLOT,(id))
#define alloc_choices_slot(id,size) choices_slot_manager(ALLOC_SLOT,(id),(size))

void * slot_manager();
void * choices_slot_manager();

#define MAXSTATUS 20
#define STATUSNAMELEN 80
#define STATUSVALUELEN 80
#define STATUSSTRINGLEN 90
#define BUFSIZE 256
#define SLOTMINSIZE 64
typedef struct {
    wchar_t	name[STATUSNAMELEN];
    wchar_t	value[STATUSVALUELEN];
    wchar_t	string[STATUSSTRINGLEN];
    int		order ;
} IMStatusString ;

typedef struct {
    wchar_t	*name;
    wchar_t	*value;
    wchar_t	*string;
    int		order ;
} IMCurrentStatusString ;

typedef struct {
    wchar_t *buf ;
    int	    size ;
} IMStatusStringRemain ;

typedef struct _current_region {
    struct _current_region * next ;
    struct _current_region * prev ;    
    int region ;
}IMLregion_stack_t ;

typedef struct _IMLogic_session {
    struct _IMLogic_session *next ;
    int language_engine ;
    int session_id ;
    IMLregion_stack_t  current_region ;
    int active_regions ;
    int engine_status ;
    int PreEditTextBufferSize ;
    int PreEditAttrBufferSize ;
    int NStatusInFile ;
    int NStatus ;
    IMStatusString StatusString[MAXSTATUS] ;
    IMCurrentStatusString CurrentStatusString[MAXSTATUS] ;
    IMStatusStringRemain StatusStringRemainBuffer ;
    IMTextInfo PreEditTextInfo ;
    key_struct *k;
    Iml_inst_slot_t *slot_terminal;
    Iml_inst_slot_t *choices_slot_terminal;
    XIMChoices *choices ;
    iml_inst *remainder ;
} IMLogic_session_t;
#define DEFAULTPreEditTextBufferSize 512
#define DEFAULTPreEditAttrBufferSize 512
#define DEFAULTStatusStringRemainBufferSize 512
/*
 * for the engine_status
 */
#define CONVERSION_ON		0x00000001
#define CB_PARTIAL_UPDATE	0x00000002
#define LE_PARTIAL_UPDATE	0x00000004
#define IMPLICIT_CONVERSION_ON	0x00000008
/*
 * for the active_ regions
 */
#define PREEDIT_IS_ACTIVE	0x00000001
#define STATUS_IS_ACTIVE	0x00000002
#define LOOKUP_IS_ACTIVE	0x00000004
#define AUX_IS_ACTIVE		0x00000008

/*
 * for the remainder flag due to handle pseudo_packet in eval_it()
 */

#define PRE_EDIT_DONE_REQUIRED	0x00000001
#define STATUS_DONE_REQUIRED	0x00000002
#define STATUS_DRAW_REQUIRED	0x00000004
#define IMM_COMMIT_REQUIRED	0x00000008

/*
 * IMLogic Error Code
 */
#define IMLERR_CANNOT_OPEN (-1)
#define IMLERR_UNKNOWN_OPCODE (-2)

IMLogic_session_t *get_iml_session();

#define JLE103_STATUS_STRING_FILE "/usr/lib/mle/japanese/se/sunview/mode.dat"

#define IML_MAX_SLOT_SIZE 65535
#define IML_MIN_SLOT_SIZE 256
#endif  xim_imlogic_private_DEFINED
