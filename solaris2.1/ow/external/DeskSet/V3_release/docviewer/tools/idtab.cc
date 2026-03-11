#ident "@(#)idtab.cc	1.2 90/11/08 Copyright 1990 Sun Microsystems, Inc."

#include "idtab.h"


STRING	ID_COUNTER = "__id_counter__";
#define	COUNTER_START	1000

datum	s2d(STRING &);
datum	i2d(int);
int	d2i(datum);


STATUS
IDTAB::Open(int flags, int mode)
{
	DbgFunc("IDTAB::Open\n");

	if (flags & O_CREAT  &&  ! Exists()) {

		if (DATABASE::Open(flags, mode))
			return(STATUS_FAILED);

		if (Insert(s2d(ID_COUNTER), i2d(COUNTER_START))) {
			cerr << "id table error: can't init counter" << endl;
			return(STATUS_FAILED);
		}

		DbgHigh("IDTAB::Open: created id table\n");
	} else {
		if (DATABASE::Open(flags, mode))
			return(STATUS_FAILED);
	}

	if ((counter = LookupId(ID_COUNTER)) < COUNTER_START) {
		cerr << "id table error: invalid table" << endl;
		return(STATUS_FAILED);
	}

	DbgMed("IDTAB::Open: counter = " << counter << endl);

	return(STATUS_OK);
}

int
IDTAB::AddKey(STRING &key)
{
	int	unique_id;


	if (LookupId(key) >= 0) {
		cerr << "id table error: duplicate key: " << key << endl;
		return(STATUS_FAILED);
	}


	unique_id = IdGen();

	if (Insert(s2d(key), i2d(unique_id))) {
		cerr << "id table error: can't add key: " << key << endl;
		return(STATUS_FAILED);
	}

	DbgFunc("IDTAB::AddKey: " << key << ": id = " << unique_id << endl);

	return(unique_id);
}

int
IDTAB::IdGen()
{
	assert(counter >= COUNTER_START);

	++counter;

	if (Replace(s2d(ID_COUNTER), i2d(counter))) {
		cerr << "id table error: can't update id counter" << endl;
		return(-1);
	}

	DbgFunc("IDTAB::IdGen: id = "
		<< counter-1 << ", counter = " << counter << endl);

	return(counter - 1);
}

int
IDTAB::LookupId(STRING &key)
{
	datum	d;

	d = Find(s2d(key));
	if (d.dptr == NULL)
		return(-1);

	DbgFunc("IDTAB::LookupId: " << key << ": id = " << d2i(d) << endl);

	return(d2i(d));
}

datum
s2d(STRING &s)
{
	datum	d;

	d.dptr  = (char *)s;
	d.dsize = s.Length() + 1;

	DbgFunc("s2d: " << s << endl);
	return(d);
}

datum
i2d(int n)
{
	datum	d;
	int	*np;

	np = (int *)malloc(sizeof(n));
	*np = n;
	d.dptr  = (char *)np;
	d.dsize = sizeof(n);

	DbgFunc("i2d: " << n << endl);
	return(d);
}

int
d2i(datum d)
{
	int	n;
	char	*np = (char *)&n;

	assert(d.dptr != NULL);

	for (int i = 0; i < sizeof(n); i++)
		np[i] = d.dptr[i];

	DbgFunc("d2i: " << n << endl);
	return(n);
}
