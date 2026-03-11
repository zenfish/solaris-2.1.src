#ident "@(#)reffinder.c	24.20 91/12/16 LIBNUCLEUS SMI"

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


#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>  

#include <NeWS/PostScript.h>
#include <NeWS/psio.h>
#include <NeWS/input.h>
#include <NeWS/debug.h>
#include <cscript/cs_common.h>
#include <nucleus/canvas.h>
#include <nucleus/compile.h>
#include <X11/X.h>
#include <X11server/gcstruct.h>
#include <X11server/pixmap.h>
#include <X11server/windowstr.h>

/*
 *	reffinder code - reffinder is a PS debugging operator.
 *	
 *	Given an object, walks the system to find all references to it;
 *	Functions named using prefix 'rf_';
 * 	Asserts are used to catch other server bugs where we know a
 *	field should be non-null; where fields may be null, no test is done
 *      before trying to check the object because the top check function will
 *      NOOP for null_type.
 *
 *	This operator is part of the debug dict.
 *
 *	NOTE that dbx_reffinder() is the equivalent function that can be
 *	called from dbx.  Any changes to reffinder() *must* be made to
 *	dbx_reffinder().
 */

/*
 * Strings used for traceback information.
 */

#define ARR	"Array/"
#define XNFILE  "File/"
#define EV	"Event/"
#define IN	"Interest/"
#define DCT	"Dict/"
#define VMOBJ	"VM/"
#define PROC	"Process/"
#define OCV	"Orphan CV/"
#define XNCV	"Rooted CV/"
#define CSGC	"GC/"
#define XGC	"XGC/"
#define CUR	"Cursor/"

/* ARR parts */
#define AITEM	"ITEM %d: "

/* XNFILE parts */
#define FNAME	"FNAME: "
#define XSTR    "XSTR: "
#define TOK	"TOK: "

/* EV/IN parts */
#define ACT	"Action: "
#define CV	"Canvas: "
#define CDATA	"ClientData: "
#define INT	"Interest: "
#define KEYA	"KeyState: "
#define NAME	"Name: "
#define EPROC	"Process: "
#define RMATCH  "RUNNABLEMATCH: "
#define IDICT   "INSTANCEDICT: "

/* DCT parts */
#define DVALUE	"VALUE %d: "

/* VMOBJ parts */
#define VNAME	"NAME: "

/* PROC parts */
#define PNAME	"ProcessName: "
#define PRIVM	"PrivateVM: "
#define CURVM	"CurrentVM: "
#define SLOG	"SAVELOG: "
#define PRNT	"Stdout: "
#define DIAG	"Stderr: "
#define EDICT	"errordict: "
#define DERR	"$error: "
#define ODICT	"OverrideDict: "
#define GSTATE	"GraphicsState: "
#define OSTACK	"OperandStack %d: "
#define ESTACK	"ExecutionStack %d: "
#define SENDC	"SEND CONTEXT %d: "
#define OB1	"OB1: "
#define OB2	"OB2: "
#define OB3	"OB3: "
#define OB4	"OB4: "
#define DSTACK	"DictionaryStack %d: "
#define EQ	"EventQueue: "
#define ILIST	"Interests: "
#define TMVAL	"TerminalValue: "
/* IDICT */

/* OCV parts */
#define CMAP	"Colormap: "
#define VIS	"Visual: "
/* IDICT */

/* breakpoint database parts */
# define PBKPT	"Proc Bkpt %d: "
# define EBKPT	"Error Bkpt %d: "

#define EXEE	"Execee: "
#define LEX	"LastExecuted: "
#define PAR	"Parent "
#define GCSV	"Saved "				/* saved GC */
#define IMAGE	"Image "				/* cursor fields: psfont */
#define MASK	"Mask "					/* and font */
#define BCKTILE	"BckgrdTile: "
#define BORTILE	"BrdrTile: "
#define TILE	"Tile: "
#define STIP	"Stipple: "

#define FORALL	"ETYPE:Forall/Forall: "
#define FAEX	"ETYPE:Forall/Executed: "
#define MON	"ETYPE:Monitor/Monitor: "
#define MONEX	"ETYPE:Monitor/Executed: "
#define BUILD	"ETYPE:BImage/Image: "
#define BUILDEX	"ETYPE:BImage/Executed: "
#define EXEC	"ETYPE:Gen/Executed: "

struct rf_data {

    int onlyhard;				/* only print out hard refs */
    REF target_ref;				/* object we're looking for */
    PSFILE *fd;					/* Output stream */

    /* function calling table */
    int (*check_type[maximum_type])(struct rf_data *, REF);

/*
 * The hash table holds objects we've checked.  Table is alloc'ed during 
 * initialization so if we overflow, we can make a bigger one.
 */
#define	INIT_TBL_SIZE 5000
    int tblentries;
    REF *rf_hashtbl;

#define TB_SIZE 300
    char *tb[TB_SIZE];				/* traceback stack */
    short tix;					/* index into traceback stack */

#define HP_SIZE 100
    struct execution_environment *hold_proc[HP_SIZE]; /* process stack */
    short pix;					/* index into process stack */

#define HD_SIZE 100
    DICT *hold_dict[HD_SIZE];			/* dictionary stack */
    short dix;					/* index into dictionary stack */

    int totalcount;				/* tally of total refs found */
    int softcount;				/* tally of soft refs found */
};


/*
 * Macro definitions - for pushing and popping information on and off
 * the stacks ...
 */

#define PUSH(str) { 			\
    assert(rd->tix < TB_SIZE);		\
    rd->tb[rd->tix] = str;		\
    rd->tix++;				\
}

#define POP {				\
    assert(rd->tix > 0);		\
    rd->tix--;				\
}

