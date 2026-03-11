static char     sccsid[] = "@(#)report.c 1.5 8/14/92 Copyright 1984 Sun Micro";

#include "brd_dscp.h"
extern char msgbufr[];

char *noop[] = {""};

report(status,pt)
unsigned status ;
BIT_DESCRIPTION *pt ;
{
	unsigned st ;
	int fails, type, val ;
	char **buf ;
	char tmp[100];

	fails = 0 ;
	while (1)
	{
	    val = 1 ;
	    if ( (*pt->qualify)(status) )
	    {
		st = pt->mask & status ;
		type = pt->mask >> first_1(pt->mask) ;
		val = st >> first_1(pt->mask) ;
		buf = pt->meaning ;

		if ( type == 1 ) {
		    if ( val== 0){
			fails++; 
			if ( pt->meaning == noop ) write_log("%s\n",tmp);
		    	else 
			{
			    sprintf(msgbufr,"%s %s\n",pt->header,buf[val]);
			    write_log(msgbufr);
			}
		    }
		}
		else
		{
		    if ( pt->bad_val == 0 ) {
		    	if (val > pt->bad_val) 
			{
			    fails++;
			    if (pt->meaning == noop ) write_log(tmp);
		    	    else 
			    {
				sprintf(msgbufr,"%s %s\n",pt->header,buf[val]);
			    	write_log(msgbufr);
			    }
			}
		    }
		    else if ( pt->bad_val > 0 ) {
		    	if (val >= pt->bad_val) {
			    fails++;
			    if (pt->meaning == noop ) write_log(tmp);
		    	    else 
			    {
				sprintf(msgbufr,"%s %s\n",pt->header,buf[val]);
				write_log(msgbufr);
			    }
			}
		    }
		    else {
			if ( val <= abs(pt->bad_val) ){
		    	    if ( pt->meaning == noop ) write_log(tmp);
		    	    else 
			    {
				sprintf(msgbufr,"%s %s\n",pt->header,buf[val]);
				write_log(msgbufr);
			    }
			    fails++;
			}
		    }
		}
	    }
	    switch ( pt->go_on )
	    {
		case NL :
		    /*
		    if ( (type>1 && type<15) || ( type == 1 && val== 0) )
		    	write_log("\n");
		    */
		    break;
		    
		case QUIT_IF_FAIL :
		    if ( fails > 0 )
			return(1);
		    break;

		case QUIT_IF_SUCED :
		    if ( fails == 0 ) 
			return(0);
		    break;

		case END :
		    /*if ( (*pt->qualify)(status) ) printf("\n");*/
		    if ( fails ) return(1);
		    return(0);
	    }
	    pt++;
	}
}

first_1(bits)
unsigned bits ;
{
	int i=0;

	while (bits)
	{
	    if (bits%2)return(i);
	    bits /= 2 ;
	    i++;
	}
	return(0);
}

true(stuff)
unsigned stuff ;
{
	return(1);
}
