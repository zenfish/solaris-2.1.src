#include <doc/database.h>
#include <assert.h>


/*
 * Test driver for DATABASE class.
 */

STRING		dbname("testdb");
DATABASE	db(dbname);
datum	key;
datum	rec;
STRING	fookey("fookey");
STRING	foorec("foorec");
STRING	barkey("barkey");
STRING	barrec("barrec");
STRING	zotkey("zotkey");
STRING	zotrec("zotrec");


main()
{
#ifdef	DEBUG
	extern int	database_debug;
	database_debug = 1;
#endif	DEBUG
	void	AddTest();
	void	FetchTest();
	void	DeleteTest();


	AddTest();
	FetchTest();
	DeleteTest();
}

void
AddTest()
{	
	datum	key;
	datum	rec;

	assert(db.Open(O_RDWR|O_CREAT, 0644)  ==  0);
	assert(db.IsOpen());

	key.dptr = (char *)fookey;
	key.dsize = fookey.Length() + 1;
	rec.dptr = (char *)foorec;
	rec.dsize = foorec.Length() + 1;
	assert(db.Insert(key, rec)  ==  0);	// add record
//XXX	assert( ! db.Insert(key, rec));	// try it twice

	key.dptr = (char *)barkey;
	key.dsize = barkey.Length() + 1;
	rec.dptr = (char *)barrec;
	rec.dsize = barrec.Length() + 1;
	assert(db.Insert(key, rec)  ==  0);	// add record
//XXX	assert( ! db.Insert(key, rec));	// try it twice

	key.dptr = (char *)zotkey;
	key.dsize = zotkey.Length() + 1;
	rec.dptr = (char *)zotrec;
	rec.dsize = zotrec.Length() + 1;
	assert(db.Insert(key, rec)  ==  0);	// add record
//XXX	assert( ! db.Insert(key, rec));	// try it twice

	assert(db.Close()  ==  0);
}

void
FetchTest()
{	
	datum	key;
	datum	rec;

	assert(db.Open(O_RDONLY, 0)  ==  0);
	assert(db.IsOpen());

	key.dptr = (char *)fookey;
	key.dsize = fookey.Length() + 1;
	rec = db.Find(key);
	assert(rec.dptr == foorec);

	key.dptr = (char *)barkey;
	key.dsize = barkey.Length() + 1;
	rec = db.Find(key);
	assert(rec.dptr == barrec);

	key.dptr = (char *)zotkey;
	key.dsize = zotkey.Length() + 1;
	rec = db.Find(key);
	assert(rec.dptr == zotrec);

	key = db.FirstKey();
	assert(key.dptr==fookey || key.dptr==barkey || key.dptr==zotkey);
	key = db.NextKey();
	assert(key.dptr==fookey || key.dptr==barkey || key.dptr==zotkey);
	key = db.NextKey();
	assert(key.dptr==fookey || key.dptr==barkey || key.dptr==zotkey);

	key.dptr = "invalid key";
	key.dsize = strlen("invalid key");
	rec = db.Find(key);
	assert(rec.dptr == NULL);

	assert(db.Close()  ==  0);
}

void
DeleteTest()
{	
	datum	key;
	datum	rec;

	assert(db.Open(O_RDWR, 0)  ==  0);
	assert(db.IsOpen());

	key.dptr = (char *)fookey;
	key.dsize = fookey.Length() + 1;
	rec.dptr = (char *)barrec;
	rec.dsize = barrec.Length() + 1;
//XXX	assert( ! db.Insert(key, rec));	// add record
	assert(db.Replace(key, rec)  ==  0);	// add record

	key.dptr = (char *)fookey;
	key.dsize = fookey.Length() + 1;
	rec = db.Find(key);
	assert(rec.dptr == barrec);

	key.dptr = (char *)fookey;
	key.dsize = fookey.Length() + 1;
	assert(db.Delete(key) == 0);
	rec = db.Find(key);
	assert(rec.dptr == NULL);

	assert(db.Close()  ==  0);
}