#define PUSH_PROC(proc) { 		\
    assert(rd->pix < HP_SIZE);		\
    rd->hold_proc[rd->pix] = proc;	\
    rd->pix++;				\
}

#define POP_PROC {			\
    assert(rd->tix > 0);		\
    rd->pix--;				\
}

#define PUSH_DICT(dict) { 		\
    assert(rd->dix < HD_SIZE);		\
    rd->hold_dict[rd->dix] = dict;	\
    rd->dix++;				\
}

#define POP_DICT {			\
    assert(rd->dix > 0);		\
    rd->dix--;				\
}


REF SYSREF;


/*
 * Found a reference to the target object.  Print information about the
 * object holding the reference and the traceback.  Test the ref that
 * matches the target to see if the ref is hard or soft.
 */
static void
found_ref(struct rf_data *rd, REF target, REF holder)
{
    register i;
    struct object holdobj;

    if (equal_ref(holder, NULLREF))
	return;

    if (rd->onlyhard && target.soft)
	return;

    psio_fprintf(rd->fd, "\nRF: ");
    if (equal_ref(holder, SYSREF)) {
        psio_fprintf(rd->fd, "SYSTEM");
    } else {
        set_object_from_ref(&holdobj, holder);
        if (is_array_type(holder.type)) {
            holdobj.value.substring.start = 0;
            holdobj.value.substring.length =
                corpus_of(holder)->corpus.array.size;
        }
        decode_object(rd->fd, holdobj, 2);
    }

    rd->totalcount++;
    if (target.soft) {
	rd->softcount++;
        psio_fprintf(rd->fd, "\nholds a SOFT ref.\n");
    } else
        psio_fprintf(rd->fd, "\nholds a HARD ref.\n");

    psio_fprintf(rd->fd, "\nRF: Traceback:\n"); 

    for (i = 0; i < rd->tix; i++) {
	psio_fprintf(rd->fd, "%s", rd->tb[i]);
    }

    if ((rd->pix > 0) && (rd->hold_proc[rd->pix-1])
            && ((int)holder.type != (int)process_type)) {
        psio_fprintf(rd->fd, "\nRF: Current process:\n");
	set_typed_entity_object(&holdobj, process_type,
            rd->hold_proc[rd->pix-1]);
	decode_object(rd->fd, holdobj, 2);
    }

    if ((rd->dix > 0) && (rd->hold_dict[rd->dix-1])
            && ((int)holder.type != (int)dictionary_type)) {
        psio_fprintf(rd->fd, "\nRF: Current dictionary:\n");
	set_typed_entity_object(&holdobj, dictionary_type,
            rd->hold_dict[rd->dix-1]);
	decode_object(rd->fd, holdobj, 2);
    }

    psio_fprintf(rd->fd, "\n");
}

/*
 * See if the specified ref is in the table.
 * Return 0 if we find it, -1 otherwise.
 */
static int
find_ref_in_table(struct rf_data *rd, REF ref)
{
    register int hval,			/* hash value - hash on entity addr */
		 i;
    register ENTITY *eaddr;		/* entity referenced by ref */

    eaddr = entity_addr(ref);

    if (eaddr != 0) {
	i = hval = (unsigned int)eaddr % rd->tblentries;
	while (1) {
	    if (equal_ref(ref, rd->rf_hashtbl[hval])) {
		return 0;		/* found it */
	    }
	    if (++hval >= rd->tblentries)
		hval = 0;
	    if (hval == i) {		/* not in table */
		return -1;
	    }

	}
    } else
	return -1;
}

/*
 * Put the specified ref in the table.  If the hash entry is full, 
 * increment the hash value and try to find an empty slot.  If the 
 * table is full, allocate a new one that's twice as big.  Rehash 
 * all the old entries to initialize the new table. 
 */
static int
put_ref_in_table(struct rf_data *rd, REF ref)
{

    register int hval,			/* hash value - hash on entity addr */
		 i;
    register ENTITY *eaddr;		/* entity referenced by ref */

    eaddr = entity_addr(ref);

    if (eaddr != 0) {
	i = hval = (unsigned int)eaddr % rd->tblentries; 
	while (1) {
	    if (is_ref_zero(rd->rf_hashtbl[hval])) {
		rd->rf_hashtbl[hval] = ref;
	 	break;
	    }
	    if (++hval >= rd->tblentries)	/* collision - increment hval */
		hval = 0;
	    if (hval == i) {		/* table full - alloc bigger one */
    		register REF *rf_hashtbltmp;		
		register j;

		rd->tblentries = rd->tblentries * 2;
		rf_hashtbltmp = rd->rf_hashtbl;
		rd->rf_hashtbl = (REF *) 
			palloc(NO_POOL, (rd->tblentries*sizeof(REF)));
		if (rd->rf_hashtbl == NULL) {
		    psio_fprintf(rd->fd,
			"RF: Can't reallocate memory for hash table.  Good-bye.\n");
		    pfree(rf_hashtbltmp);
	 	    return -1;
		}
		memset((char *)rd->rf_hashtbl, 0, (rd->tblentries*sizeof(REF)));
		for (j = 0; j < rd->tblentries/2; j++) {
		    if (put_ref_in_table(rd, rf_hashtbltmp[j]) == -1)
			return -1;
		}
		pfree(rf_hashtbltmp);
	   	break;
	    }
	}
	return 0;
    } else
	return -1;
}

/*
 * Check a ref against the target.  Check that it's a counted type since 
 * we can come in here from anywhere.  If the given ref matches the target,
 * log it.  If the ref is not in the table (hasn't been checked), put it
 * in the table and then check it.  Since checking the object can result in 
 * checking other things that could reference this one again, the object 
 * *must* be put in the table before checking it.
 */
