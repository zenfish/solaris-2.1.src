#include <stdio.h>
#include <string.h>
#include <memory.h>
#include <dm/dm.h>
#include <dm/dm_db.h>
#include <dm/dm_db_desc.h>
#include <dm/dm_dbtables.h>
#include <dm/dm_docoid_path_record.h>
#include <dm/dm_enums.h>
#include <dm/dm_key.h>
#include <dm/dm_link_ends_record.h>
#include <dm/dm_link_prop_record.h>
#include <dm/dm_msg_queue_record.h>
#include <dm/dm_oid_container_record.h>
#include <dm/dm_oid_prop_record.h>
#include <dm/dm_record.h>

#define CHECK_FATAL(code,x) --x; if (code) { fclose(fp); exit(x); }
#define MAXCHAR 120
#define MAXDIR 2
#define MAXPATH 1000
#define MAXVAL 10
#define MAXI 12
#define MAXC 16
#define MAXV 20
#define MAXD 20
#define MAXP 15

static int icount;
static int ccount;
static int dcount;
static int vcount;
static int pcount;

static FILE* fp;
static FILE* i_fp;
static FILE* c_fp;
static FILE* v_fp;
static FILE* d_fp;
static FILE* p_fp;

static int exitstat = 0;
static int fatalstat = -20;

typedef struct keylist {
    _Tt_key_ptr		kp;
    struct keylist*	next;
} keylist;

keylist* klist;

