#ident "@(#)attrlist.cc	1.16 91/08/13 Copyright 1990 Sun Microsystems, Inc."

#include <doc/attrlist.h>


static STRING	nullstr((char *)NULL);	// useful in emergencies


ATTRLIST::ATTRLIST()
{
	DbgPrint("ATTRLIST::ATTRLIST\n");

	num_attrs = 0;
	first_attr = next_attr = NULL;
}

ATTRLIST::~ATTRLIST()
{
	DbgPrint("ATTRLIST::~ATTRLIST\n");

	Clear();	// delete all attributes in list
}

ATTRLIST &
ATTRLIST::operator = (ATTRLIST &rhs)
{
	ATTR	*attr;

	DbgPrint("ATTRLIST assignop\n");

	Clear();	// delete all attributes in list

	attr = rhs.first_attr;
	while (attr != NULL) {
		(*this)[attr->name] = attr->value;
		attr = attr->Next();
	}

	return(*this);
}

/*
 * Access attributes as if they were array elements.
 */
STRING &
ATTRLIST::operator [] (STRING &name)
{
	ATTR	*attr, *new_attr;


	assert(name != NULL_STRING);


	/*
	 * Search for attribute name in list.
	 * List is sorted in alphabetical order.
	 */
	attr = first_attr;
	while (attr != NULL  &&  attr->name < name)
		attr = attr->Next();

	/*
	 * If we found the attribute in the list,
	 * return (reference to) its value.
	 */
	if (attr != NULL  &&  attr->name == name) {
		DbgPrint("ATTRLIST [" << name << "]=" << attr->value << "\n");
		return(attr->value);
	}

	/*
	 * Otherwise, attribute 'name' is not in list.
	 * Create a new attribute and figure out where to add it
	 * to the list.
	 */
	if ((new_attr = new ATTR(name))  ==  NULL) {
		DbgPrint("ATTRLIST [" << name << "]: out of memory\n");
		return(nullstr);
	}

	/*
	 * If list is currently empty, just make new attribute
	 * the first element in the list.
	 * Otherwise, insert new attribute in front of attr.
	 * If attr is null, new attribute goes at end of list.
	 */
	if (num_attrs == 0) {
		first_attr = new_attr;
	} else if (attr != NULL) {
		attr->InsertBefore(new_attr);
		if (attr == first_attr)
			first_attr = new_attr;
	} else {
		first_attr->InsertAtEnd(new_attr);
	}

	++num_attrs;	// bump up attribute count


	DbgPrint("ATTRLIST [" << name << "] = " << new_attr->value << "\n");

	return(new_attr->value);
}

/*
 * Determine if attribute 'name' is in this list.
 * Returns:	>  0 if 'name' in list
 *		== 0 if 'name' NOT in list
 */
int
ATTRLIST::InList(STRING &name)
{
	ATTR	*attr;


	/*
	 * Search for attribute name > 'name' in list.
	 * List is sorted in alphabetical order.
	 */
	attr = first_attr;
	while (attr != NULL  &&  attr->name < name)
		 attr = attr->Next();

	if (attr != NULL  &&  attr->name == name) {
		DbgPrint("ATTRLIST: " << name << " in list\n");
		return(1);
	} else {
		DbgPrint("ATTRLIST: " << name << " NOT in list\n");
		return(0);
	}
}

/*
 * Get name of first attribute in list.
 * Returns (STRING)NULL if list is empty.
 */
STRING
ATTRLIST::FirstName()
{
	if (num_attrs == 0) {
		next_attr = NULL;
		return(nullstr);

	} else {
		next_attr = first_attr->Next();
		return(first_attr->name);
	}
}

/*
 * Get name of next attribute in list.
 * Returns (STRING)NULL if no more attributes.
 */
STRING
ATTRLIST::NextName()
{
	if (next_attr == NULL) {
		return(nullstr);

	} else {
		ATTR	*curr_attr;

		curr_attr = next_attr;
		next_attr = next_attr->Next();

		return(curr_attr->name);
	}
}

/*
 * Convert ATTRLIST to XDR stream.
 * See XDR section in "Network Programming" manual for details.
 */
bool_t
ATTRLIST::XdrEncode(XDR *xdrs)
{
	ATTR	*attr;


	DbgPrint("ATTRLIST XdrEncode\n");
	
	assert(xdrs->x_op == XDR_ENCODE);
	

	if ( ! xdr_int(xdrs, &num_attrs))
		return(FALSE);

	for (attr = first_attr; attr != NULL; attr = attr->Next()) {

		if ( ! xdr_STRING(xdrs, &attr->name))
			return(FALSE);
		if ( ! xdr_STRING(xdrs, &attr->value))
			return(FALSE);

		DbgPrint("ATTRLIST XdrEncode: "
			<< attr->name << "=" << attr->value << "\n");
	}

	return(TRUE);
}


/*
 * Convert XDR stream to ATTRLIST.
 * See XDR section in "Network Programming" manual for details.
 */
bool_t
ATTRLIST::XdrDecode(XDR *xdrs)
{
	STRING	name, value;
	int	n;
	
	assert(xdrs->x_op == XDR_DECODE);
	DbgPrint("ATTRLIST XdrDecode\n");
	
		
	/*
	 * Clear out list of any existing attributes.
	 */
	Clear();

	/*
	 * Get attribute count.
	 */
	if ( ! xdr_int(xdrs, &n))
		return(FALSE);

	/*
	 * For each attribute, read in name and value,
	 * and add attribute to list.
	 */
	while (n-- > 0) {

		if (!xdr_STRING(xdrs, &name)  ||  !xdr_STRING(xdrs, &value)) {
			Clear();
			return(FALSE);
		}

		(*this)[name] = value;
		DbgPrint("ATTRLIST XdrDecode: " << name << "=" << value<<"\n");
	}


	return(TRUE);
}

/*
 * XDR filter for ATTRLISTs
 */
bool_t
xdr_ATTRLIST(XDR *xdrs, ATTRLIST *attr)
{
	switch (xdrs->x_op) {

	case XDR_ENCODE:
		return(attr->XdrEncode(xdrs));

	case XDR_DECODE:
		return(attr->XdrDecode(xdrs));

	case XDR_FREE:
		break;
	}

	return(TRUE);
}

/*
 * Delete all attributes in list.
 */
void
ATTRLIST::Clear()
{
	ATTR	*attr, *next_attr;


	DbgPrint("ATTRLIST clear\n");


	/*
	 * Delete each attribute.
	 */
	for (attr = first_attr;	attr != NULL; attr = next_attr) {
		next_attr = attr->Next();
		delete(attr);
	}

	num_attrs = 0;
	first_attr = next_attr = NULL;
}

/*
 * Print all attributes in list.
 */
ostream	&
operator << (ostream &out, ATTRLIST &a)
{
	STRING	name;

	name = a.FirstName();
	while (name != nullstr) {
		out << name << " = " << a[name] << "\n";
		name = a.NextName();
	}
	
	return(out);
}