static int
rf_check(struct rf_data *rd, REF check, REF holdref)
{
    assert(check.type >= 0 && check.type < maximum_type);

    if (check.type < REFCOUNTED_TYPE || check.type >= maximum_type)
        return 0;

    if (get_type(&check) != (entity_addr(check))->type) {
        register int i;

        psio_fprintf(rd->fd, "\nRF: error: ref/entity type mismatch: %d/%d",
            check.type, (entity_addr(check))->type);

        psio_fprintf(rd->fd, "\nRF: this branch of the traversal ends here:\n");

        for (i = 0; i < rd->tix; i++) {
            psio_fprintf(rd->fd, "%s", rd->tb[i]);
        }

        psio_fprintf(rd->fd, "\n");

        return 0;
    }

    if (equal_ref(check, rd->target_ref))
        found_ref(rd, check, holdref);

    if (find_ref_in_table(rd, check) == -1) {
        if (put_ref_in_table(rd, check) == -1)
            return -1;

        return rd->check_type[check.type](rd, check);
    }

    return 0;
}

/*
 * Check the contents of a PS array.
 */
static int
rf_array_chk(struct rf_data *rd, REF ref)
{
    REF hold_ref;
    register struct corpus *aptr;
    register int i;
    char tstr[40];

    PUSH(ARR)

    hold_ref = ref;
    aptr = corpus_of(hold_ref);

    if (!ispacked_array_corpus(aptr)) {
	register int n = aptr->corpus.array.size;
        for (i = 0; i < n; i++) {
	    sprintf(tstr, AITEM, i);
	    PUSH(tstr)

	    if (rf_check(rd, getref(&aptr->corpus.array.objects[i]), hold_ref) == -1)
	        return -1;

	    POP	/* (tstr) */
        }
    } else {
	register unsigned char *ip;
	struct object arrobj;

	ip = (unsigned char *) aptr->corpus.array.objects;
        i = 0;

        while (TRUE) {
	    switch (*ip) {
            case packed_terminator:
                goto done;
            case packed_executable_name:
            case packed_name:
                ip += (1 + sizeof_packed_addr);
                break;
            case unpacked_object:
                sprintf(tstr, AITEM, i); 
                PUSH(tstr)

                unpack_object(&arrobj, ip+1);
                if (rf_check(rd, getref(&arrobj), hold_ref) == -1)
                    return -1;

                POP /* (tstr) */

                ip += (1 + sizeof_packed_object);
                break;
            default:
                if (unpacked_objects[*ip].type == maximum_type) {
                    ip++;
                    continue;
                }
                ip++;
                break;
            }
            i++;
        }
done:;
    }

    assert(instancedict_of(aptr) == NULL);

    POP	/* (ARR) */

    return 0;
}

/*
 * Check the contents of a file.
 */
static int
rf_file_chk(struct rf_data *rd, REF ref)
{
    REF hold_ref;
    register struct corpus *fptr;
    int i;

    PUSH(XNFILE)

    hold_ref = ref;
    fptr = corpus_of(hold_ref);

    PUSH(FNAME)
    if (rf_check(rd, getref(&fptr->corpus.file.fname), hold_ref) == -1)
        return -1;
    POP /* (FNAME) */

    PUSH(XSTR)
    if (rf_check(rd, getref(&fptr->corpus.file.xstr), hold_ref) == -1)
        return -1;
    POP /* (XSTR) */

    PUSH(TOK)     
    for (i = 0; i < fptr->corpus.file.ntok; i++) {
        if (rf_check(rd, getref(&fptr->corpus.file.tok[i]), hold_ref) == -1)
            return -1;
    }
    POP /* (TOK) */

    assert(instancedict_of(fptr) == NULL);

    POP /* (XNFILE) */

    return 0;

}

/*
 * Check the contents of an event.  If it is an interest, skip inter, 
 * canvas and process fields - they aren't counted refs in this case.
 */  
static int
rf_event_chk(struct rf_data *rd, REF ref)
{
    REF hold_ref;
    register struct corpus *eptr;

    hold_ref = ref;
    eptr = corpus_of(hold_ref);

    if (eptr->corpus.event.is_interest == 0)
        PUSH(EV)
    else
	PUSH(IN)

    PUSH(ACT)
    if (rf_check(rd, getref(&eptr->corpus.event.action), hold_ref) == -1)
	return -1;
    POP	/* (ACT) */

    PUSH(CV)
    if (rf_check(rd, getref(&eptr->corpus.event.canvas), hold_ref) == -1)
	return -1;
    POP	/* (CV) */

    PUSH(CDATA)
    if (rf_check(rd, getref(&eptr->corpus.event.client_data), hold_ref) == -1)
	return -1;
    POP	/* (CDATA) */

    if (eptr->corpus.event.is_interest == 0) {
	PUSH(INT)
        if (rf_check(rd, eptr->corpus.event.inter, hold_ref) == -1)
	    return -1;
	POP /* (INT) */
    }

    PUSH(KEYA)
    if (equal_ref(eptr->corpus.event.kstate, rd->target_ref))
        found_ref(rd, eptr->corpus.event.kstate, hold_ref);
    POP /* (KEYA) */

    PUSH(NAME)
    if (rf_check(rd, getref(&eptr->corpus.event.name), hold_ref) == -1)
	return -1;
    POP	/* (NAME) */

    if (eptr->corpus.event.is_interest == 0) {
        PUSH(EPROC)
 	if (rf_check(rd, eptr->corpus.event.process, hold_ref) == -1)
	    return -1;
        POP /* EPROC */
    }

    if (eptr->corpus.event.is_interest == 0) {
	PUSH(RMATCH)
        if (rf_check(rd, getref(&eptr->corpus.event.runnable_match), hold_ref) == -1)
            return -1;
        POP /* (RMATCH) */
    }

    if (instancedict_of(eptr)) {
        REF iref;

        PUSH(IDICT)
        assign_ref(iref, instancedict_of(eptr));
        if (rf_check(rd, iref, hold_ref) == -1)
            return -1;
        POP /* (IDICT) */
    }

    POP	/* (EV)/(IN) */

    return 0;
}