void main(int argc, char** argv)
{
    void write_1(_Tt_db_ptr, _Tt_oid_prop_record_ptr);
    void read_and_write_1(char*, _Tt_db_ptr,
				_Tt_oid_prop_record_ptr, _Tt_db_ptr,
				_Tt_link_prop_record_ptr);
    void delete_1(_Tt_db_ptr, _Tt_link_prop_record_ptr);
    void read_and_write_2(_Tt_db_ptr, _Tt_oid_prop_record_ptr,
				_Tt_db_ptr, _Tt_oid_container_record_ptr);
    void delete_2(_Tt_db_ptr, _Tt_oid_prop_record_ptr,
			_Tt_db_ptr, _Tt_oid_container_record_ptr);
    void write_3(_Tt_db_ptr, _Tt_msg_queue_record_ptr);
    void read_1(_Tt_db_ptr, _Tt_msg_queue_record_ptr, int = 0);
    void delete_3(_Tt_db_ptr, _Tt_msg_queue_record_ptr);
    void write_4(_Tt_db_ptr, _Tt_link_ends_record_ptr);
    void delete_4(_Tt_db_ptr, _Tt_link_ends_record_ptr);
    void write_5(_Tt_db_ptr, _Tt_docoid_path_record_ptr,
			_Tt_db_ptr, _Tt_oid_container_record_ptr);
    void delete_5(_Tt_db_ptr, _Tt_docoid_path_record_ptr,
			_Tt_db_ptr, _Tt_oid_container_record_ptr);
    void logcheckpoint(int);
    void close_files();
    void init_keylist();

    if (_tt_dm_init() == DM_INIT_FAILED) {
	printf("Error: DM initialization failed\n");
	exit(-1);
    }

    if ((fp = fopen("/var/tmp/dm_results", "w")) == NULL)
	exit(-1);

    if (argc != 3) {
	printf("Usage: read_from_dbs <path1> <path2>\n");
	exit(-1);
    }

    _Tt_db_ptr db1(new _Tt_db);
    _Tt_db_ptr db2(new _Tt_db);
    _Tt_dm_status err;

    char* my_otype1 = "First_node";

    // Open two databases.  Use a nodeid for 1, and a file path for the other
    // First, we will use DM_TABLE_OID_PROP and DM_TABLE_LINK_PROP
//    char* node1 = tt_node_create(my_otype1, argv[1]);
//    if (!node1) exit(-2);
//    err = db1->open(node1, DM_TABLE_OID_PROP);
    err = db1->open_path(argv[1], DM_TABLE_OID_PROP);
    CHECK_FATAL(err,fatalstat);
    err = db2->open_path(argv[2], DM_TABLE_LINK_PROP);
    CHECK_FATAL(err,fatalstat);

    logcheckpoint(1);

    init_keylist();

    // Record objects for reading/writing
    _Tt_oid_prop_record_ptr	o_rec1(new _Tt_oid_prop_record);
    _Tt_link_prop_record_ptr	l_rec1(new _Tt_link_prop_record);

    // Write values into db1
    write_1(db1, o_rec1);

    // Close the database
    err = db1->close();
    CHECK_FATAL(err,fatalstat);

    logcheckpoint(2);

    // Re-open the database
//    err = db1->open(node1, DM_TABLE_OID_PROP);
    err = db1->open_path(argv[1], DM_TABLE_OID_PROP);
    CHECK_FATAL(err,fatalstat);

    // Try to read the values from db1, and write them into db2
    // Test locks here also by locking the record that was inserted into db1
    // with the constructor that takes an int.
    read_and_write_1(argv[1], db1, o_rec1, db2, l_rec1);

    logcheckpoint(3);

    // Close both databases, and re-open db2
    err = db1->close();
    CHECK_FATAL(err,fatalstat);
    err = db2->close();
    CHECK_FATAL(err,fatalstat);
    err = db2->open_path(argv[2], DM_TABLE_LINK_PROP);
    CHECK_FATAL(err,fatalstat);

    // Delete all records in db2, and try to re-open
    // Don't forget to read every record before deleting it
    delete_1(db2, l_rec1);

    logcheckpoint(4);

    // Done with this invocation of db2
    err = db2->close();
    CHECK_FATAL(err,fatalstat);

    // OID container record pointer
    _Tt_oid_container_record_ptr c_rec1(new _Tt_oid_container_record);

    // Open the DM_TABLE_OID_CONTAINER database and the same db1 as before
//    err = db1->open(node1, DM_TABLE_OID_PROP);
    err = db1->open_path(argv[1], DM_TABLE_OID_PROP);
    CHECK_FATAL(err,fatalstat);
    err = db2->open_path(argv[2], DM_TABLE_OID_CONTAINER);
    CHECK_FATAL(err,fatalstat);

    // Read out the key records from db1, and insert them into db2
    // Insert new records into db2 using the constructor that takes a char*
    // Test locks here also by locking the record that was inserted into db1
    // with the constructor that takes an int.
    read_and_write_2(db1, o_rec1, db2, c_rec1);

    logcheckpoint(5);

    // Close the databases
    err = db1->close();
    CHECK_FATAL(err,fatalstat);
    err = db2->close();
    CHECK_FATAL(err,fatalstat);

    // Re-open both databases
//    err = db1->open(node1, DM_TABLE_OID_PROP);
    err = db1->open_path(argv[1], DM_TABLE_OID_PROP);
    CHECK_FATAL(err,fatalstat);
    err = db2->open_path(argv[2], DM_TABLE_OID_CONTAINER); 
    CHECK_FATAL(err,fatalstat);

    // Read all the records in both databases, and delete those in db1.
    delete_2(db1, o_rec1, db2, c_rec1);

    logcheckpoint(6);

    // Close both databases
    err = db1->close();
    CHECK_FATAL(err,fatalstat);
    err = db2->close();
    CHECK_FATAL(err,fatalstat);

    // Test DM_TABLE_MSG_QUEUE

    // Open the database
//    err = db1->open(node1, DM_TABLE_MSG_QUEUE);
    err = db1->open_path(argv[1], DM_TABLE_MSG_QUEUE);
    CHECK_FATAL(err,fatalstat);

    _Tt_msg_queue_record_ptr m_rec1(new _Tt_msg_queue_record);

    // Populate the database
    write_3(db1, m_rec1);

    logcheckpoint(7);

    // Close the database
    err = db1->close();
    CHECK_FATAL(err,fatalstat);

    // Re-open it
//    err = db1->open(node1, DM_TABLE_MSG_QUEUE);
    err = db1->open_path(argv[1], DM_TABLE_MSG_QUEUE);
    CHECK_FATAL(err,fatalstat);

    // Try to open it again -- this should generate an error
//    err = db1->open(node1, DM_TABLE_MSG_QUEUE);
    err = db1->open_path(argv[1], DM_TABLE_MSG_QUEUE);
    CHECK_FATAL(err,fatalstat);

    // Read the database, and delete a few records
    read_1(db1, m_rec1);

    logcheckpoint(8);

    // Close it again
    err = db1->close();
    CHECK_FATAL(err,fatalstat);

    // Re-open it
//    err = db1->open(node1, DM_TABLE_MSG_QUEUE);
    err = db1->open_path(argv[1], DM_TABLE_MSG_QUEUE);
    CHECK_FATAL(err,fatalstat);

    // Read from db1 again, and delete all records
    // Try to read past the end
    delete_3(db1, m_rec1);

    logcheckpoint(9);

    // Close the database, and try to close it again
    err = db1->close(); 
    CHECK_FATAL(err,fatalstat); 
    err = db1->close();  
    CHECK_FATAL(err,fatalstat); 

    // Test DM_TABLE_LINK_ENDS

//    err = db1->open(node1, DM_TABLE_LINK_ENDS);
    err = db1->open_path(argv[1], DM_TABLE_LINK_ENDS);
    CHECK_FATAL(err,fatalstat);

    _Tt_link_ends_record_ptr e_rec1(new _Tt_link_ends_record);

    // Populate the database.  Try some ridiculously long _Tt_strings
    write_4(db1, e_rec1);

    logcheckpoint(10);

    // Close the database
    err = db1->close();
    CHECK_FATAL(err,fatalstat);

    // Re-open it
//    err = db1->open(node1, DM_TABLE_LINK_ENDS);
    err = db1->open_path(argv[1], DM_TABLE_LINK_ENDS);
    CHECK_FATAL(err,fatalstat);

    // Read from db1 again, and delete all records
    delete_4(db1, e_rec1);

    logcheckpoint(11);

    // Close it again
    err = db1->close();
    CHECK_FATAL(err,fatalstat);

    // Test DM_TABLE_DOCOID_PATH and DM_TABLE_OID_CONTAINER

    // Open db1 and db2
//    err = db1->open(node1, DM_TABLE_DOCOID_PATH);
    err = db1->open_path(argv[1], DM_TABLE_DOCOID_PATH);
    CHECK_FATAL(err,fatalstat);
    err = db1->open_path(argv[2], DM_TABLE_OID_CONTAINER);
    CHECK_FATAL(err,fatalstat);

    _Tt_docoid_path_record_ptr d_rec1(new _Tt_docoid_path_record);

    // Populate db1 with data still in db2
    write_5(db1, d_rec1, db2, c_rec1);

    logcheckpoint(12);

    // Close both databases
    err = db1->close();
    CHECK_FATAL(err,fatalstat);
    err = db2->close();
    CHECK_FATAL(err,fatalstat);

    // Re-open both
//    err = db1->open(node1, DM_TABLE_DOCOID_PATH); 
    err = db1->open_path(argv[1], DM_TABLE_DOCOID_PATH);
    CHECK_FATAL(err,fatalstat); 
    err = db1->open_path(argv[2], DM_TABLE_OID_CONTAINER);
    CHECK_FATAL(err,fatalstat); 

    // Read and delete the data from both
    delete_5(db1, d_rec1, db2, c_rec1);

    logcheckpoint(14);

    // Close both
    err = db1->close();
    CHECK_FATAL(err,fatalstat);
    err = db2->close();
    CHECK_FATAL(err,fatalstat);

    close_files();

    logcheckpoint(15);

    exit(exitstat);
}

