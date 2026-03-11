#ident "@(#)ps_halftnd.c	24.6 90/11/28 LIBNEWS SMI"


/*
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */


#include <server/server.h>
#include <portable/portable.h>
#include <NeWS/PostScript.h>


#define ix_Angle		0
#define ix_Frequency		1
#define ix_DX			2
#define ix_DY			3
#define ix_Width		4
#define ix_Height		5
#define ix_SpotFunction		6
#define ix_Thresholds		7


static enum error_type
half_magic(ee, ht, which, value)
    register struct execution_environment *ee;
    register HALFTONE ht;
    register int which;
    register struct object *value;
{
    assert(ht != NULL);
    assert(ht->type == cs_halftone_type);

    switch (which) {

    case GET_MAGIC(ix_Angle):
	set_real_object(value, ht->angle);
        break;

    case SET_MAGIC(ix_Angle):
        return invalidaccess_error_code;

    case GET_MAGIC(ix_Frequency):
	set_real_object(value, ht->frequency);
        break;

    case SET_MAGIC(ix_Frequency):
        return invalidaccess_error_code;
/*
    case GET_MAGIC(ix_DX):
	set_integer_object(value, ht->dx);
	break;

    case SET_MAGIC(ix_DX):
        return invalidaccess_error_code;

    case GET_MAGIC(ix_DY):
	set_integer_object(value, ht->dy);
        break;

    case SET_MAGIC(ix_DY):
        return invalidaccess_error_code;
*/
    case GET_MAGIC(ix_Width):
	set_integer_object(value, ht->w);
        break;

    case SET_MAGIC(ix_Width):
        return invalidaccess_error_code;

    case GET_MAGIC(ix_Height):
	set_integer_object(value, ht->h);
        break;

    case SET_MAGIC(ix_Height):
        return invalidaccess_error_code;

    default:
        return unregistered_error_code;
    }

    return no_error_code;
}


static enum error_type
spot_magic(ee, ht, which, value)
    register struct execution_environment *ee;
    register HALFTONE ht;
    register int which;
    register struct object *value;
{
    assert(ht != NULL);
    assert(ht->type == cs_halftone_type);

    switch (which) {

    case GET_MAGIC(ix_SpotFunction):
	*value =  ht->SpotFunction;
        break;

    case SET_MAGIC(ix_SpotFunction):
        return invalidaccess_error_code;
/*
    case GET_MAGIC(ix_Thresholds):
	*value = ht->threshold;
        break;
    case SET_MAGIC(ix_Thresholds):
        return invalidaccess_error_code;
*/

    default:
        return unregistered_error_code;
    }

    return no_error_code;
}


void
initialize_ps_halftonedict()
{
    register DICT *md;
    struct object o;

    md = (DICT *) new_composite(NO_POOL, &o, dictionary_type, 10, (char *)NULL);

    magicdict_table[(int) cs_halftone_type] = md;

    define_magic("Angle",        md, half_magic, ix_Angle);	    
    define_magic("Frequency",    md, half_magic, ix_Frequency);	    
    define_magic("Width",        md, half_magic, ix_Width);	    
    define_magic("Height",       md, half_magic, ix_Height);	    
    define_magic("SpotFunction", md, spot_magic, ix_SpotFunction);  
/*
    define_magic("DX",           md, half_magic, ix_DX);	    
    define_magic("DY",           md, half_magic, ix_DY);	    
    define_magic("Thresholds",   md, spot_magic, ix_Thresholds);    
*/

}