/*
 * Check the contents of a dictionary.
 */
static int
rf_dictionary_chk(struct rf_data *rd, REF ref)
{
    REF	hold_ref;
    register DICT *dptr;
    register int j;
    DictEnumState es;
    struct object key;
    struct object value;
    char tstr[255], key_str[255];
    struct name_data *kwd;
    register PSFILE *str_file;

    PUSH(DCT)

    hold_ref = ref;
    dptr = dict_of(hold_ref);

    PUSH_DICT(dptr)

    es = DictEnumInit(dptr);

    for (j=0; DictEnumNext(&key, &value, &es); ++j) {
        str_file = psio_sopen((unsigned char *) key_str, sizeof(key_str), "w");
	decode_object(str_file, key, 0);
	if (psio_availoutputbytes(str_file) < 0) 
	  key_str[sizeof(key_str) - 1] = '\0';
	else
	  key_str[psio_bytesoutput(str_file)] = '\0';
	psio_close(str_file);

	sprintf(tstr, "KEY #%d (%s): ", j, key_str);

        PUSH(tstr);
        if (rf_check(rd, getref(&key), hold_ref) == -1)
            return -1;
        POP; /* (tstr) */

	sprintf(tstr, "KEY #%d (%s): VALUE: ", j, key_str);

        PUSH(tstr);
        if (rf_check(rd, getref(&value), hold_ref) == -1)
            return -1;
        POP; /* (tstr) */
    }

    assert(instancedict_of(dptr) == NULL);

    POP_DICT

    POP	/* (DCT) */

    return 0;
}

/*
 * Check the contents of a vm object.
 */
static int
rf_vm_chk(struct rf_data *rd, REF ref)
{
    REF hold_ref;
    register struct corpus *vptr;

    hold_ref = ref;
    vptr = corpus_of(hold_ref);

    PUSH(VMOBJ)

    PUSH(VNAME)
    if (rf_check(rd, getref(&vptr->corpus.vm.vm_name), hold_ref) == -1)
        return -1;
    POP /* VNAME */

    assert(instancedict_of(vptr) == NULL);

    POP /* (VMOBJ) */

    return 0;
}

/*
 * Check the contents of a process.  NOOP for a dead process.  For
 * a zombie, only check the terminal_value.  For all other states,
 * go through the process (skip the terminal_value).
 */
static int
rf_process_chk(struct rf_data *rd, REF ref)
{
    return 0;
}

/*
 * Check the contents of an orphan_canvas.  Don't assume valid screene
 * pointer - they may not be there for some NeWS orphans.  This may
 * or may not be a bug. :-)
 */
static int
rf_orphan_canvas_chk(struct rf_data *rd, REF ref)
{
    REF hold_ref;
    register struct orphan_canvas *ocptr;
    register int i, j;
    register REF *refptr;

    PUSH(OCV)

    hold_ref = ref;
    ocptr = (struct orphan_canvas *)(entity_addr(hold_ref));

    PUSH(CMAP)
    /* REMIND: colormap */
    POP /* CMAP */

    PUSH(VIS)
    /* REMIND: pVisual */
    POP /* VIS */

    if (instancedict_of(ocptr)) {
        REF iref;

        PUSH(IDICT)
        assign_ref(iref, instancedict_of(ocptr));
        if (rf_check(rd, iref, hold_ref) == -1)
            return -1;
        POP /* (IDICT) */
    }

    POP	/* (OCV) */

    return 0;
}

/*
 * Check the contents of an xn_canvas.
 * Don't check instance dict - that was done in rf_orphan_canvas_chk();
 */
static int
rf_xn_canvas_chk(struct rf_data *rd, REF ref)
{
    REF hold_ref;
    register struct xn_canvas *cptr;

    PUSH(XNCV)

    hold_ref = ref;
    if (rf_orphan_canvas_chk(rd, hold_ref) == -1)
	return -1;

    cptr = (struct xn_canvas *)(entity_addr(hold_ref));

    /* 
     * Don't check topchild, next, prev, opaqueparent - they're uncounted.
     * DO check the parent - it's counted.  Root's parent is null, but
     * rf_check() NOOPs on null_type, so don't test before calling.
     */
    PUSH(PAR)
    if (rf_check(rd, cptr->parent, hold_ref) == -1)
        return -1;
    POP	/* (PAR) */

    if (rf_check(rd, cptr->cursor, hold_ref) == -1)
        return -1;
    /*
     * Special refs used for these tiles sometimes.  Have null_type
     * and constant in entity offset.  rf_check() will NOOP because
     * of null_type, so don't bother to check here.
     */
    if (cptr->bgState == BackgroundPixmap)	{
        PUSH(BCKTILE)
    	if (rf_check(rd, cptr->background.pixmap, hold_ref) == -1)
	    return -1;
    	POP	/* (BCKTILE) */
    }
    if (cptr->borderIsPixel == FALSE)	{
	PUSH(BORTILE)
	if (rf_check(rd, cptr->border.pixmap, hold_ref) == -1)
	    return -1;
	POP	/* (BORTILE) */
    }

    POP	/* (XNCV) */
    return 0;
}

/*
 * Check the contents of a cscript GC.
 */