static void write_1(_Tt_db_ptr db1, _Tt_oid_prop_record_ptr o_rec1)
{
    int reset = 1;
    int i;
    _Tt_dm_status err;

    void logerr(_Tt_dm_status, int);
    void logcheckpoint(int);
    _Tt_key_ptr get_next_key(int);

    logcheckpoint(16);

    for (i = 0; i < MAXI; ++i) {

// Use shorts to construct the keys, and write these to the database

	_Tt_key_ptr p = get_next_key(reset);
	reset = 0;
	o_rec1->set_oidkey(p);
	o_rec1->set_propname("hello world");
	err = db1->write((_Tt_record *) o_rec1.c_pointer());
	logerr(err, ++exitstat);
    }
}

static void read_and_write_1(char* path,
				_Tt_db_ptr db1,
				_Tt_oid_prop_record_ptr o_rec,
				_Tt_db_ptr db2,
				_Tt_link_prop_record_ptr l_rec)
{
    int reset = 1;
    int i;
    _Tt_dm_status err;

    void logerr(_Tt_dm_status, int);
    void logcheckpoint(int);
    _Tt_key_ptr get_next_key(int);

    logcheckpoint(18);

    // Now do the reading and writing

    // Read/write the keys constructed from a version number
    for (i = 0; i < MAXI; ++i) {

	_Tt_key_ptr p = get_next_key(reset);
	reset = 0;
	o_rec->reset();
	o_rec->set_oidkey(p);
	err = db1->read(o_rec.c_pointer());			logerr(err, ++exitstat);
	if (err == DM_OK) {
	    l_rec->set_linkkey(o_rec->oidkey());
	    l_rec->set_propname("Goodbye");
	    err = db2->write((_Tt_record *) l_rec.c_pointer());	logerr(err, ++exitstat); 
	}
    }
}

