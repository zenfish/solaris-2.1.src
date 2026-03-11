static char     sccsid[] = "@(#)fstest.c 3.62 6/4/92 Copyright 1984 Sun Micro";
 /*
 * this progam writes two files with random data, and then compares them. 
 * The file sizes are either 1/2MB or 1/4MB each depending on the amount
 * of space available on the media.
 * If any errors occur in the process, we log errors and stop. 
 */

#include <stdio.h>
#include <string.h>
#ifdef	 SVR4
#include <unistd.h>
#endif	 SVR4
#include <sys/types.h>
#include <sys/errno.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/ioctl.h>
#ifdef	 SVR4
#include <sys/fcntl.h>
#else
#include <sys/file.h>
#endif	 SVR4
#include <sys/param.h>

#ifdef   SVR4
#include <sys/fs/ufs_fs.h>
#include <sys/statvfs.h>
#include <sys/statfs.h>
#else
#include <ufs/fs.h>
#include <sys/vfs.h>
#endif	 SVR4

#include <sys/mount.h>
#ifdef	 SVR4
#include <sys/dkio.h>
#include <sys/mntent.h>
#include <sys/mnttab.h>
#else
#include <sun/dkio.h>
#include <mntent.h>
#endif	 SVR4
#include "fstest.h"
#include "fstest_msg.h"
#include "sdrtns.h"             /* sundiag standard header file*/
#include "../../../lib/include/libonline.h"   /* online library include */

#define MAXTRIES 300
#define TIME_MAX 16

extern char	*sys_errlist[];
extern int      process_disk_args();
extern int	routine_usage();
extern int      errno;                      /* system error number */
extern char    *mktemp();

int             auto_mount = 0;
int             files_open = 0, ind;
int		display_read_data = FALSE, sd_quick_test = FALSE;
int             file1_bad = FALSE, reread_block = FALSE;
int             cmp_error = FILE1_CMP_ERROR;
int             recompare = FALSE, already_recompared = FALSE;
int             reread = FALSE, read_retry = FALSE;
int             data_pattern = 100, usr_selected_pattern = FALSE;
int		return_code = 0, failed = FALSE;
int 		bsize = BSIZE, maxblock = MAXBLOCK;
int		in_mtabsem = 0, chkin = 0 ;
char		partition = 'x' ;	/* an impossible partition */

char		device_diskname[32]="";
char	       *device = device_diskname;
char		diskname[32];
char            *name1, *name2;
char		tmp_dir[100];

u_long          pattern, block_patterns[MAXBLOCK];
u_long          d_buf[3][BSIZE / sizeof(u_long)];
#ifdef SVR4
u_long     *b1 = d_buf[0], *b2 = d_buf[1], *b3 = d_buf[2];
#else
int u_long     *b1 = d_buf[0], *b2 = d_buf[1], *b3 = d_buf[2];
#endif SVR4