static int
rf_cs_gc_chk(struct rf_data *rd, REF ref) 
{

    REF	tmpref, hold_ref;
    register struct graphics_context *gcptr;

    PUSH(CSGC);

    hold_ref = ref;
    gcptr = (struct graphics_context *)(entity_addr(hold_ref));

    assert(!is_ref_zero(gcptr->canvas));
    if (rf_check(rd, gcptr->canvas, hold_ref) == -1)
	return -1;

    /* the ref for the font can be null i.e. invalid font */
    if (!is_ref_zero(gcptr->font)) {
    		if (rf_check(rd, gcptr->font, hold_ref) == -1)
			return -1;
    }

    if (rf_check(rd, gcptr->transfers, hold_ref) == -1)
        return -1;

    if (rf_check(rd, gcptr->halftone, hold_ref) == -1)
        return -1;
    /*
     * Walk the list of saved GCs.
     */
    PUSH(GCSV)
    gcptr = gcptr->gsaved;
    while (gcptr) {
	assign_ref(tmpref, gcptr);
	if (rf_check(rd, tmpref, hold_ref) == -1)
	    return -1;
	gcptr = gcptr->gsaved;
    }
    POP	/* (GCSV) */

    if (instancedict_of(entity_addr(hold_ref))) {
        REF iref;

        PUSH(IDICT)
        assign_ref(iref, instancedict_of(entity_addr(hold_ref)));
        if (rf_check(rd, iref, hold_ref) == -1)
                return -1;
        POP     /* (IDICT) */
    }

    POP	/* (CSGC) */
    return 0;
}

/*
 * Check the contents of an X GC.
 */
static int
rf_x_gc_chk(struct rf_data *rd, REF ref)
{

    REF	tmpref, hold_ref;
    register GCPtr gcptr;
    register struct graphics_context *gctmp;

    PUSH(XGC);

    hold_ref = ref;
    gcptr = (GCPtr)(entity_addr(hold_ref));

    assert(!is_ref_zero(gcptr->font));
    if (rf_check(rd, gcptr->font, hold_ref) == -1)
	return -1;

    if (rf_check(rd, gcptr->transfers, hold_ref) == -1)
        return -1;

    if (rf_check(rd, gcptr->halftone, hold_ref) == -1)
        return -1;

    if (!gcptr->tileIsPixel) {
        PUSH(TILE)
        if (rf_check(rd, gcptr->tile.pixmap, hold_ref) == -1)
            return -1;
        POP /* (TILE) */
    }

    assert(!is_ref_zero(gcptr->stipple));
    PUSH(STIP)
    if (rf_check(rd, gcptr->stipple, hold_ref) == -1)
	return -1;
    POP	/* (STIP) */

    /*
     * Walk the list of saved GCs.
     */
    PUSH(GCSV)
    gctmp = gcptr->gsaved;
    while (gctmp) {
	assign_ref(tmpref, gctmp);
	if (rf_check(rd, tmpref, hold_ref) == -1)
	    return -1;
	gctmp = gctmp->gsaved;
    }
    POP	/* (GCSV) */

    if (instancedict_of(entity_addr(hold_ref))) {
        REF iref;

        PUSH(IDICT)
        assign_ref(iref, instancedict_of(entity_addr(hold_ref)));
        if (rf_check(rd, iref, hold_ref) == -1)
                return -1;
        POP     /* (IDICT) */
    }

    POP	/* (XGC) */
    return 0;
}

/*
 * Check the contents of a cursor.
 */
static int
rf_cursor_chk(struct rf_data *rd, REF ref)
{

    REF	   hold_ref;
    register struct cs_cursor *cptr;

    PUSH(CUR)

    hold_ref = ref;
    cptr = (struct cs_cursor *)(entity_addr(hold_ref));

    /* 
     * Fields may not be set - cursor could be raster cursor.
     * Test if font field is ref we're looking for but don't 
     * check the font since they don't reference anything counted.
     */
    PUSH(IMAGE)
    if (rf_check(rd, cptr->image.psfont, hold_ref) == -1)
	return -1;
    if (equal_ref(cptr->image.font, rd->target_ref))
	found_ref(rd, cptr->image.font, hold_ref);
    POP	/* (IMAGE) */
    PUSH(MASK)
    if (rf_check(rd, cptr->mask.psfont, hold_ref) == -1)
	return -1;
    if (equal_ref(cptr->mask.font, rd->target_ref))
	found_ref(rd, cptr->mask.font, hold_ref);
    POP	/* (MASK) */

    if (instancedict_of(cptr)) {
        REF iref;

        PUSH(IDICT)
        assign_ref(iref, instancedict_of(cptr));
        if (rf_check(rd, iref, hold_ref) == -1)
                return -1;
        POP     /* (IDICT) */
    }

    POP	/* (CUR) */
    return 0;
}

/*
 * Types using this function are either not counted types, don't contain
 * references to anything counted or are temporarily stubbed because 
 * refcounting on the type is not yet implemented.
 */
static int
rf_nochk(struct rf_data *rd, REF ref)
{
    return 0;
}