static void delete_1(_Tt_db_ptr db, _Tt_link_prop_record_ptr rec)
{
    _Tt_dm_status err;
    int i;
    int reset = 1;

    void logerr(_Tt_dm_status, int);
    void logcheckpoint(int);
    _Tt_key_ptr get_next_key(int);

    logcheckpoint(20);

    // Read/delete the keys constructed from a version number

    for (i = 0; i < MAXI; ++i) {

	_Tt_key_ptr p = get_next_key(reset);

	reset = 0;
	rec->reset();
	rec->set_linkkey(p);
	while ((err = db->read((_Tt_record *) rec.c_pointer())) == DM_OK) {
	    logerr(err, ++exitstat);
	    err = db->remove((_Tt_record *) rec.c_pointer());
	    logerr(err, ++exitstat); 
	}
    }

    logcheckpoint(21);

    // All of the data should be read -- make sure we're in sync here
    rec->reset();
    err = db->read((_Tt_record *) rec.c_pointer());
    logerr(err+10000, ++exitstat);
}

static void read_and_write_2(_Tt_db_ptr db1,
				_Tt_oid_prop_record_ptr o_rec,
				_Tt_db_ptr db2,
				_Tt_oid_container_record_ptr c_rec)
{
    int i;
    int reset = 1;
    int end = MAXI / 2;
    _Tt_dm_status err;

    void logerr(_Tt_dm_status, int);
    void logcheckpoint(int);
    _Tt_key_ptr get_next_key(int);

    logcheckpoint(22);

    for (i = 0; i < end; ++i) {

        // Use the first key fetched to set the oidkey in the oid_container table

	_Tt_key_ptr p = get_next_key(reset);

	reset = 0;
        o_rec->reset();
        c_rec->reset();
	o_rec->set_oidkey(p);
	err = db1->read((_Tt_record *) o_rec.c_pointer());
	if (err) {
	    logerr(err, ++exitstat);
	    break;
	}
	c_rec->set_oidkey(o_rec->oidkey());

	// Use the second key read to set the dockey

	p = get_next_key(reset);
	o_rec->set_oidkey(p);
	err = db1->read((_Tt_record *) o_rec.c_pointer());
	if (err) {
	    logerr(err, ++exitstat);
	    break;
	}
	c_rec->set_dockey(o_rec->oidkey());
//printf("Dockey: ");
//p->print();
	err = db2->write((_Tt_record *) c_rec.c_pointer());
	logerr(err, ++exitstat);
    }
}

static void delete_2(_Tt_db_ptr db1,
			_Tt_oid_prop_record_ptr o_rec,
			_Tt_db_ptr db2,
			_Tt_oid_container_record_ptr c_rec)
{
    int i;
    int reset = 1;
    int toggle = 0;
    _Tt_dm_status err;
    _Tt_key_ptr p;

    void logerr(_Tt_dm_status, int);
    void logcheckpoint(int);
    _Tt_key_ptr get_next_key(int);

    logcheckpoint(23);

    // Read/delete the keys in DM_TABLE_OID_PROP
    for (i = 0; i < MAXI; ++i) {

        p = get_next_key(reset);

	reset = 0;
        o_rec->reset();
	o_rec->set_oidkey(p);
	err = db1->read((_Tt_record *) o_rec.c_pointer());	logerr(err, ++exitstat); 
	if (err == DM_OK) {
	    err = db1->remove((_Tt_record *) o_rec.c_pointer());
	    logerr(err, ++exitstat);
	}

	// This should produce an error

	err = db1->read((_Tt_record *) o_rec.c_pointer());
	logerr(err+10000, ++exitstat);

	if (toggle) {

	    // Every other key fetched was used to set the dockey

	    toggle = 0;
            c_rec->reset();
	    c_rec->set_dockey(p);
//printf("Dockey read: ");
//p->print();
	    err = db2->read((_Tt_record *) c_rec.c_pointer());	logerr(err, ++exitstat); 
//printf("Result: %d\n", err);
	    db2->reset_read();
	}
	else
	    toggle = 1;
    }

    logcheckpoint(24);

    // All of the data should be read -- make sure we're in sync here
    c_rec->reset();
    err = db2->read((_Tt_record *) c_rec.c_pointer());
    logerr(err+10000, ++exitstat);
}