main(argc, argv)
    int             argc;
    char           *argv[];
{
    int		i;
    int		pid, cpattern;

    versionid = "3.51"; 		/* SCCS version id */
    diskname[0] = '\0';         /* initialize to null string */
    device_name = device;

    in_mtabsem=0 ;
    test_init(argc, argv, process_disk_args, routine_usage, test_usage_msg);
    strcpy(diskname, device);
    init_mtabsem() ;
    init_db();
    srand48(getpid());
    get_devices(diskname);

    strcpy(device, testing.device);

    if (!testing.file1_created) {
		name1 = testing.name1;
		name2 = testing.name2;
		name1 = mktemp(name1);
		name2 = mktemp(name2);
        }
        send_message(0, VERBOSE, open_file_msg, device, 
                     testing.name1, testing.name2);

	enter_critical(); /* enter critical code area */
        if ((testing.fd1=open(testing.name1,OMODE1,0660)) == EOF)
            send_message(-FILE1_OPEN_ERROR, ERROR, flag_err_msg, "open",
                         testing.name1, device, errmsg(errno));
	testing.file1_created = TRUE;
	files_open++;

	if ((testing.fd2=open(testing.name2,OMODE1,0660)) == EOF)
            send_message(-FILE2_OPEN_ERROR, ERROR, flag_err_msg, "open",
                         testing.name2, device, errmsg(errno));
	testing.file2_created = TRUE;
	testing.blocks_written = 0;
	files_open++;
	exit_critical(); /* exit critical code area */

    if (!usr_selected_pattern) {
        if (++data_pattern > DATA_RANDOM)
	    data_pattern = DATA_SEQUENTAL;
         pattern = -1;
    }

    cpattern = -1;
    pid = getpid();

    while (files_open) {
        switch (data_pattern) {
        case DATA_SEQUENTAL:
	    cpattern++;

       /*
	* The pattern will contain the
	* pid in upper 16 bits and block 
	* number in lower 16 bits of word.
	* Start with pattern = 0x----0000
	* End with pattern   = 0x----03ff
	* (The hyphens will have the pid)
	* The layout of each pattern will be
	*
	*       31                                     0
	*        |                                     |
	* WORD  [....|....|....|....|....|....|....|....]
        *	 <------ pid ----- > < --- blkno. ---- >
	*
	* Each block is 512 Bytes. The test writes 1024
	* blocks. So it will write 1/2 MB of data into 
	* each file.
	*/

	    pattern = ((pid&0xffff) << 16) | (cpattern&0xffff);
	    break;
        case DATA_ZERO:
	    pattern = 0;
	    break;
        case DATA_ONES:
	    pattern = 0xffffffff;
	    break;
        case DATA_A:
	    pattern = 0xaaaaaaaa;
	    break;
        case DATA_5:
	    pattern = 0x55555555;
	    break;
        case DATA_RANDOM:
	    pattern = lrand48();
        }
        lfill(b1, bsize, pattern);

	if (testing.fd1) {
	        strcpy(device, testing.device);
	        block_patterns[testing.blocks_written] = pattern;
	        if (write(testing.fd1, b1, bsize) != bsize) 
		    transfer_error("Write", testing.name1,
			           FILE1_WRITE_ERROR, 
                                   testing.blocks_written);
	        if (write(testing.fd2, b1, bsize) != bsize) 
		    transfer_error("Write", testing.name2,
			           FILE2_WRITE_ERROR, 
                                   testing.blocks_written);
	        if (++testing.blocks_written >= testing.blocks) {
		   send_message(0, VERBOSE, "Closing %s, blocks written = %d.",
                                testing.device, 
                                testing.blocks_written);
	            if (testing.fd1 = close(testing.fd1)) 
                        send_message(-FILE1_CLOSE_ERROR, ERROR, flag_err_msg, 
                                     "close", testing.name1, device, 
                                     errmsg(errno));
		    files_open--;
		    if (testing.fd2 = close(testing.fd2)) 
                        send_message(-FILE2_CLOSE_ERROR, ERROR, flag_err_msg, 
                                     "close", testing.name2, device, 
                                     errmsg(errno));
		    files_open--;
	        }
	}
    }
    strcpy(device, testing.device);
    enter_critical(); /* enter critical code area */
    if ((testing.fd1 = open(testing.name1, OMODE2)) == EOF)
            send_message(-FILE1_REOPEN_ERROR, ERROR, flag_err_msg, "reopen",
                         testing.name1, device, errmsg(errno));
	files_open++;
	if ((testing.fd2 = open(testing.name2, OMODE2)) == EOF)
            send_message(-FILE2_REOPEN_ERROR, ERROR, flag_err_msg, "reopen",
                         testing.name2, device, errmsg(errno));
	testing.blocks_read = 0;
	files_open++;
    exit_critical();

    while (files_open) {
	if (testing.fd1) {
	        strcpy(device, testing.device);
	        lfill(b3, bsize, block_patterns[testing.blocks_read]);
		if (read_retry) 
                    send_message(0, ERROR, reread_err_msg,
                                 testing.blocks_read, device);
		if (read(testing.fd1, b1, bsize) != bsize) 
		    transfer_error("Read", testing.name1,
			         FILE1_READ_ERROR, testing.blocks_read);
	        file1_bad = lcmp(b1, b3, bsize);
		if (read(testing.fd2, b2, bsize) != bsize) 
		    transfer_error("Read", testing.name2,
			         FILE2_READ_ERROR, testing.blocks_read);
		if ((ind = lcmp(b1, b2, bsize)) || file1_bad) {
		    compare_error();
		    while (recompare) {
		        recompare = FALSE;
                        send_message(0, ERROR, recompare_msg,
                                     testing.blocks_read, device);
		        file1_bad = lcmp(b1, b3, bsize);
		        if ((ind = lcmp(b1, b2, bsize)) || file1_bad) 
			    compare_error();
		        else
                            send_message(0, ERROR, good_recomp_msg,
				         testing.blocks_read, device);
		    }
	        } else if (read_retry) {
		    read_retry = FALSE;
                    send_message(0, ERROR, recompare2_msg,
		                 testing.blocks_read, device);
	        }
	        if (++testing.blocks_read >= testing.blocks) {
		    send_message(0,VERBOSE,"Closing %s, blocks read = %d.",
                            testing.device, testing.blocks_read);

		    if (testing.fd1 = close(testing.fd1)) 
                        send_message(-FILE1_RECLOSE_ERROR, ERROR, flag_err_msg,
                                     "reclose", testing.name1,
                                     device, errmsg(errno));
		    files_open--;
		    if (testing.fd2 = close(testing.fd2)) 
                        send_message(-FILE2_RECLOSE_ERROR, ERROR, flag_err_msg,
                                     "reclose", testing.name2,
                                     device, errmsg(errno));
		    files_open--;
		}
	    }
	    if (reread_block)
	    {
	        reread_block = FALSE;
		i--;
	    }
    }

    enter_critical();
    clean_up();
    exit_critical();
    sleep(10);

    if (failed) 
	exit(return_code);
    test_end();		/* Sundiag normal exit */
}