/* walk one process */
static int
check_process(struct rf_data *rd, struct execution_environment *proc)
{
    REF hold_ref;
    register int i;
    REF startref, evref;
    register struct object *os;
    register struct estack_ent *es;
    register struct estack_ent *est;
    register struct dstack_ent *ds;

    assign_ref(hold_ref, proc);

    if (proc->process_state == dead_process)
        return 0;

    PUSH(PROC)

    PUSH_PROC(proc)

    PUSH(PNAME)
    if (rf_check(rd, getref(&proc->process_name), hold_ref) == -1)
        return -1;
    POP /* (PNAME) */

    PUSH(PRNT)
    if (rf_check(rd, proc->psstdout, hold_ref) == -1)
        return -1;
    POP	/* (PRNT) */

    PUSH(DIAG)
    if (rf_check(rd, proc->psstderr, hold_ref) == -1)
        return -1;
    POP	/* (DIAG) */

    PUSH(PRIVM)
    if (rf_check(rd, proc->privatevm, hold_ref) == -1)
        return -1;
    POP /* (PRIVM) */

    PUSH(CURVM)
    if (rf_check(rd, proc->currentvm, hold_ref) == -1)
        return -1;
    POP /* (CURVM) */

    PUSH(EDICT)
    if (rf_check(rd, proc->errordict, hold_ref) == -1)
        return -1;
    POP /* EDICT */

    PUSH(DERR)
    if (rf_check(rd, proc->dollar_error, hold_ref) == -1)
        return -1;
    POP /* DERR */

    PUSH(ODICT)
    if (rf_check(rd, proc->override_dict, hold_ref) == -1)
        return -1;
    POP /* ODICT */

    PUSH(GSTATE)
    if (rf_check(rd, proc->gontext, hold_ref) == -1)
        return -1;
    POP /* GSTATE */

    PUSH(SLOG)
    /* REMIND: savelog */
    POP /* SLOG */

    for (os = proc->ostack_base, i = 0; os < proc->ostack_ptr; os++, i++) {
        char tstr[40];

        sprintf(tstr, OSTACK, i);
        PUSH(tstr)

        if (rf_check(rd, getref(os), hold_ref) == -1)
            return -1;

        POP /* (tstr) */
    }

    est = (proc == current_process) ? proc->estack_ptr+1 : proc->estack_ptr;
    for (es = proc->estack_base, i = 0; es < est; es++, i++) {
        char tstr[40];

        sprintf(tstr, ESTACK, i);
        PUSH(tstr)

        if (es->p == send_cont && es->cnt == 3) {
            struct dstack_ent *ds = es->ob1.value.obptr;
            int cnt;

            for (cnt = 0; cnt < es->ob2.value.integer; cnt++) {
                char buff[64];

                sprintf(buff, SENDC, cnt);
                PUSH(buff)

                if (rf_check(rd, ds[cnt].dict, hold_ref) == -1)
                    return -1;

                POP /* buff */
            }
        } else switch (es->cnt) {
        case 4:
            PUSH(OB4)
            if (rf_check(rd, getref(&es->ob4), hold_ref) == -1)
                return -1;
            POP /* OB4 */
        case 3:
            PUSH(OB3)
            if (rf_check(rd, getref(&es->ob3), hold_ref) == -1)
                return -1;
            POP /* OB3 */
        case 2:
            PUSH(OB2)
            if (rf_check(rd, getref(&es->ob2), hold_ref) == -1)
                return -1;
            POP /* OB3 */
        case 1:
            PUSH(OB1)
            if (rf_check(rd, getref(&es->ob1), hold_ref) == -1)
                return -1;
            POP /* OB1 */
        default:
            break;
        }

	POP /* (tstr) */
    }

    for (ds = proc->dstack_base, i = 0; ds < proc->dstack_ptr; ds++, i++) {
        char tstr[40];

        sprintf(tstr, DSTACK, i);
        PUSH(tstr)

        if (rf_check(rd, ds->dict, hold_ref) == -1)
            return -1;

        POP /* (tstr) */
    }

    PUSH(EQ)
    startref = proc->eq_head;
    for (i = 0; i < 2; i++) {
        if (rf_check(rd, startref, hold_ref) == -1)
            return -1;

        for (evref = startref; !is_ref_zero(evref); 
                evref = corpus_of(evref)->corpus.event.next) {
            if (rf_check(rd, corpus_of(evref)->corpus.event.next, hold_ref) == -1)
                return -1;
        }

        if (i == 0) {
            POP /* (EQ) */
            PUSH(ILIST)
            startref = proc->interests;
        } else {
            POP /* (ILIST) */
        }
    }

    PUSH(TMVAL)
    if (rf_check(rd, getref(&proc->terminal_value), hold_ref) == -1)
        return -1;
    POP /* (TMVAL) */

    if (instancedict_of(proc)) {
        REF iref;

        PUSH(IDICT)
        assign_ref(iref, instancedict_of(proc));
        if (rf_check(rd, iref, hold_ref) == -1)
            return -1;
        POP /* (IDICT) */
    }

    POP_PROC

    POP /* (PROC) */

    return 0;
}

/*
 * Walk the canvas hierarchy.
 */
static int
walk_cv_tree(struct rf_data *rd, REF cvref)
{
    REF	childref;

    /* Check this canvas */
    if (rf_check(rd, cvref, NULLREF) == -1)
	return -1; 

    /* Get its top child and walk that tree. */
    childref = cs_topchild(cvref);
    while (!is_ref_zero(childref)) {
	if (walk_cv_tree(rd, childref) == -1)
	    return -1;
	childref = cs_prev(childref);
    }
    return 0;
}


static int
walk_bkpt_db(struct rf_data *rd)
{
    register int i;
    char tstr[40];

    for (i=0; i<proc_bkpts_used; i++) {
	sprintf(tstr, PBKPT, i);
        PUSH(tstr)
        if (rf_check(rd, getref(&proc_bkpts[i].obj), SYSREF) == -1)
            return -1;
        POP /* (tstr) */
    }

    for (i=0; i<error_bkpts_used; i++) {
	sprintf(tstr, EBKPT, i);
        PUSH(tstr)
        if (rf_check(rd, getref(&error_bkpts[i].obj), SYSREF) == -1)
            return -1;
        POP /* (tstr) */
    }

    return 0;
}