static void write_3(_Tt_db_ptr db, _Tt_msg_queue_record_ptr rec)
{
    int num;
    char ch1[MAXCHAR];
    _Tt_dm_status err;

    void initialize_fetch();
    void logerr(_Tt_dm_status, int);
    void logcheckpoint(int);
    int get_next_num_key();
    int get_next_char(char*);

    logcheckpoint(26);

    // First write values based on keys using numeric constructors
    initialize_fetch();
    int toggle = 1;
    while (num = get_next_num_key()) {

	if (toggle) {
	    toggle = 0;
	    rec->set_id(num);
printf("writing ID: %d", num);
	}
	else {
	    toggle = 1;
	    rec->set_part(num);
printf(" PART: %d", num);
	    if (num % 2 == 0) {		// Only set body if num is even
                get_next_char(ch1);
	        rec->set_body(ch1);
	    }
	    rec->setnew();
	    err = db->write((_Tt_record *) rec.c_pointer());	logerr(err, ++exitstat);
printf(" RESULT: %d\n", err);
	}
    }

    logcheckpoint(27);
}

static void read_1(_Tt_db_ptr db, _Tt_msg_queue_record_ptr rec, int discard)
{
    _Tt_dm_status err;
    int num;

    void initialize_fetch();
    int get_next_num_key();
    void logerr(_Tt_dm_status, int);
    void logcheckpoint(int);
    int check_char_data(char*, char*);

    initialize_fetch();

    logcheckpoint(28);

    int more_nums = 1;
    int toggle = 1;
    while (num = get_next_num_key()) {

	if (toggle) {
	    toggle = 0;
            rec->reset();
	    rec->set_id(num);
printf("reading ID: %d", num);
	}
	else {
	    toggle = 1;
	    rec->set_part(num);
printf(" PART: %d", num);
	    err = db->read((_Tt_record *) rec.c_pointer());
printf(" RESULT: %d\n", err);
	    if (err) {
	        logerr(err, ++exitstat);
	        break;
	    }
	    if (check_char_data((char*)rec->body(), NULL)) logerr(10000, ++exitstat);

	    if (discard) {
	        err = db->remove((_Tt_record *) rec.c_pointer());
	        logerr(err, ++exitstat); 
	    }
	}
    }

    logcheckpoint(29);
}

static void delete_3(_Tt_db_ptr db,
			_Tt_msg_queue_record_ptr rec)
{
    void logcheckpoint(int);

    logcheckpoint(30);

    read_1(db, rec, 1);
}

static void write_4(_Tt_db_ptr db,
			_Tt_link_ends_record_ptr rec)
{
    char dir[MAXDIR];
    char ch1[MAXCHAR];
    int i;
    int reset = 1;
    int toggle = 1;
    char ch[MAXCHAR];
    _Tt_dm_status err;
    _Tt_oid_ptr id(new _Tt_oid);
    _Tt_key_ptr kp;

    void logerr(_Tt_dm_status, int);
    void logcheckpoint(int);
    void initialize_fetch();
    int get_next_dir(char*);
    int get_next_char(char*);
    _Tt_key_ptr get_next_key(int);

    logcheckpoint(31);

    initialize_fetch();

    // First write values based on keys using numeric constructors
    for (i = 0; i < MAXI; ++i) {

	kp = get_next_key(reset);
	reset = 0;

	rec->reset();
	if (toggle) {

//	    toggle = 0;
	    rec->set_endkey(kp);
	    rec->set_linkkey(kp);
//	    rec->set_linkkey("garbage");
	    rec->set_link("garbage");
	    rec->set_end("garbage");
	    (void) get_next_dir(dir);
	    rec->set_dir(dir[0]);
	}
	else {
	    toggle = 1;
//	    rec->set_linkkey(kp);
	    rec->set_linkkey("garbage");
	    rec->set_endkey("garbage");
	    rec->set_end("garbage");
	    (void) get_next_char(ch1);
	    rec->set_link(ch1);
	    (void) get_next_dir(dir);
	    rec->set_dir(dir[0]);
	}
	rec->setnew();
	err = db->write((_Tt_record *) rec.c_pointer());	logerr(err, ++exitstat);
    }

    for (i = 0; i < MAXC; ++i) {

	(void) get_next_char(ch);

	if (toggle) {

	    toggle = 0;
	    rec->set_endkey(ch);
	    rec->set_linkkey("garbage");
	    rec->set_link("garbage");
	    rec->set_end("garbage");
	    (void) get_next_dir(dir);
	    rec->set_dir(dir[0]);
	}
	else {
	    toggle = 1;
	    rec->set_linkkey(ch);
	    (void) get_next_char("garbage");
	    rec->set_endkey("garbage");
	    rec->set_end("garbage");
	    rec->set_link("garbage");
	    (void) get_next_dir(dir);
	    rec->set_dir(dir[0]);
	}
	rec->setnew();
	err = db->write((_Tt_record *) rec.c_pointer());	logerr(err, ++exitstat);
    }
}