/* 
 *	get_dir_frm_mtab():is passed a diskname("sd0" or "id001") and a 
 *	partition ('a' to 'h'), it then check /etc/mtab for a match.
 *	return_code : 0 - find a match and have enough space
 *		     <0 - some error conditions, see error code
 */
get_dir_frm_mtab(name,part)
char	*name, part;
{
	FILE	*mtabp;
	int length;
#	ifdef SVR4
	struct mnttab mnt;
	int  maj,min,mtabmaj,mtabmin ;
	char devbuf[40] ;

    	sync();
	if ( strncmp(name,"di",2) == 0 )
	    sprintf(devbuf,"/dev/%s",name);
	else
	    sprintf(devbuf,"/dev/dsk/%ss%c",name,part);
	if ( getmajmin(devbuf,&maj,&min) < 0 )
	    return(-NO_FILE_SYS);
    	if ((mtabp = fopen("/etc/mnttab","r")) == NULL)
	    send_message(-FS_PROBE_ERROR, ERROR, mount_err_msg, name);
    	length = strlen(name);
    	while ((getmntent(mtabp,&mnt)) != -1) {
	    if (!strcmp(mnt.mnt_fstype, MNTTYPE_UFS)) 
	    { 
		/* 4.2 file system only */
		getmajmin(mnt.mnt_special,&mtabmaj,&mtabmin);
		if (maj == mtabmaj )	/* same major number */
		{
		    if ( min == mtabmin ) 
		    { 
		    	if (strstr(mnt.mnt_mntopts, MNTOPT_RW) != NULL) 
		    	{ 
		    	    /* be writable */
			    fclose(mtabp) ;
		    	    return(do_stat(mnt.mnt_mountp, mnt.mnt_special));
	   	    	}
		    	else  {
			    fclose(mtabp) ;
		            return(-NOT_WRITABLE_ERROR);
			}
		    }
		    else
		    {
		    	/* check if 'c'(whole disk) is mounted */
			if ( (min/8) == (mtabmin/8) && (mtabmin%8) == 2 ) {
			    do_stat(mnt.mnt_mountp,mnt.mnt_special);
			    fclose(mtabp) ;
			    return(-C_ALREADY_MOUNTED) ;
			}
		    }
		}
	    }
	}
	fclose(mtabp) ;
	return(-NO_MATCH_IN_MTAB);
#else
	struct mntent	*mnt;

   	/*
   	 * Initially set return_code to a sentinel value so that
   	 * we know whether we have status yet.
   	 */

	sync();
	if ((mtabp = setmntent(MOUNTED, "r")) == NULL)
	    send_message(-FS_PROBE_ERROR, ERROR, mount_err_msg, name);

	length = strlen(name);
	while ((mnt = getmntent(mtabp)) != NULL) {
	    if (!strcmp(mnt->mnt_type, MNTTYPE_42)) 
	    {   
		/* 4.2 file system only */
		if (!strncmp(mnt->mnt_fsname+5, name, length)) 
		{   
		    /* the right drive */
		    if ( mnt->mnt_fsname[strlen(mnt->mnt_fsname)-1] == part )
		    {   
			/* right partition */
		    	if ( hasmntopt(mnt, MNTOPT_RW) == (char *)0 ) 
			{
			    /* must not be writable */
	   		    return(-NOT_WRITABLE_ERROR);
			}
			else
			{
			    /* must have enough space */
			    return(do_stat(mnt->mnt_dir, mnt->mnt_fsname));
			}
		    }
		    else
		    {
			/* check if 'c'(whole disk) is mounted */
		    	if ( mnt->mnt_fsname[strlen(mnt->mnt_fsname)-1] == 'c' ) {
			    do_stat(mnt->mnt_dir,mnt->mnt_fsname);
			    return(-C_ALREADY_MOUNTED) ;
		    	}
		    }
      		}
	    }
	} 
  	endmntent(mtabp);
	return(-NO_MATCH_IN_MTAB);
#	endif SVR4
}

