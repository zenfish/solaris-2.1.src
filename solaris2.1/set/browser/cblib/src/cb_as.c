#ident "@(#)cb_as.c 1.14 91/03/06"

#ifndef lint
#ifdef INCLUDE_COPYRIGHT
static char _copyright_notice_[] =
"Copyright (c) 1989,1990 Sun Microsystems, Inc.  All Rights Reserved. \
Sun considers its source code as an unpublished, proprietary \
trade secret, and it is available only under strict license \
provisions.  This copyright notice is placed here only to protect \
Sun in the event the source is deemed a published work.  Dissassembly, \
decompilation, or other means of reducing the object code to human \
readable form is prohibited by the license agreement under which \
this code is provided to the user or company in possession of this \
copy. \
RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the \
Government is subject to restrictions as set forth in subparagraph \
(c)(1)(ii) of the Rights in Technical Data and Computer Software \
clause at DFARS 52.227-7013 and in similar clauses in the FAR and \
NASA FAR Supplement.";
#endif

#ifdef INCLUDE_COPYRIGHT_REFERENCE
static char _copyright_notice_reference_[] =
"Copyright (c) 1989,1990 Sun Microsystems, Inc.  All Rights Reserved. \
See copyright notice in cb_copyright.o in the libsb.a library.";
#endif
#endif


/*
 * This must be included before any reference to the macro SYSV
 */
#ifndef cb_portability_h_INCLUDED
#include "cb_portability.h"
#endif

#ifndef cb_cpp_protocol_h_INCLUDED
#include "cb_cpp_protocol.h"
#endif

#ifndef cb_enter_h_INCLUDED
#include "cb_enter.h"
#endif


#ifndef cb_as_h_INCLUDED
#include "cb_as.h"
#endif

#ifndef cb_io_h_INCLUDED
#include "cb_io.h"
#endif

#ifndef cb_libc_h_INCLUDED
#include "cb_libc.h"
#endif

#ifndef cb_misc_h_INCLUDED
#include "cb_misc.h"
#endif

	int		cb_as_using_cpp = 0;
	Cb_line_id	cb_as_line_ids = (Cb_line_id)0;
	Cb_line_id	cb_as_next_line_id = (Cb_line_id)0;


/*
 *	File table of contents. Lists all the functions defined in the file.
 */
extern	char			cb_as_cpp_protocol();
static	char			cb_as_get_char();
static	char			*cb_as_get_cpp_id();
extern	void			cb_as_flush_line_id();

/*
 *	cb_as_cpp_protocol(infile)
 *		This function is called from as to handle cpp
 *		protocol information
 */
char
cb_as_cpp_protocol(infile, lineno)
	FILE	*infile;
	int 	lineno;
{
	char	chr;
        
	if (!cb_flag) {
		return (getc(infile)) ;
	}
	else {
	  if (cb_as_using_cpp) {
	  	while ((chr = getc(infile)) == CB_CHR_PREFIX) {
			if(cb_cpp_protocol(getc(infile),
			      	cb_as_get_char,
			      	cb_as_get_cpp_id,
			      	(Cb_cpp_get_block_fn)cb_fread,
			      	infile)) {
				return CB_CHR_PREFIX;
			}
	  	}
	  }
	  else {
		chr = getc(infile);

          	/* enter the line_id info for the browser if not invoking cpp */
  
	  	if (lineno) {
            		if (cb_as_line_ids == (Cb_line_id)0) {
               			cb_as_line_ids = (Cb_line_id) malloc(sizeof (Cb_line_id_rec) * CB_LINE_ID_MAX);
               			cb_as_next_line_id = cb_as_line_ids; 
				cb_as_next_line_id->length = 0;
               			cb_as_next_line_id->hash = 0;
               			cb_as_next_line_id->is_inactive = 0;
            		}
            		if (chr == '\n') {
                    		if(++cb_as_next_line_id == &cb_as_line_ids[CB_LINE_ID_MAX]){
                            		cb_as_flush_line_id();
                            		cb_as_line_ids = (Cb_line_id) malloc( sizeof(Cb_line_id_rec) * CB_LINE_ID_MAX);
		
                            		cb_as_next_line_id = cb_as_line_ids;
                     		}
                     		cb_as_next_line_id->length = 0;
                     		cb_as_next_line_id->hash = 0;
                     		cb_as_next_line_id->is_inactive = 0;
            		}
            		else {
                     		cb_as_next_line_id->length++;
                     		cb_as_next_line_id->hash += chr ;
            		}
          	}
	  }
	}
	return chr;
}

/*
 *	cb_as_get_char(infile)
 */
static char
cb_as_get_char(infile)
	FILE	*infile;
{
	return getc(infile);
}

/*
 *	cb_as_get_cpp_id(infile)
 *		Read one identifier from the cpp byte stream
 */
static char *
cb_as_get_cpp_id(infile)
	FILE	*infile;
{
	char	*result;

	cbgetid(getc, infile, result);
	return result;
}





/*
 *	When cpp is not used the scanner has to collect line length/hashval
 *	pairs for the browser.  this function flushes the line id's.
 */
void
cb_as_flush_line_id()
{
	if (cb_as_line_ids != (Cb_line_id)0) {
		cb_enter_line_id_block(cb_as_line_ids,
				       cb_as_next_line_id - cb_as_line_ids);
		cb_as_line_ids = (Cb_line_id)0;
	}
}