static void delete_4(_Tt_db_ptr db,
			_Tt_link_ends_record_ptr rec)
{
    char ch1;
    int i;
    int reset = 1;
    char ch[MAXCHAR];
    char dir[MAXDIR];
    _Tt_dm_status err;
    _Tt_key_ptr kp;
    _Tt_string util;

    void initialize_fetch();
    void logerr(_Tt_dm_status, int);
    void logcheckpoint(int);
    int check_dir(char, int*);
    int get_next_char(char*);
    int get_next_dir(char*);
    _Tt_key_ptr get_next_key(int);
    _Tt_string ustr;

    logcheckpoint(34);

    initialize_fetch();
    int toggle = 0;

    // First write values based on keys using numeric constructors
    for (i = 0; i < MAXI; ++i) {

	kp = get_next_key(reset);
	reset = 0;

	if (toggle) {

	    toggle = 0;
	    rec->set_endkey(kp);
	    (void) get_next_dir(dir);
	    rec->set_dir(dir[0]);
	    err = db->read((_Tt_record *) rec.c_pointer());	logerr(err, ++exitstat);
	    err = rec->get_end(util);				logerr(err, ++exitstat);
	    if (strcmp((char*)util, "garbage")) logerr(err, ++exitstat);
	    err = rec->get_end(util);				logerr(err, ++exitstat);
	    if (strcmp((char*)util, "garbage")) logerr(err, ++exitstat);
	    err = rec->get_link(util);				logerr(err, ++exitstat);
	    if (strcmp((char*)util, "garbage")) logerr(err, ++exitstat);
	    ch1 = rec->dir();
	    if (ch1 != dir[0]) logerr(err, ++exitstat);
	}
	else {
	    toggle = 1;
	    rec->set_linkkey(kp);
	    err = db->read((_Tt_record *) rec.c_pointer());	logerr(err, ++exitstat);
	    err = rec->get_end(util);				logerr(err, ++exitstat);
	    if (strcmp((char*)util, "garbage")) logerr(err, ++exitstat);
	    err = rec->get_end(util);				logerr(err, ++exitstat);
	    if (strcmp((char*)util, "garbage")) logerr(err, ++exitstat);
	    err = rec->get_link(util);				logerr(err, ++exitstat);
	    if (strcmp((char*)util, "garbage")) logerr(err, ++exitstat);
	}
	err = db->remove((_Tt_record *) rec.c_pointer());	logerr(err, ++exitstat);
    }

    for (i = 0; i < MAXC; ++i) {

	(void) get_next_char(ch);

	if (toggle) {

	    toggle = 0;
	    rec->set_endkey(ch);
	    (void) get_next_dir(dir);
	    rec->set_dir(dir[0]);
	    err = db->read((_Tt_record *) rec.c_pointer());	logerr(err, ++exitstat);
	    err = rec->get_end(util);				logerr(err, ++exitstat);
	    if (strcmp((char*)util, "garbage")) logerr(err, ++exitstat);
	    err = rec->get_end(util);				logerr(err, ++exitstat);
	    if (strcmp((char*)util, "garbage")) logerr(err, ++exitstat);
	    err = rec->get_link(util);				logerr(err, ++exitstat);
	    if (strcmp((char*)util, "garbage")) logerr(err, ++exitstat);
	    ch1 = rec->dir();
	    if (ch1 != dir[0]) logerr(err, ++exitstat);
	}
	else {
	    toggle = 1;
	    rec->set_linkkey(ch);
	    err = db->read((_Tt_record *) rec.c_pointer());	logerr(err, ++exitstat);
	    err = rec->get_end(util);				logerr(err, ++exitstat);
	    if (strcmp((char*)util, "garbage")) logerr(err, ++exitstat);
	    err = rec->get_end(util);				logerr(err, ++exitstat);
	    if (strcmp((char*)util, "garbage")) logerr(err, ++exitstat);
	    err = rec->get_link(util);				logerr(err, ++exitstat);
	    if (strcmp((char*)util, "garbage")) logerr(err, ++exitstat);
	}
	err = db->remove((_Tt_record *) rec.c_pointer());	logerr(err, ++exitstat);
    }
}