/*
 * Initialize information: index into traceback table; function
 * call table; hash table (alloc memory for it).
 */
static int
init_rf(struct rf_data *rd)
{
    int i;

    rd->tix = 0;			/* index into traceback stack */
    rd->pix = 0;			/* index into process stack */
    rd->dix = 0;			/* index into dictionary stack */

    rd->totalcount = 0;			/* tally of total refs found */
    rd->softcount = 0;			/* tally of soft refs found */

    /* Function call table */

    for (i = 0; i < maximum_type; i++) {
	rd->check_type[i] = rf_nochk;
    }

    /* monitor_type */
    /* opaque_type */
    /* shape_type */
    rd->check_type[array_type] = rf_array_chk;
    rd->check_type[array_readonly_type] = rf_array_chk;
    rd->check_type[array_executeonly_type] = rf_array_chk;
    rd->check_type[array_noaccess_type] = rf_array_chk;
    rd->check_type[packedarray_type] = rf_array_chk;
    rd->check_type[packedarray_readonly_type] = rf_array_chk;
    rd->check_type[packedarray_executeonly_type] = rf_array_chk;
    rd->check_type[packedarray_noaccess_type] = rf_array_chk;
    rd->check_type[file_type] = rf_file_chk;
    rd->check_type[file_readonly_type] = rf_file_chk;
    rd->check_type[file_executeonly_type] = rf_file_chk;
    rd->check_type[file_noaccess_type] = rf_file_chk;
    /* string_type */
    /* string_readonly_type */
    /* string_executeonly_type */
    /* string_noaccess_type */
    /* environ_type */
    rd->check_type[event_type] = rf_event_chk;
    rd->check_type[dictionary_type] = rf_dictionary_chk;
    rd->check_type[vm_type] = rf_vm_chk;

    rd->check_type[process_type] = rf_process_chk;
    /* x_interest_type */
    /* visual_type */
    /* colormap_type */

    rd->check_type[orphan_canvas_type] = rf_orphan_canvas_chk;
    rd->check_type[xn_canvas_type] = rf_xn_canvas_chk;
    rd->check_type[cs_gc_type] = rf_cs_gc_chk;
    rd->check_type[x_gc_type] = rf_x_gc_chk;

    rd->check_type[cursor_type] = rf_cursor_chk;
    /* psfont_type */
    /* cs_color_cube_type */

    /* cs_font_type */
    /* cs_fontfamily_type */
    /* cs_transfers_type */
    /* cs_halftone_type */

    /* Alloc memory for the hash table. */

    rd->tblentries = INIT_TBL_SIZE;

    rd->rf_hashtbl = (REF *) palloc(NO_POOL, (rd->tblentries*sizeof(REF)));
    if (rd->rf_hashtbl == NULL)
	return -1;

    memset((char *)rd->rf_hashtbl, 0, (rd->tblentries*sizeof(REF)));
    return 0;
}

static void
cleanup_rf(struct rf_data *rd)
{
    if (rd->rf_hashtbl != NULL) {
        pfree(rd->rf_hashtbl);
        rd->rf_hashtbl = NULL;
    }
}

/*
 * Walk the system and find all references to the object represented
 * by 'target_ref'.  This is the core processing of reffinder - it
 * is called by reffinder() and dbx_reffinder().
 *
 * Note that the hash table is not freed if we exit early due to an
 * error code received from another function.  This is ok because
 * the only reason for an error returned to here is being out of 
 * memory and the bottom routine that discovered the problem took
 * care of cleanup.
 */