do_stat(dir,name)
char *dir, *name;
{
# ifdef SVR4
  struct statvfs fs ;
# else
  struct statfs	fs;
# endif
  int free;

# ifdef SVR4
  if (statvfs(dir,&fs) < 0)
# else
  if (statfs(dir, &fs) < 0) 
# endif
    send_message(-FS_PROBE_ERROR, ERROR, free_err_msg, name,errno);
  else {
#ifdef SVR4
    if ((free = fs.f_bavail*fs.f_frsize/1024) >= 1024) {
#else SVR4
    if ((free = fs.f_bavail*fs.f_bsize/1024) >= 1024) {
#endif SVR4
      if (free < 2048) {
        maxblock = 10;
      }
      strcpy(testing.directory, dir);
      if ( auto_mount == FALSE )
      		strcat(testing.directory, mktemp("/tmp_dir_XXXXXX"));
      if (access(testing.directory, F_OK)) {
	  enter_critical();
	  if (mkdir(testing.directory, 0600) < 0 ) {
	      exit_critical();
	      send_message(-FAIL_MKDIR,ERROR,"fail mkdir %s",testing.directory);
	  }
	  testing.directory_created = TRUE;
	  exit_critical();
      }
      testing.space = free;
      return(0);  /* must be enough free blocks */
    }
    else {
	/* must be not enough free blocks */
	return(-NOT_ENOUGH_FREE_ERROR);
    }
  }
}

pick_a_partition(disk)
char *disk ;
{
	char anchor, part ;
	char path[50] ;
	/* pick a random starting partition */
#	ifdef SVR4
	anchor = part = (lrand48() % 8) + '0' ; 
	do 
	{
	    if ( part != '1' && part != '2' ) /* skip b(swap),c(for now) */
	    {
		return_code = get_dir_frm_mtab(disk,part) ;
		if ( return_code == 0 ) {
		    partition = part ;
		    return ;
		}
	    	else if ( abs(return_code) == C_ALREADY_MOUNTED ) {
		   partition = '2' ; 
		   return_code = 0 ;
		   return ;
		}
		else if ( abs(return_code) == NO_MATCH_IN_MTAB )
		{
              	    return_code = auto_mnt(disk,part);
		    printf("pick,auto_mnt,ret=%d\n",return_code);
		    if ( return_code == 0 ) {
			partition = part ;
			return ;
		    }
		}
	    }
	    part++ ;
	    if ( part == '8' ) part = '0' ;
	}
	while ( part != anchor );
#	else
	anchor = part = (lrand48() % 8) + 'a' ; 
	do 
	{
	    if ( part != 'b' && part != 'c' ) /* skip b(swap),c(for now) */
	    {
		return_code = get_dir_frm_mtab(disk,part) ;
		if ( return_code == 0 ) {
		    partition = part ;
		    return ;
		}
	    	else if ( abs(return_code) == C_ALREADY_MOUNTED ) {
		   partition = 'c' ; 
		   return_code = 0 ;
		   return ;
		}
		else if ( abs(return_code) == NO_MATCH_IN_MTAB )
		{
		    return_code = auto_mnt(disk,part);
		    if ( return_code == 0 ) {
			partition = part ;
			return ;
		    }
		}
	    }
	    part++ ;
	    if ( part == 'i' ) part = 'a' ;
	}
	while ( part != anchor );
#	endif
	if ( part == anchor ) return_code = -FAIL_ALL ;
}
/*
 *	get_device() is passed a diskname(sd0,id001..)
 *	It then decide a most suitable partition for fstest. 
 *	It picks a random starting partition and go through all partitions
 *	(wrap around). 
 *	(1) if a partition is already mounted and has enough space, use it
 *	(2) if ,during /etc/mtab search, find partitin 'c' of the same disk
 * 	    is mounted, use it
 *	(3) try partition 'c' last
 *
 *	*NOTE*
 *	Since semaphor is used, make sure unlock it before error causes
 *	early exit.
 */

get_devices(diskname)
char	*diskname;
{
	char anchor, part ;

	strcpy(testing.device, diskname);

	mtabsem_p() ;
	in_mtabsem = 1 ;
	if ( partition != 'x' )	{ /* user specify partition */
	    return_code = get_dir_frm_mtab(diskname,partition);
	    if ( abs(return_code) == NO_MATCH_IN_MTAB ) {
#		ifdef SVR4
		if ( partition == '2' )
		    send_message(-MUST_MAN_MNT_C,ERROR,"Partition 2 must be manually mounted");
#		else
		if ( partition == 'c' )
		    send_message(-MUST_MAN_MNT_C,ERROR,"Partition c must be manually mounted");
#		endif
		return_code = 0 ;
		return_code = auto_mnt(diskname,partition);
	    }
	}
	else 	/* wildcard partition */
	    pick_a_partition(diskname);

	if ( return_code < 0 )
		error_exit(diskname);

	send_message(0,VERBOSE,"Using partition %c for testing",partition);
	/* 
	 * need to check if rawtest has a r/w on this partition
	 */
	if ( rawtestrw(diskname,partition,1) < 0 )
	    send_message(-RAW_RW,ERROR,"r/w is on /dev/r%s%c",diskname,partition);
	chkin = 1 ;
	in_mtabsem = 0 ;
	mtabsem_v();
	if (testing.space > maxblock)
	    testing.blocks = maxblock;
	else
	    testing.blocks = testing.space;

	testing.fd1 = 0;
	strcpy(testing.name1, testing.directory);
	strcat(testing.name1, "/");
	strcat(testing.name1, NAME1);
	testing.file1_created = FALSE;
	testing.fd2 = 0;
	strcpy(testing.name2, testing.directory);
	strcat(testing.name2, "/");
	strcat(testing.name2, NAME2);
	testing.file2_created = FALSE;
	testing.blocks_written = 0;
	testing.blocks_read = 0;

	if (quick_test || sd_quick_test)
	    testing.blocks = 2;
	send_message(0, DEBUG, debug_info_msg, testing.device,
                     testing.directory, testing.space,
                     testing.blocks, testing.fd1,
                     testing.name1, testing.file1_created,
                     testing.fd2, testing.name2,
                     testing.file2_created, 
                     testing.blocks_written,testing.blocks_read);
}

transfer_error(type, filename, code, rec)
    char           *type;
    char           *filename;
    int             code, rec;
{
    send_message(-code, ERROR, transfer_err_msg, type, device, filename, 
                 rec, errmsg(errno));
}

compare_error()
{
char		msg_buffer[100];
char		*msg = msg_buffer;
    if (file1_bad) {
	ind = file1_bad;
	file1_bad = FALSE;
	cmp_error = FILE1_BAD;
	sprintf(msg, "'%s'", testing.name1);
    } else
	sprintf(msg, "between '%s' and '%s'",
		testing.name1, testing.name2);

    if (display_read_data || run_on_error) {
	failed = TRUE;
	return_code = cmp_error;
        send_message(0, ERROR, "Compare error on %s %s, blk %d, offset %d.", device, msg, testing.blocks_read, bsize - sizeof(u_long) * ind);	/* compare error */
        display_data();
    } else
        send_message(-cmp_error, ERROR, "Compare error on %s %s, blk %d, offset %d.", device, msg, testing.blocks_read, bsize - sizeof(u_long) * ind);
}

display_data()
{
    int             i;
    char            ch[20];

    send_message(0, CONSOLE, display1_msg, testing.blocks_read, device,
                 block_patterns[testing.blocks_read]);
    send_message(0, CONSOLE, display2_msg, device, testing.name1);

    for (i = 0; i < 8; i++) {
        send_message(0, CONSOLE, data_msg, d_buf[0][i + 
                     ((bsize - sizeof(u_long) * ind) / sizeof(u_long))]);
    }

    send_message(0, CONSOLE, display2_msg, device, testing.name2);

    for (i = 0; i < 8; i++) {
        send_message(0, CONSOLE, data_msg, d_buf[1][i + 
                     ((bsize - sizeof(u_long) * ind) / sizeof(u_long))]);
    }

    send_message(0, CONSOLE, "\n");

    if (!run_on_error) {
        send_message(0, CONSOLE, "\nContinue check? y/n: ");
	scanf("%s", ch);
	if (ch[0] == 'n') {
            send_message(0, CONSOLE, "Remove test files? y/n: ");
	    scanf("%s", ch);
	    if (ch[0] == 'y') {
		clean_up();
		exit(cmp_error);
	    } else
		exit(LEAVE_FILES);
	}
        send_message(0, CONSOLE, "Redo the compare? y/n ");
	scanf("%s", ch);
	if (ch[0] == 'y') {
	    recompare = TRUE;
	} else {
            send_message(0, CONSOLE, "Reread the same blocks? y/n ");
	    scanf("%s", ch);
	    if (ch[0] == 'y') {
		lseek(testing.fd1, -(bsize), 1);
		lseek(testing.fd2, -(bsize), 1);
		testing.blocks_read--;
		reread_block = TRUE;
		read_retry = TRUE;
	    } else
		read_retry = FALSE;
	}
    } else {	/* run_on_error */
	if (!already_recompared) {
	    already_recompared = TRUE;
	    recompare = TRUE;
	} else {
	    if (!reread) {
		reread = TRUE;
		lseek(testing.fd1, -(bsize), 1);
		lseek(testing.fd2, -(bsize), 1);
		testing.blocks_read--;
		reread_block = TRUE;
		read_retry = TRUE;
	    } else {
		read_retry = FALSE;
		already_recompared = FALSE;
		reread = FALSE;
                send_message(0, CONSOLE, continue_msg);
	    }
	}
    }
}

/*
 * lcmp : compares the contents of two memory buffers, one 32-bit(u_long)
 * word at a time. This comparison starts at the low end of the buffer, and
 * proceeds towards high. 
 *
 *
 * return : the size of the buffer, in the unit of 32-bit(u_long), less the
 * offset from starting address to the first location that does not compare.
 * 0 if everything compares. 
 *
 * note: the residue(after divided by sizeof(u_long)) won't be compared. 
 */
lcmp(add1, add2, count)
    register u_long *add1, *add2;
    register u_long count;
{
    count /= sizeof(u_long);	       /* to be sure */

    while (count--)
	if (*add1++ != *add2++)
	    return (++count);

    return (0);				       /* everything compares */
}

/*
 * lfill : fills "count" bytes of memory, starting at "add" with "pattern"
 * ,32-bit (u_long) word at a time. The residue(after divided by
 * sizeof(u_long)) will not be filled. 
 *
 * return: this function always return the integer -1. 
 */
int 
lfill(add, count, pattern)
    register u_long *add;
    register u_long count, pattern;
{
    count /= sizeof(u_long);	       /* to be sure */

    while (count--)
	*add++ = pattern;
}

process_disk_args(argv, arrcount)
    char    *argv[];
    int     arrcount;
{

     if (strncmp(argv[arrcount], "p=", 2) == 0) {
         usr_selected_pattern = TRUE;
         if (argv[arrcount][2] == 's') 
             data_pattern = DATA_SEQUENTAL;
         if (argv[arrcount][2] == '0')
             data_pattern = DATA_ZERO;
         if (argv[arrcount][2] == '1')
             data_pattern = DATA_ONES;
         if (argv[arrcount][2] == 'a') 
             data_pattern = DATA_A;
         if (argv[arrcount][2] == '5') 
             data_pattern = DATA_5;
         if (argv[arrcount][2] == 'r') 
             data_pattern = DATA_RANDOM;
     } 
     else if (strncmp(argv[arrcount],"D=", 2) == 0) 
     {
#	 ifdef SVR4
         strcpy(device, &argv[arrcount][2]);  /* set diskname */
	 if ( strncmp("diskette",&argv[arrcount][2],8) == 0 )
	    partition = '0' ;
#	 else
         strcpy(device, &argv[arrcount][2]);  /* set diskname */
	 if ( strncmp(device,"fd",2) == 0 )
	    partition = 'a' ;
	  /* 
	     Hard-code partition for floppy to 'a'(bug#1085771) 
	     Hai: 3/10/92 
	   */
#	  endif
          verbose = FALSE;
     }
     else if (strncmp(argv[arrcount],"P=", 2) == 0) 
     {
	partition = argv[arrcount][2];
#	ifdef SVR4
	if ( partition >= 'a' && partition <= 'h' )
	    partition -= ( 'a' - '0' ) ;
	if ( strncmp(device,"diskette",8) == 0 )
            partition = '0' ;
#	else
	if ( strncmp(device,"fd",2) == 0 )
	    partition = 'a' ;
	/*
	   Hard-code partition for floppy to 'a'(bug#1085771) 
	   Hai: 3/10/92 
	*/
#	endif
     }
     else
	 return (FALSE);

     return (TRUE);
}

routine_usage()
{
    (void) send_message(0, CONSOLE, routine_msg);
}

has_fs(path)
char *path ;
{
	int fd ;
	struct fs fs;

	/* check to see if a file system exists here. */
	if ( (fd = open(path, O_RDWR)) > 0 ) { /* open succeeded*/
	    lseek(fd, BBSIZE, 0); /* Go to start of super block */
	    if ( read(fd, &fs, sizeof(fs)) < 0 ) {
		printf("fail read fs\n");
		return(-2);
	    }
	    close(fd);
	    if ( fs.fs_magic != FS_MAGIC ) {/* No fs */
		return(-NOFS_ERROR); 
	    }
	}
	else { 		/* Partition does not exist! */
	    return(-OPENDEV_ERROR);
	}
	return(0);
}

/*
 *    Auto_mnt() is passed a diskname(sd0,id00c..) and partion('a' to 'h').
 *	It than tries to (1) check if a file system exist (2) mount it
 *	(3) enough space available for two temp file(~2 MB).
 *
 * 	return  0 - success
 *	       <0 - the absolute value is the error code.
 */
auto_mnt(name,partn)
char *name, partn;
{
	char nbuf[25];
	int code ;

#	ifdef SVR4
	if ( strncmp(name,"di",2) == 0 )
            sprintf(nbuf, "/dev/%s",name);
	else
            sprintf(nbuf, "/dev/dsk/%ss%c", name, partn);
#	else
        sprintf(nbuf, "/dev/%s%c", name, partn);
#	endif

	if ((code = has_fs(nbuf)) < 0 )
	    return(code);

	/* Build the temporary directory name */
#	ifdef SVR4
	sprintf(tmp_dir,"/%ss%c.XXXXXX", name, partn);
#	else
	sprintf(tmp_dir,"/%s%c.XXXXXX", name, partn);
#	endif
	strcpy(tmp_dir,mktemp(tmp_dir));
    
	/* Now that the device exists, try mounting it! */
	if ( (code = mnt(nbuf)) < 0 )
	    return(code);
	else
	{   /* check for enough space */
	    code = do_stat(tmp_dir, nbuf);
	    if (code < 0) {
		auto_mount = FALSE;
		unmnt(tmp_dir);
	    }
	    return(code) ; /* Success! */
	}
}

/*
 * The actual mount.
 */
mnt(nbuf)
char *nbuf;
{
#	ifndef SVR4
        struct ufs_args args;
#	endif

	enter_critical(); /* enter critical code area */
	mkdir(tmp_dir, 0600);
	send_message(0,VERBOSE,"automount %s onto %s",nbuf,tmp_dir);
#	ifdef SVR4
	if ( mount(nbuf,tmp_dir, 0) )
#	else
	args.fspec = nbuf;
	if ( mount(MNTTYPE_42, tmp_dir, M_NEWTYPE, &args) )
#	endif SVR4
	{	/* problems mounting? */
	    send_message(0,VERBOSE,"fail automount %s onto %s:%s",nbuf,tmp_dir,sys_errlist[errno]);
	    rmdir(tmp_dir);
	    exit_critical(); /* exit critical code area */
	    return(-AUTO_MNT_ERROR); /* Try next partition */
	}
	addmtab(nbuf,tmp_dir);
	auto_mount = TRUE;	/* successful mount */

	exit_critical(); /* exit critical code area */
	return(0);
}

/*
 * The actual unmount and removal
 * of temporary directory.
 */
unmnt(dirctry)
char *dirctry;
{
	enter_critical(); /* enter critical code area */
	send_message(0,VERBOSE,"unmount %s",dirctry);
#	ifdef SVR4
	if ( umount(dirctry) == 0)
#	else
	if (unmount(dirctry) == 0)
#	endif SVR4
	{
	    send_message(0,VERBOSE,"%s unmounted",dirctry);
	    clean_mtab(dirctry); 
	    rmdir(dirctry);
	}
	else
	    send_message(0,VERBOSE,"%s not unmounted",dirctry);
	exit_critical(); /* exit critical code area */
	return(0);
}

/*
 * Print error message and exit
 */
error_exit(diskname)
char *diskname;
{
	switch (return_code) {
	case  0:
		break;

	case -NOT_ENOUGH_FREE_ERROR :/* not enough free blocks on drive */
		send_message(-NOT_ENOUGH_FREE_ERROR, ERROR, blocks_err_msg, diskname,partition);

	case -NOT_WRITABLE_ERROR:	/* no writable partition on drive */

		send_message(-NOT_WRITABLE_ERROR, ERROR, pwrite_err_msg, diskname);
	case -NOFS_ERROR :

		send_message(-NOFS_ERROR, ERROR, nofs_err_msg, diskname);

	case -FAIL_ALL :

		send_message(-AUTO_MNT_ERROR, ERROR, auto_mnt_err_msg, diskname);
	case -OPENDEV_ERROR :

		send_message(-OPENDEV_ERROR, ERROR, opendev_err_msg, diskname);
	case -AUTO_MNT_ERROR :
		clean_up();
		exit(-AUTO_MNT_ERROR);
		break ;
	}
}

clean_up()
{
    	int 	i;
    	name1 = testing.name1;
    	name2 = testing.name2;

    	strcpy(device, testing.device);
	if (testing.file1_created) {
	    if (testing.fd1 > 0)
		testing.fd1 = close(testing.fd1);
	    testing.file1_created = FALSE;
	    if (unlink(testing.name1)) 
                send_message(-FILE1_UNLINK_ERROR, ERROR, flag_err_msg, 
                             "unlink", testing.name1, device,errmsg(errno));
	}
	if (testing.file2_created) {
	    if (testing.fd2 > 0)
		testing.fd2 = close(testing.fd2);
	    testing.file2_created = FALSE;
	    if (unlink(testing.name2)) {
                send_message(-FILE2_UNLINK_ERROR, ERROR, flag_err_msg, 
                             "unlink", testing.name2, device,errmsg(errno));
	    }
	}
	if (testing.directory_created) {
	    send_message(0,VERBOSE,"rmdir %s",testing.directory);
	    enter_critical();
	    if (rmdir(testing.directory)) {
		exit_critical();
                send_message(-FILE2_UNLINK_ERROR, ERROR, 
		rmdir_err_msg, testing.directory,
		errmsg(errno));
	    }
	    testing.directory_created = FALSE;
	    exit_critical();
	}

	if ( !in_mtabsem ) 
	{
	    mtabsem_p();
	    in_mtabsem = 1 ;
	}

	if ( chkin )  
	{
	    if ( rawtestrw(diskname,partition,2) == 0 ) /* last one */
	    {
    		if ( auto_mount == TRUE )
	    	    unmnt(testing.directory);
    		else
    		{
	    	    /* try to unmount parent(if it is automounted by other fstest) */
	    	    char parnt[30] ;
	
	    	    parnt[0] = '\0' ;
	    	    strncat(parnt,testing.directory,
		    strstr(testing.directory,"/tmp_dir")-testing.directory) ;
	    	    if ( sundiag_mnt(parnt) <= 0 ) 
		        send_message(0,VERBOSE,"parent:%s not sundiag mount,DON'T unmount",parnt);
	    	    else {
			send_message(0,VERBOSE,"parent:%s sundiag mount",parnt);
			unmnt(parnt);
	    	    }
	    	}
            }
	}

	in_mtabsem = 0 ;
	mtabsem_v();
}

sundiag_mnt(path)
char *path ;
{
	FILE    *mtabp;
#	ifdef SVR4
	struct mnttab mnt;

	sync();
	if ((mtabp = fopen("/etc/mnttab","r")) == NULL)
	    return(-1);
	while((getmntent(mtabp,&mnt)) != -1 ) {
	    if ( strcmp(path,mnt.mnt_mountp) == 0 ) /* match */
	    {
		if ( strstr(mnt.mnt_mntopts,"sundiag") )
		    return(1);
		else
		    return(0);
	    }
	}
	return(0);
#	else
	struct mntent   *mnt;

	sync();
	if ((mtabp = setmntent(MOUNTED, "r")) == NULL)
	    return(-1);
	while ((mnt = getmntent(mtabp)) != NULL) {
printf("mntpoint=%s\n",mnt->mnt_dir);
	    if ( strcmp(path,mnt->mnt_dir) == 0 ) /*match*/
	    {
		if ( strstr(mnt->mnt_opts,"sundiag") )
		    return(1);
		else
		    return(0);
	    }
	}
	return(0);
#	endif
}