static void write_5(_Tt_db_ptr db1,
			_Tt_docoid_path_record_ptr d_rec,
			_Tt_db_ptr db2,
			_Tt_oid_container_record_ptr c_rec)
{
    int i;
    int reset = 1;
    _Tt_dm_status err;
    char path[MAXPATH];

    void logerr(_Tt_dm_status, int);
    void logcheckpoint(int);
    void initialize_fetch();
    int get_next_path(char*);
    _Tt_key_ptr get_next_key(int);

    // Read the oid_container recored, and use them to set docoid_path values

    logcheckpoint(37);

    initialize_fetch();

    int toggle = 0;
    c_rec->reset();
    for (i = 0; i < MAXI; ++i) {

	_Tt_key_ptr kp = get_next_key(reset);
        reset = 0;

	if (toggle)
	    toggle = 0;
	else {
	    toggle = 1;
            c_rec->reset();
	    c_rec->set_dockey(kp);
	}
	err = db2->read((_Tt_record *) c_rec.c_pointer());	logerr(err, ++exitstat);
	d_rec->set_docoid_key(c_rec->oidkey());
	(void) get_next_path(path);
	d_rec->set_path(path);
	d_rec->setnew();
	err = db1->write((_Tt_record *) d_rec.c_pointer());	logerr(err, ++exitstat);
    }
}

static void delete_5(_Tt_db_ptr db1,
			_Tt_docoid_path_record_ptr d_rec,
			_Tt_db_ptr db2,
			_Tt_oid_container_record_ptr c_rec)
{
    int i;
    int reset = 1;
    _Tt_key_ptr kp;

    void logerr(_Tt_dm_status, int);
    void logcheckpoint(int);
    void initialize_checks();
    int check_char_data(char*, char*);
    int check_path(char*, int*);
    _Tt_key_ptr get_next_key(int);

    int toggle = 0;
    _Tt_key_ptr k1;
    _Tt_key_ptr k2;
    _Tt_dm_status err;

    logcheckpoint(40);

    initialize_checks();

    for (i = 0; i < MAXI; ++i) {

	kp = get_next_key(reset);
	reset = 0;

	if (toggle)
	    toggle = 0;
	else {
	    toggle = 1;
	    c_rec->set_dockey(kp);
	    d_rec->set_docoid_key(kp);
	}

        c_rec->reset();
        d_rec->reset();
        err = db2->read((_Tt_record *) c_rec.c_pointer());	logerr(err, ++exitstat);
        err = db1->read((_Tt_record *) d_rec.c_pointer());	logerr(err, ++exitstat);
	check_path((char*) d_rec->path(), (int*) &err);		logerr(err, ++exitstat);

	err = db1->remove((_Tt_record *) d_rec.c_pointer());	logerr(err, ++exitstat); 
	err = db2->remove((_Tt_record *) c_rec.c_pointer());	logerr(err, ++exitstat); 
        c_rec->reset();
    }

    logcheckpoint(41);
}

static void initialize_fetch()
{
    fclose(i_fp);
    fclose(c_fp);
    fclose(v_fp);
    fclose(d_fp);
    fclose(p_fp);

    icount = ccount = dcount = vcount = pcount = 0;
    i_fp = fopen("/var/tmp/ifile.dat", "r");
    c_fp = fopen("/var/tmp/cfile.dat", "r");
    v_fp = fopen("/var/tmp/vfile.dat", "r");
    d_fp = fopen("/var/tmp/dfile.dat", "r");
    p_fp = fopen("/var/tmp/pfile.dat", "r");
}

static int get_next_num_key()
{
    if (icount++ >= MAXI)
	return 0;
    else {
	int i;
	fscanf(i_fp, "%d", &i);
	return i;
    }
}

static int get_next_char(char* s)
{
    if (ccount++ >= MAXC)
	return 0;
    else {
	fscanf(c_fp, "%s", s);
	return 1;
    }
}