static void
do_checking(struct rf_data *rd)
{
    ENTITY *chkent;
    REF chkref;
    register struct execution_environment *walk_proc;

    chkent = entity_addr(rd->target_ref);

    psio_fprintf(rd->fd, "RF: Walk the systemdict.\n");

    assign_ref(chkref, system_dictionary);
    incref(chkref);
    if (rf_check(rd, chkref, SYSREF) == -1) {
        decref(chkref);
        return;
    }
    decref(chkref);

    psio_fprintf(rd->fd, "RF: Walk the process list.\n");

    walk_proc = pq_head(all_processes);
    while (walk_proc != NULL) {
        psio_fprintf(rd->fd, "RF: Check process.\n");
        if (check_process(rd, walk_proc) == -1)
	    return;
        walk_proc = pq_next(walk_proc,allq);
    }

    psio_fprintf(rd->fd, "RF: Walk the canvas hierarchy.\n");

    chkref = global_root();
    if (walk_cv_tree(rd, chkref) == -1)
	return;

    psio_fprintf(rd->fd, "RF: Walk the breakpoint database.\n");

    if (walk_bkpt_db(rd) == -1)
	return;

#ifndef NEWS_ONLY
    psio_fprintf(rd->fd, "RF: Walk the X resource data base.\n");

    {
	int total = 0, soft = 0;
	/* walk function elsewhere because of private data */
        walk_x_resources(rd->target_ref, &total, &soft); 
	if (total) {
       	    psio_fprintf(rd->fd, "X resource data base holds %d SOFT ref%s.\n",
				soft, ((soft == 1)? "" : "s"));
       	    psio_fprintf(rd->fd, "X resource data base holds %d HARD ref%s.\n",
				total - soft, ((total-soft == 1)? "" : "s"));
	    if (rd->onlyhard) {
		rd->totalcount += (total - soft);
	    } else {
	        rd->totalcount += total;
	        rd->softcount += soft;
	    }
	}
    }
#endif

    psio_fprintf(rd->fd, "RF: Walk the X passive grabs list.\n");

    {
	if (rd->target_ref.type == xn_canvas_type && xcs_x(rd->target_ref)) {
	    int total = 0, soft = 0;
	    GrabPtr grab;
	    grab = xcs_passivegrabs(rd->target_ref);
	    while (grab) {
		assert(equal_ref(grab->window, rd->target_ref));
		total++;
		if (grab->window.soft)
		    soft++;
		grab = grab->win_next;
	    }
       	    psio_fprintf(rd->fd, "X passive grabs list holds %d SOFT ref%s.\n",
				soft, ((soft == 1)? "" : "s"));
       	    psio_fprintf(rd->fd, "X passive grabs lists holds %d HARD ref%s.\n",
				total - soft, ((total-soft == 1)? "" : "s"));
	    if (rd->onlyhard) {
	        rd->totalcount += (total - soft);
	    } else {
	        rd->totalcount += total;
	        rd->softcount += soft;
	    }
	}
    }

    psio_fprintf(rd->fd, "RF: Walk the global interest list.\n");
    /*
     * The global interest list. 
     */
    if (rf_check(rd, eventq, NULLREF) == -1)
	return;
    for (chkref = eventq; !is_ref_zero(chkref); 
		     chkref = corpus_of(chkref)->corpus.event.next) {
	if (rf_check(rd, corpus_of(chkref)->corpus.event.next, chkref) == -1)
	    return;
    }

    /*
     * See if the target is the event_logger process.
     */
    {
    extern struct execution_environment *event_logger;
    if (event_logger) {
	REF logref;

	assign_ref(logref, (ENTITY *)event_logger);
	if (equal_ref(logref, rd->target_ref)) {
	    if (!(rd->onlyhard && logref.soft)) {
    	        rd->totalcount++;
    	        if (logref.soft) {
		    rd->softcount++;
        	    psio_fprintf(rd->fd, "\nEvent logger is a SOFT ref.\n");
	        } else {
		    psio_fprintf(rd->fd, "\nEvent logger is a HARD ref.\n");
	        }
	    }
        }
    }
    }

    /*
     * See if the tally of refs we found equals the entity's count.
     * If not, print messages.
     */
    if (rd->onlyhard) {
        psio_fprintf(rd->fd, "RF: Total hard references found: %d.\n", rd->totalcount);
	if (rd->totalcount != (chkent->refcount - chkent->softcount)) {
	    psio_fprintf(rd->fd, "RF: WARNING...WARNING...REFCOUNT MISMATCH...\n");
	    psio_fprintf(rd->fd, 
	    		"RF: CAUSE: CYCLES CREATED BY PROGRAMMER OR INTERNAL ERROR\n");
	    psio_fprintf(rd->fd, 
			"RF: # of hard refs found != target hard refcount:\n");
	    psio_fprintf(rd->fd, 
			"RF: Hard refs found = %d; target hard count = %d\n",
			rd->totalcount, (chkent->refcount - chkent->softcount));
	}
    } else {
        psio_fprintf(rd->fd, "RF: Total references found: %d.\n", rd->totalcount);
        psio_fprintf(rd->fd, "RF: Total soft references found: %d.\n", rd->softcount);
        if ((rd->totalcount != chkent->refcount) || 
					(rd->softcount != chkent->softcount)) {
	    psio_fprintf(rd->fd, "RF: WARNING...WARNING...REFCOUNT MISMATCH...\n");
	    psio_fprintf(rd->fd, 
	    		"RF: CAUSE: CYCLES CREATED BY PROGRAMMER OR INTERNAL ERROR\n");
	    psio_fprintf(rd->fd, "RF: # of refs found != target count:\n");
	    psio_fprintf(rd->fd, 
			"RF: Total refs found = %d; target refcount = %d\n",
				rd->totalcount, chkent->refcount);
	    psio_fprintf(rd->fd, 
			"RF: Soft refs found = %d; target softcount = %d\n",
				rd->softcount, chkent->softcount);
	}
    }

    psio_fprintf(rd->fd, "RF: Finished.\n");
    psio_flush(rd->fd);

}

/*
 * The main function.  Given a reference to a particular object,
 * find all references to the object.  Processing can only be 
 * performed on a refcounted type.
 *
 * Evaluate arguments here, set up necessary variables, and call
 * do_checking() to walk the system.
 */

void
do_reffinder(int hard, REF ref, PSFILE *psf)
{
    struct rf_data *rd;

    rd = (struct rf_data *) palloc(NO_POOL, sizeof(struct rf_data));
    if (rd == NULL) {
 	psio_fprintf(psf,
            "RF: can't allocate memory for reffinder data.  Good-bye.\n");
        return;
    }

    memset((char *) rd, 0, sizeof(struct rf_data));

    rd->onlyhard = (hard ? 1 : 0);
    rd->target_ref = ref;
    rd->fd = psf;

    if (init_rf(rd) == -1) {
 	psio_fprintf(psf,
            "RF: can't allocate memory for hash table.  Good-bye.\n");
	return;
    }

    do_checking(rd);

    cleanup_rf(rd);

    pfree((char *) rd);
}


/*
 * Version of reffinder that can be called from dbx.  
 *
 * The first arg must be an *address* of a ref, not a ref.  There 
 * were lots of problems passing the ref on a SPARC, so I gave up 
 * and passed the address.  This should work everywhere.
 *
 * Evaluate arguments here, set up necessary variables. and call
 * do_checking() to walk the system.
 */

static void
dbx_reffinder(REF *frefaddr, int hard)
{
    if (entity_has_refcount(*frefaddr) == 0) {
        psio_fprintf(psio_stdout,
            "RF: Target object not a refcounted type.\n");
        return;
    }

    do_reffinder(hard, *frefaddr, psio_stdout);
}
 

void
init_reffinder(void)
{
    zero_ref(SYSREF);
    SYSREF.type = maximum_type;
}
