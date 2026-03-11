#ident "@(#)searchdoc.cc	1.15 92/09/04 Copyright 1990 Sun Microsystems, Inc."

#include "searchdoc.h"
#include "query.h"

SEARCHDOC:: SEARCHDOC() : weight (0)
{
}
SEARCHDOC:: ~SEARCHDOC()
{
}

static STRING	weight_string;
STRING	*
SEARCHDOC::Weight()
{
char	buf[12];

	sprintf(buf,"%5d ",weight);
	weight_string = buf ;
	return &weight_string;
}
void
SEARCHDOC :: SetFields(FTCINFO &cinfo)
{
	STRING	ftcs_title;

	cid = (int) cinfo.cicid ;

	for (int i = 0; i < cinfo.cinflds; i++) {
	      switch(cinfo.cicflds[i].cffldid){
	      case FIELD_OBJECTID :
		object_id  = cinfo.cicflds[i].cfbuf;
		break;
	      case FIELD_TITLE :
		ftcs_title = cinfo.cicflds[i].cfbuf;
		Map_FTCS_To_ISO(ftcs_title, title);
		break;
	      }
      	}
}

ostream & 
operator <<  (ostream &ostr, SEARCHDOC &d) 
{
  	ostr    << "(" << d.weight << ") "
		<< d.title    	<< endl  << "\t"
                << d.object_id 	<< endl ;
	return ostr ;
}