static int get_next_charval(char* s, int* i)
{
    if (vcount++ >= MAXV) {
	*i = 0;
	return 0;
    }
    else {
	*i = (int) DM_OK;
	fscanf(v_fp, "%s", s);
	int len = strlen(s);
	if (len > MAXVAL) len = MAXVAL;
	*i = len;
	s[MAXVAL] = '\0';
	return 1;
    }
}

static int get_next_dir(char* s)
{
    if (dcount++ >= MAXD)
	return 0;
    else {
	fscanf(d_fp, "%s", s);
	s[1] = '\0';
	return 1;
    }
}

static int get_next_path(char* s)
{
    if (pcount++ >= MAXP)
	return 0;
    else {
	fscanf(p_fp, "%s", s);
	return 1;
    }
}

static void initialize_checks()
{
    void initialize_fetch();

    initialize_fetch();
}

static int check_key_num(_Tt_key_ptr kp, int* ip)
{
    short qx1;
    short qx2;

    int get_next_num_key();

    qx1 = get_next_num_key();
    qx2 = kp->version_number();
    if (qx1 == qx2) return 1;
//    if (get_next_num_key() == kp->version_number()) return 1;
    *ip = 10000;
    return 0;
}

static int check_char_data(char* s1, char* s2)
{
    int get_next_char(char*);
    int get_next_charval(char*, int*);

    char str[MAXCHAR];
    char val[MAXVAL];

    if (get_next_char(str)) {

	if (s2) {

	    int len;
	    if (get_next_charval(val, &len)) {

		if (!strcmp(str, s1) && !strcmp(val, s2)) return 1;
		return 0;
	    }
	    else
		return 0;
	}
	else {

	    if (strcmp(str, s1)) return 1;
	    return 0;
	}
    }
    else
	return 0;
}

static int check_num(int num, int* err)
{
    int get_next_num_key();

    int next;
    if (next = get_next_num_key()) {

	if (next == num) {
	    *err = (int) DM_OK;
	    return 1;
	}
	else {
	    *err = 10000;
	    return 0;
	}
    }
    else {
	*err = 11000;
	return 0;
    }
}

static int check_dir(char d, int* err)
{
    int get_next_dir(char*);

    char next[2];
    if (get_next_dir(next)) {

	if (next[0] == d) {
	    *err = (int) DM_OK;
	    return 1;
	}
	else {
	    *err = 10000;
	    return 0;
	}
    }
    else {
	*err = 11000;
	return 0;
    }
}

static int check_path(char* p, int* err)
{
    int get_next_dir(char*);

    char next[MAXPATH];
    if (get_next_path(next)) {

	if (!strcmp(p, next)) {
	    *err = (int) DM_OK;
	    return 1;
	}
	else {
	    *err = 10000;
	    return 0;
	}
    }
    else {
	*err = 11000;
	return 0;
    }
}

static int check_char_key(_Tt_key_ptr kp, int* err)
{
    int get_next_char(char*);

    char c1[MAXCHAR];
    char* c2;
    if (get_next_char(c1)) {

	c2 = kp->content() + OID_KEY_LENGTH;
	if (!strcmp(c2, c1)) {
	    *err = (int) DM_OK;
	    return 1;
	}
	else {
	    *err = 10000;
	    return 0;
	}
    }
    else {
	*err = 11000;
	return 0;
    }
}

static void close_files()
{
    fclose(i_fp);
    fclose(c_fp);
    fclose(v_fp);
    fclose(d_fp);
    fclose(p_fp);
}

static void logerr(_Tt_dm_status stat, int errstat)
{
    if (stat != DM_OK)
	fprintf(fp, "ERROR %d, status is %d\n", stat, errstat);
}

static void logcheckpoint(int checkpoint)
{
    fprintf(fp, "*****************CHECKPOINT %d\n", checkpoint);
}

static void init_keylist()
{
    short num = 1;
    keylist*	prev = NULL;
    keylist*	kl = NULL;

    while (num++ <= MAXI) {

	kl = new keylist;
	_Tt_key_ptr kp1(new _Tt_key(num));
	kl->kp = kp1;
	kl->next = prev;
	prev = kl;
    }
    klist = kl;
}

static _Tt_key_ptr get_next_key(int reset)
{
    static keylist* kl;
    keylist* kl1;

    if (reset) kl = klist;

    kl1 = kl;
    kl = kl->next;
    return kl1->kp;
}
