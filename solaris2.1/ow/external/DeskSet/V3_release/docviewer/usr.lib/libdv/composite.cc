#ident "@(#)composite.cc	1.3 91/05/20 Copyright 1990 Sun Microsystems, Inc."

#include <doc/common.h>
#include <doc/composite.h>



int	COMPOSITE_STRING::number_of_active_composites = 0;



					/* COMPOSITE_STRING constructor	      */
COMPOSITE_STRING::COMPOSITE_STRING(char *format ...)


{


char		*argument;
va_list		argument_list;
unsigned	buffer_size;


 buffer_size = strlen( format );

 va_start(argument_list , format);

 while ((argument = va_arg(argument_list , char *)) != (char *) NULL) {
    buffer_size += strlen( argument );
 };

 va_end();
 va_start(argument_list , format);

 buffer_size++;

 composed_string = (char *) malloc( buffer_size );

 vsprintf(composed_string , format , argument_list);

 number_of_active_composites++;

 va_end();

 DbgHigh("COMPOSITE_STRING::constructor \"" << composed_string << "\"\n");


}



					/* COMPOSITE_STRING compose	      */
void	COMPOSITE_STRING::compose(char *format ...)


{


char		*argument;
va_list		argument_list;
unsigned	buffer_size;


 buffer_size = strlen( format );

 va_start(argument_list , format);

 while ((argument = va_arg(argument_list , char *)) != (char *) NULL) {
    buffer_size += strlen( argument );
 };

 va_end();
 va_start(argument_list , format);

 buffer_size++;

 if (composed_string == (char *) NULL) {
    composed_string = (char *) malloc( buffer_size );
 }

 else if (strlen(composed_string) < (buffer_size - 1)) {
    composed_string = (char *) realloc(composed_string , buffer_size);
 }

 vsprintf(composed_string , format , argument_list);

 va_end();

 DbgHigh("COMPOSITE_STRING::compose \"" << composed_string << "\"\n");


}
