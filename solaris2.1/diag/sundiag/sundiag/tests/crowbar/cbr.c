static char sccsid[] = "@(#)cbr.c 1.13 92/09/21 Copyright(c) 1992 Sun Micro";
#include <stdio.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/mman.h>
#include <sys/ioctl.h>
#include <errno.h>
#include "sdrtns.h"
#include "../../../lib/include/libonline.h" /* online library include file */
#include "cbr_msg.h"

#ifdef SVR4
#include <sys/modctl.h> 
#include <sys/sunddi.h>
#include <sys/ddi_impldefs.h> 
#include <unistd.h>
#include <sys/fcntl.h>
#include "cbrreg.h"
#include "cbrvar.h"
#include "cbrio.h"
#else  SVR4
#include "cbr.h"
#endif 

#define WRITE_ERR 5
#define MALLOC_ERR 6
#define READ_ERR 7
#define MMAP_ERR 8
#define IOCTL_ERR 9
#define CBRXCNT_ERR 10
#define CBR_USERHIMEM_ERR 11
#define CBRCMD_ERR 12
#define COMPARE_ERR 13
#define OPEN_ERR 14
#define MUNMAP_ERR 15

#define PIO 1
#define DVMA 2
#define PIO_DVMA 3
#define INTERRUPT 4
#define PIO_INTERRUPT 5
#define DVMA_INTERRUPT 6
#define PIO_DVMA_INTERRUPT 7

#define CHECKERBOARD 0
#define WALKING_ONES 1
#define WALKING_ZEROES 2
#define ALL_ZEROES 3
#define ALL_ONES 4
#define ALTERNATE_ONES_ZEROES 5

#define KB 1024
#define MB 1024*1024
#define YES 1
#define NO 0
#define FILL_BUF 1
#define COMPARE_DATA 0

char device[50];
unsigned char *write_buffer, *read_buffer;
int mode, pio_buf_size, dvma_buf_size, inter_counter, inter_level, pattern;
unsigned char *addr1, *addr2;
int buf_size;
 
extern char *sys_errlist[];
extern int errno;
unsigned char *memory_map();
char *i_to_b();
unsigned char *allocate_buffer();

#ifdef SVR4
char test_usage_msg[] ="[D=<Device Name>] [M=<Mode>] [P=<1..128>] [V=<1..16>] [C=<1..64>] [A=1..6]";
#else SVR4
char test_usage_msg[] ="[D=<Device Name>] [M=<Mode>] [P=<1..128>] [V=<1..16>] [C=<1..64>] [L=1..7] [A=1..6]";
#endif SVR4

main(argc, argv)
int argc;
char *argv[];
{
    extern int process_crowbar_args(), routine_usage();

    versionid = "1.2";
    func_name = "main";

    test_init(argc, argv, process_crowbar_args, routine_usage, test_usage_msg);
    device_name = "cbr";

    option_error();

    setup_test();

    clean_up();
    test_end();
 
    exit(0);

}

process_crowbar_args(argv, arrcount)
char *argv[];
int arrcount;
{
    func_name = "process_crowbar_args";
    TRACE_IN

    if (strncmp(argv[arrcount], "D=", 2) == 0)
    {
	sprintf(device, "%s", &argv[arrcount][2]);
	TRACE_OUT
	return(TRUE);
    }
    if (strncmp(argv[arrcount], "M=", 2) == 0)
    {
	mode = atoi(&argv[arrcount][2]);
	TRACE_OUT
	return(TRUE);
    }
    else if (strncmp(argv[arrcount], "P=", 2) == 0)
    {
	pio_buf_size = atoi(&argv[arrcount][2]) * KB;
	TRACE_OUT
	return(TRUE);
    }
    else if (strncmp(argv[arrcount], "V=", 2) == 0)
    {
	dvma_buf_size = atoi(&argv[arrcount][2]) * MB;
	TRACE_OUT
	return(TRUE);
    }
    else if (strncmp(argv[arrcount], "C=", 2) == 0)
    {
	inter_counter = atoi(&argv[arrcount][2]);
	TRACE_OUT
	return(TRUE);
    }
    else if (strncmp(argv[arrcount], "A=", 2) == 0)
    {
	pattern = atoi(&argv[arrcount][2]);
	TRACE_OUT
	return(TRUE);
    }
    else if (strncmp(argv[arrcount], "L=", 2) == 0)
    {
#ifndef SVR4
	inter_level = atoi(&argv[arrcount][2]);
#endif SVR4
	TRACE_OUT
	return(TRUE);
    }
    else
    {
        TRACE_OUT
        return(FALSE);
    }
}

routine_usage()
{
    func_name = "routine_usage";
    TRACE_IN

#ifdef SVR4
    send_message(0, CONSOLE, "Crowbar test specific options:\n\
    D     = Device name\n\
    M     = Integer represents a three bit mode\n\
    P     = PIO (Program I/O) buffer size (KBytes)\n\
    V     = DVMA (Direct Virtual Memory Access) buffer size (MBytes)\n\
    C     = Interrupt buffer counter (Bytes)\n\
    A     = Six specified pattern:\n\
        0 = Checkerboard\n\
        1 = Walking Ones\n\
        2 = Walking Zeroes\n\
        3 = All Ones\n\
        4 = All Zeros\n\
        5 = Alternating Ones and Zeros");
#else SVR4
    send_message(0, CONSOLE, "Crowbar test specific options:\n\
    D     = Device name\n\
    M     = Integer represents a three bit mode\n\
    P     = PIO (Program I/O) buffer size (KBytes)\n\
    V     = DVMA (Direct Virtual Memory Access) buffer size (MBytes)\n\
    C     = Interrupt buffer counter (Bytes)\n\
    L     = Interrupt level from 1..7\n\
    A     = Six specified pattern:\n\
        0 = Checkerboard\n\
        1 = Walking Ones\n\
        2 = Walking Zeroes\n\
        3 = All Ones\n\
        4 = All Zeros\n\
        5 = Alternating Ones and Zeros");
#endif SVR4

    TRACE_OUT
}

option_error()
{
    func_name = "option_error";
    TRACE_IN

    if ((mode < 1) && (mode > 7))
    {
	mode = 7;
    }
    if ((pattern > 6) && (pattern < 1))
    {
	pattern = 3;
    }
    if ((pio_buf_size > 128) && (pio_buf_size < 1))
    {
	pio_buf_size = 128*KB;
    }
    if ((dvma_buf_size > 16*MB) && (dvma_buf_size < 1))
    {
	dvma_buf_size = 16*MB;
    }
    if ((inter_counter > 512) && (inter_counter < 1))
    {
	inter_counter = 512;
    }
#ifndef SVR4
    if ((inter_level > 7) && (inter_level < 1))
    {
	inter_level = 3;
    }
#endif SVR4

    TRACE_OUT
}

clean_up()
{
    func_name = "clean_up";
    TRACE_IN

    if (write_buffer != NULL)
	free_buffer(write_buffer);	

    if (read_buffer != NULL)
	free_buffer(read_buffer);	

    if (addr1 != NULL)
	memory_unmap(addr1);

    if (addr2 != NULL)
	memory_unmap(addr2);

    TRACE_OUT
}

setup_test()
{

    switch(mode)
    {
	case PIO:

            /* PIO mode */
	    pio_mode();
	    break;

	case DVMA:

            /* DVMA mode */
            dvma_mode();

	    break;

	case PIO_DVMA:

            /* PIO mode */
            pio_mode();

            /* DVMA mode */
            dvma_mode();

	    break;

	case INTERRUPT:

            /* Interrupt mode */
            interrupt_mode();
            break;

	case PIO_INTERRUPT:

            /* Interrupt mode */
            interrupt_mode();

            /* PIO mode */
            pio_mode();

	    break;

	case DVMA_INTERRUPT:

            /* Interrupt mode */
            interrupt_mode();

            /* DVMA mode */
            dvma_mode();

	    break;

	case PIO_DVMA_INTERRUPT:

            /* Interrupt mode */
            interrupt_mode();

            /* PIO mode */
            pio_mode();

            /* DVMA mode */
            dvma_mode();

	    break;

	default:
	    break;
    }
}

pio_mode()
{

    char destination[50];

    func_name = "pio_mode";
    TRACE_IN
   
    send_message(0, VERBOSE, start_pio);

    /* PIO mode */
    sprintf(destination, "%s%c", device, 's');
    memory_to_crowbar(destination, pattern, PIO);

    send_message(0, VERBOSE, end_pio);

    TRACE_OUT

}

dvma_mode()
{

    char destination[50], source[50];

    func_name = "dvma_mode";
    TRACE_IN

    send_message(0, VERBOSE, start_dvma);

    /* DVMA mode, System Memory to Master */
    sprintf(destination, "%s%c", device, 'm');
    memory_to_crowbar(destination, pattern, DVMA);

    /* DVMA mode, Slave to Master */
    sprintf(source, "%s%c", device, 's');
    sprintf(destination, "%s%c", device, 'm');
    crowbar_to_crowbar(source, destination, pattern);

    send_message(0, VERBOSE, end_dvma);

    TRACE_OUT

}

memory_to_crowbar(dev, pattern, mode_type)
char *dev;
int pattern, mode_type;
{

    int crowbar_fd;

    func_name = "memory_to_crowbar";
    TRACE_IN

    if (mode_type == DVMA) 
        buf_size = dvma_buf_size;
    else if (mode_type == PIO) 
        buf_size = pio_buf_size;

    /* allocate buffer and fill buffer with specify pattern */
    write_buffer = allocate_buffer();
    fill_buffer(write_buffer, pattern); 

    /* open crowbar for writing */
    crowbar_fd = open_crowbar(dev);
    send_message(0, VERBOSE, begin_write, dev);
    write_crowbar(dev, crowbar_fd, write_buffer);
    send_message(0, VERBOSE, end_write, dev); 

    /* close crowbar */
    close_crowbar(crowbar_fd);

    free_buffer(write_buffer); 

    read_buffer = allocate_buffer();
    crowbar_fd = open_crowbar(dev);
    send_message(0, VERBOSE, begin_read, dev);
    read_crowbar(dev, crowbar_fd, read_buffer);
    send_message(0, VERBOSE, end_read, dev);
    close_crowbar(crowbar_fd);

    /* compare data */
    compare_data(read_buffer, pattern);

    free_buffer(read_buffer); 

    TRACE_OUT
}

crowbar_to_crowbar(dev1, dev2, pattern)
char *dev1, *dev2;
int pattern;
{
    func_name = "crowbar_to_crowbar";
    TRACE_IN

    slave_to_master(dev1, dev2, pattern);

    TRACE_OUT
}

slave_to_master(dev1, dev2, pattern)
char *dev1, *dev2;
int pattern;
{
    int  dev1_fd, dev2_fd;

    func_name = "slave_to_master";
    TRACE_IN

    if (dvma_buf_size > 128*KB) 
        buf_size = 128*KB; 
    else 
        buf_size = dvma_buf_size;

    /* open both devices */
    dev1_fd = open_crowbar(dev1);
    dev2_fd = open_crowbar(dev2);

    /* memory map slave device */
    addr1 = (unsigned char *)memory_map(dev1, dev1_fd);

    /* fill buffers for writing */
    fill_buffer(addr1, pattern);
    send_message(0, VERBOSE, begin_write, dev2);
    write_crowbar(dev2, dev2_fd, addr1);
    send_message(0, VERBOSE, end_write, dev2);

    memory_unmap(addr1);
 
    read_buffer = allocate_buffer();
    send_message(0, VERBOSE, begin_read, dev2);
    read_crowbar(dev2, dev2_fd, read_buffer);
    send_message(0, VERBOSE, end_read, dev2);
 
    /* compare data */
    compare_data(read_buffer, pattern);
 
    free(read_buffer);
 
    /* close crowbars */
    close_crowbar(dev1_fd);
    close_crowbar(dev2_fd);
 
    TRACE_OUT
}

write_crowbar(dev, dev_fd, buffer)
char *dev;
int dev_fd;
unsigned char *buffer;
{
    int write_size;

    func_name = "write_crowbar";
    TRACE_IN

    /* write to crowbar */
    if ((write_size = write(dev_fd, buffer, buf_size)) == -1)
    {
	send_message(-WRITE_ERR, ERROR, write_err, dev);
        exit(1);
    }

    if (debug)
        print_buffer(buffer, buf_size);

    TRACE_OUT
}

unsigned char *
allocate_buffer()
{
    unsigned char *buf;

    func_name = "allocate_buffer";
    TRACE_IN

    /* allocate a chunk of memory with one page size for writing */
    if ((buf = (unsigned char *)malloc(buf_size)) == NULL)
    {
        send_message(-MALLOC_ERR, ERROR, malloc_err, sys_errlist[errno]);
    }

    TRACE_OUT
    return(buf);
}

free_buffer(dev)
char *dev;
{
    func_name = "free_buffer";
    TRACE_IN
 
    free(dev);

    TRACE_OUT
}

read_crowbar(dev, dev_fd, buffer)
char *dev;
int dev_fd;
unsigned char *buffer;
{
    int read_size;

    func_name = "read_crowbar";
    TRACE_IN

    /* read from crowbar */
    if ((read_size = read(dev_fd, buffer, buf_size)) == -1)
    {
	send_message(-READ_ERR, ERROR, read_err, dev);
        exit(1);
    }

    if (debug)
        print_buffer(buffer, buf_size);

    TRACE_OUT
}

print_buffer(buffer, size)
unsigned char *buffer;
int size;
{
    int i;
    unsigned char temp_buffer[266];

    func_name = "print_buffer";
    TRACE_IN

    if (debug)
    {
	bzero(temp_buffer, sizeof(temp_buffer));
        strcat(temp_buffer, i_to_b(buffer[0]));
        strcat(temp_buffer, " ");
        for (i = 1; i < size; i++)
        {
            if ((i%4) != 0)
            {
                strcat(temp_buffer, i_to_b(buffer[i]));
                strcat(temp_buffer, " ");
            }
            else 
            {
	        send_message(0, DEBUG, "%s", temp_buffer);
                bzero(temp_buffer, sizeof(temp_buffer));
                strcat(temp_buffer, i_to_b(buffer[i]));
                strcat(temp_buffer, " ");
            }
        }
        send_message(0, DEBUG, "size = %d\n", i);
    }

    TRACE_OUT
}

char *
i_to_b(number)
int number;
{
    char str[20];
    int i=128, j=0;
  
    func_name = "i_to_b";
    TRACE_IN

    bzero(str, sizeof(str));
    while (i > 0)
    {
	if (number & i)
	    str[j] = '1';
        else str[j] = '0';
        i >>= 1;
        j++;
    }

    TRACE_OUT

    return(str);
}

fill_buffer(buffer, pattern)
unsigned char *buffer;
int pattern;
{
    int position;
    int pos;
    int finished;
    int fake;
    unsigned int i,newcount;
    int left_over;

    func_name = "fill_buffer";
    TRACE_IN

    switch(pattern)
    {
        case CHECKERBOARD: /*checkerboard pattern */
	    checkerboard(buffer, FILL_BUF);
            break;
 
        case WALKING_ONES: /* walking ones pattern */
	    walking_ones(buffer, FILL_BUF);
            break;
 
        case WALKING_ZEROES: /* walking zeroes pattern */
	    walking_zeroes(buffer, FILL_BUF);
            break;
 
        case ALL_ZEROES: /* all zeroes */
	    all_zeroes(buffer, FILL_BUF);
            break;
 
        case ALL_ONES: /* all ones */
	    all_ones(buffer, FILL_BUF);
            break;
 
        case ALTERNATE_ONES_ZEROES: /* alternating all 1's and all 0's */
	    alternate_ones_zeroes(buffer, FILL_BUF);
            break;

        default:
            break;
    }

    TRACE_OUT
}


unsigned char *
memory_map(dev, dev_fd)
char *dev;
int dev_fd;
{

    int pg, bytes;
    unsigned char *mmap_addr;

    func_name = "memory_map";
    TRACE_IN

    pg = getpagesize();
    bytes += pg - (buf_size % pg);

    if ((mmap_addr = (unsigned char *)mmap((caddr_t)0, buf_size, PROT_READ | PROT_WRITE,
        MAP_SHARED, dev_fd, (off_t)0)) == (unsigned char *)-1) 
    {
        send_message(-MMAP_ERR, ERROR, mmap_err, dev);
    }

    TRACE_OUT
    return (mmap_addr);

}

memory_unmap(munmap_addr)
unsigned char *munmap_addr;
{

    func_name = "memory_unmap";
    TRACE_IN

    if (munmap((caddr_t)munmap_addr, buf_size) == -1) 
    {
        send_message(-MUNMAP_ERR, ERROR, munmap_err, sys_errlist[errno]);
    }

    TRACE_OUT
}

int
open_crowbar(dev)
char *dev;
{
    int fd;

    func_name = "open_crowbar";
    TRACE_IN

    if ((fd = open(dev, O_RDWR)) == -1)
    {
        send_message(-OPEN_ERR, ERROR, open_err, dev, sys_errlist[errno]);
    }

    TRACE_OUT
    return(fd);
}

int
close_crowbar(fd)
int fd;
{
    func_name = "close_crowbar";
    TRACE_IN

    close(fd);

    TRACE_OUT
    return(fd);
}

setup_interrupt(dev, level, interval)
char *dev;
int level;
int interval;
{
    func_name = "interrupt";
    TRACE_IN

    interrupt_level(dev, level);

    interrupt_attr(dev, interval);

    TRACE_OUT
}

interrupt_level(dev, level)
char *dev;
int level;
{
    struct cbr_io cbrio;
    int fd;

    func_name = "interrupt_level";
    TRACE_IN

    fd = open_crowbar(dev);

#ifndef SVR4
    cbrio.data = level;
 
    if (ioctl(fd, CBR_SET_IPL, cbrio) < 0) 
    {
        send_message(-IOCTL_ERR, ERROR, ioctl_err);
        exit(1);
    }
#endif SVR4

    close_crowbar(fd);

    TRACE_OUT
}

interrupt_attr(dev, interval)
char *dev;
int interval;
{
    struct cbr_io cbrio;
    int fd;

    func_name = "interrupt_attr";
    TRACE_IN
 
    fd = open_crowbar(dev);
 
    cbrio.data = interval;
 
    if (ioctl(fd, CBR_CBRXCNT, cbrio))
    {
	send_message(-CBRXCNT_ERR, ERROR, cbrxcnt_err);
    }
 
    cbrio.data = 0;
 
    if (ioctl(fd, CBR_USEHIMEM, cbrio)) 
    {
        send_message(-CBR_USERHIMEM_ERR, ERROR, cbr_userhimem_err);
    }
 
    cbrio.char_mask = (CBR_EN_INT | CBR_EN_RELOAD | CBR_EN_DVMA);
 
    if (ioctl(fd, CBR_CBRCMD, cbrio)) 
    {
        send_message(-CBRCMD_ERR, ERROR, cbrcmd_err);
    }
 
    close(fd);
    TRACE_OUT
}

unset_interrupt(dev_fd)
int dev_fd;
{

    struct cbr_io cbrio;
    unsigned char cbr_cr_mask;

    func_name = "unset_interrupt";
    TRACE_IN

    cbrio.data = CBR_HILO_DEFAULT;
    if (ioctl(dev_fd, CBR_CBRXCNT, cbrio))
    {
	send_message(-CBRXCNT_ERR, ERROR, cbrxcnt_err);
    }
    cbrio.char_mask = CBR_CMD_DEFAULT;
    if (ioctl(dev_fd, CBR_CBRCMD, cbrio))
    {
        send_message(-CBRCMD_ERR, ERROR, cbrcmd_err);
    } 

    cbrio.data = 1;

    if (ioctl(dev_fd, CBR_USEHIMEM, cbrio)) 
    {
        send_message(-CBR_USERHIMEM_ERR, ERROR, cbr_userhimem_err);
    }

    TRACE_OUT

}

interrupt_mode()
{

    char dev[50];
    char *mem_buf, *read_buf;
    int read_size, crowbar_fd;

    func_name = "interrupt_mode";
    TRACE_IN

    send_message(0, VERBOSE, start_interrupt);

    if (dvma_buf_size > 16*MB)
        buf_size = 16*MB;
    else buf_size = dvma_buf_size;

    sprintf(dev, "%s%c", device, 'm');

    setup_interrupt(dev, inter_level, inter_counter);

    /* allocate buffer and fill buffer with specify pattern */
    write_buffer = allocate_buffer();
    fill_buffer(write_buffer, pattern); 

    /* open crowbar for writing */
    crowbar_fd = open_crowbar(dev);
    send_message(0, VERBOSE, begin_write, dev);
    write_crowbar(dev, crowbar_fd, write_buffer);
    send_message(0, VERBOSE, end_write, dev);
    close_crowbar(crowbar_fd);

    free_buffer(write_buffer);

    /* allocate buffer for reading */
    read_buffer = allocate_buffer();
    crowbar_fd = open_crowbar(dev);
    send_message(0, VERBOSE, begin_read, dev);
    read_crowbar(dev, crowbar_fd, read_buffer);
    send_message(0, VERBOSE, end_read, dev);

    unset_interrupt(crowbar_fd);
    close_crowbar(crowbar_fd);

    free_buffer(read_buffer);

    send_message(0, VERBOSE, end_interrupt);

    TRACE_OUT
}

compare_data(buf, pattern)
unsigned char *buf;
int pattern;
{

    int i, left_over; 

    func_name = "compare_data";
    TRACE_IN

    send_message(0, VERBOSE, begin_compare);

    switch (pattern)
    {
	case CHECKERBOARD:
	    checkerboard(buf, COMPARE_DATA);
	    break;
	case WALKING_ONES:
	    walking_ones(buf, COMPARE_DATA);
	    break;
	case WALKING_ZEROES:
	    walking_zeroes(buf, COMPARE_DATA);
	    break;
        case ALL_ZEROES:
	    all_zeroes(buf, COMPARE_DATA);
	    break;
        case ALL_ONES:
	    all_ones(buf, COMPARE_DATA);
	    break;
        case ALTERNATE_ONES_ZEROES:
	    alternate_ones_zeroes(buf, COMPARE_DATA);
	    break;
    }

    send_message(0, VERBOSE, end_compare);

    TRACE_OUT
}

#define CMP_ERR(l, k) send_message(-COMPARE_ERR, ERROR, compare_err, l, k);

checkerboard(buf, op)
unsigned char *buf;
int op;
{

    int i, left_over; 

    left_over = 0;
    if ((buf_size%8) != 0)
    left_over = (buf_size % 8);

    for (i = 0; i < ((buf_size - left_over)/8); i++)
    {
	if (op == FILL_BUF) buf[i*8] = 0x55;
	else if (buf[i*8] != 0x55) CMP_ERR(buf[i*8], 0x55);

	if (op == FILL_BUF) buf[i*8+1] = 0x55;
	else if (buf[i*8+1] != 0x55) CMP_ERR(buf[i*8+1], 0x55);

	if (op == FILL_BUF) buf[i*8+2] = 0x55;
	else if (buf[i*8+2] != 0x55) CMP_ERR(buf[i*8+2], 0x55);

	if (op == FILL_BUF) buf[i*8+3] = 0x55;
	else if (buf[i*8+3] != 0x55) CMP_ERR(buf[i*8+3], 0x55);

	if (op == FILL_BUF) buf[i*8+4] = 0xaa;
	else if (buf[i*8+4] != 0xaa) CMP_ERR(buf[i*8+4], 0xaa);

	if (op == FILL_BUF) buf[i*8+5] = 0xaa;
	else if (buf[i*8+5] != 0xaa) CMP_ERR(buf[i*8+5], 0xaa);

	if (op == FILL_BUF) buf[i*8+6] = 0xaa;
	else if (buf[i*8+6] != 0xaa) CMP_ERR(buf[i*8+6], 0xaa);

	if (op == FILL_BUF) buf[i*8+7] = 0xaa;
	else if (buf[i*8+7] != 0xaa) CMP_ERR(buf[i*8+7], 0xaa);
    }
    if (left_over != 0)
    {
	switch (left_over)
	{
	    case 1:
	        if (op == FILL_BUF) buf[buf_size-1] = 0x55;
		else if (buf[buf_size-1] != 0x55) 
		         CMP_ERR(buf[buf_size-1], 0x55);	
		break;
	    case 2:
	        if (op == FILL_BUF) buf[buf_size-2] = 0x55;
		else if (buf[buf_size-2] != 0x55)	
		         CMP_ERR(buf[buf_size-2], 0x55);	

	        if (op == FILL_BUF) buf[buf_size-1] = 0x55;
		else if (buf[buf_size-1] != 0x55)	
		         CMP_ERR(buf[buf_size-1], 0x55);	
		break;
	    case 3:
	        if (op == FILL_BUF) buf[buf_size-3] = 0x55;
		else if (buf[buf_size-3] != 0x55)	
		         CMP_ERR(buf[buf_size-3], 0x55);	

	        if (op == FILL_BUF) buf[buf_size-2] = 0x55;
		else if (buf[buf_size-2] != 0x55)	
		         CMP_ERR(buf[buf_size-2], 0x55);	

	        if (op == FILL_BUF) buf[buf_size-1] = 0x55;
		else if (buf[buf_size-1] != 0x55)	
		         CMP_ERR(buf[buf_size-1], 0x55);	
		break;
	    case 4:
	        if (op == FILL_BUF) buf[buf_size-4] = 0x55;
		else if (buf[buf_size-4] != 0x55)	
		         CMP_ERR(buf[buf_size-4], 0x55);	

	        if (op == FILL_BUF) buf[buf_size-3] = 0x55;
		else if (buf[buf_size-3] != 0x55)	
		         CMP_ERR(buf[buf_size-3], 0x55);	

	        if (op == FILL_BUF) buf[buf_size-2] = 0x55;
		else if (buf[buf_size-2] != 0x55)	
		         CMP_ERR(buf[buf_size-2], 0x55);	

	        if (op == FILL_BUF) buf[buf_size-1] = 0x55;
		else if (buf[buf_size-1] != 0x55)	
		         CMP_ERR(buf[buf_size-1], 0x55);	
		break;
	    case 5:
	        if (op == FILL_BUF) buf[buf_size-5] = 0x55;
		else if (buf[buf_size-5] != 0x55)	
		         CMP_ERR(buf[buf_size-5], 0x55);	

	        if (op == FILL_BUF) buf[buf_size-4] = 0x55;
		else if (buf[buf_size-4] != 0x55)	
		         CMP_ERR(buf[buf_size-4], 0x55);	

	        if (op == FILL_BUF) buf[buf_size-3] = 0x55;
		else if (buf[buf_size-3] != 0x55)	
		         CMP_ERR(buf[buf_size-3], 0x55);	

	        if (op == FILL_BUF) buf[buf_size-2] = 0x55;
		else if (buf[buf_size-2] != 0x55)	
		         CMP_ERR(buf[buf_size-2], 0x55);	

	        if (op == FILL_BUF) buf[buf_size-1] = 0x55;
		else if (buf[buf_size-1] != 0x55)	
		         CMP_ERR(buf[buf_size-1], 0x55);	
		break;
	    case 6:
	        if (op == FILL_BUF) buf[buf_size-6] = 0x55;
		else if (buf[buf_size-6] != 0x55)	
		        CMP_ERR(buf[buf_size-6], 0x55);	

	        if (op == FILL_BUF) buf[buf_size-5] = 0x55;
		else if (buf[buf_size-5] != 0x55)	
		        CMP_ERR(buf[buf_size-5], 0x55);	

	        if (op == FILL_BUF) buf[buf_size-4] = 0x55;
		else if (buf[buf_size-4] != 0x55)	
		        CMP_ERR(buf[buf_size-4], 0x55);	

	        if (op == FILL_BUF) buf[buf_size-3] = 0x55;
		else if (buf[buf_size-3] != 0x55)	
		        CMP_ERR(buf[buf_size-3], 0x55);	

	        if (op == FILL_BUF) buf[buf_size-2] = 0x55;
		else if (buf[buf_size-2] != 0x55)	
		        CMP_ERR(buf[buf_size-2], 0x55);	

	        if (op == FILL_BUF) buf[buf_size-1] = 0x55;
		else if (buf[buf_size-1] != 0x55)	
		        CMP_ERR(buf[buf_size-1], 0x55);	
		break;
	    case 7:
	        if (op == FILL_BUF) buf[buf_size-7] = 0x55;
		else if (buf[buf_size-7] != 0x55)	
		    CMP_ERR(buf[buf_size-7], 0x55);	

	        if (op == FILL_BUF) buf[buf_size-6] = 0x55;
		else if (buf[buf_size-6] != 0x55)	
		    CMP_ERR(buf[buf_size-6], 0x55);	

	        if (op == FILL_BUF) buf[buf_size-5] = 0x55;
		else if (buf[buf_size-5] != 0x55)	
		    CMP_ERR(buf[buf_size-5], 0x55);	

	        if (op == FILL_BUF) buf[buf_size-4] = 0x55;
		else if (buf[buf_size-4] != 0x55)	
		    CMP_ERR(buf[buf_size-4], 0x55);	

	        if (op == FILL_BUF) buf[buf_size-3] = 0x55;
		else if (buf[buf_size-3] != 0x55)	
		    CMP_ERR(buf[buf_size-3], 0x55);	

	        if (op == FILL_BUF) buf[buf_size-2] = 0x55;
		else if (buf[buf_size-2] != 0x55)	
		    CMP_ERR(buf[buf_size-2], 0x55);	

	        if (op == FILL_BUF) buf[buf_size-1] = 0x55;
		else if (buf[buf_size-1] != 0x55)	
		    CMP_ERR(buf[buf_size-1], 0x55);	
		
	}
    }
}

walking_ones(buf, op)
unsigned char *buf;
int op;
{
    int finished;
    unsigned int pattr;
    int pos;
    unsigned int fake;
    int i, j;
    
    finished = 1;
    pattr = 0x80000000;
    pos = 4;
    i = j = 0;

    while (finished)
    {
	if (i == buf_size)
	    finished = 0;
        else 
        {
	    if (pattr == 0)
	        pattr = 0x80000000;
	    if ( pos == 0)
	    {
		pos = 4;
		if (pattr == 0x80000000)
                    pattr = 0x40000000;
		else 
		    if (pattr == 1)
			pattr = 0x80000000;
		    else 
			pattr = pattr >> 1;
	    }

	    fake = pattr;
	    if (op == FILL_BUF) buf[i] = (fake >> ((pos-1) * 8));
            else 
            {
               if (i%128 == 0) j = 0;
               if (j%33 == 0) j = 0;
               if (j%4 == 0) 
               {
		   if (buf[i] != (fake >> ((pos-1) * 8))) 
		       CMP_ERR(buf[i], (fake >> ((pos-1) * 8)));
               }
	       else 
               {
		   if (buf[i] != 0) 
                       CMP_ERR(buf[i], 0);
               }
               j++;
            }
	    i++;
	    pos--;
        }
    }
}

walking_zeroes(buf, op)
unsigned char *buf;
int op;
{
    int finished;
    unsigned int pattr;
    int pos;
    unsigned int fake;
    int i, j;

    finished = 1;
    pattr = 0x80000000;
    pos = 4;
    i = j = 0;

    while (finished)
    {
        if (i == buf_size)
            finished = 0;
        else
        {   
            if (pattr == 0)
                pattr = 0x80000000;
            if (pos==0)
            {
                pos = 4;
                if (pattr == 0x80000000)
                    pattr = 0x40000000;
                else
                    if (pattr == 1)
                        pattr = 0x80000000;
                    else
                        pattr = pattr >> 1;
 
            }
            fake = pattr;
            if (op == FILL_BUF) buf[i] = ~(fake >> ((pos-1) * 8));
            else 
            {
               if (i%128 == 0) j = 0;
               if (j%33 == 0) j = 0;
               if (j%4 == 0) 
               {
		   if (buf[i] != ((~(fake >> ((pos-1) * 8))) & 0xff)) 
		       CMP_ERR(buf[i], ~(fake >> ((pos-1) * 8)));
               }
	       else 
               {
		   if (buf[i] != 0xff) 
                       CMP_ERR(buf[i], 0xff);
               }
               j++;
            }
            i++;
            pos--;
        }
    }
}

all_zeroes(buf, op)
unsigned char *buf;
int op;
{
    unsigned int i;

    for (i = 0; i < buf_size; i++)
    {
	if (op == FILL_BUF) buf[i] = 0;
	else if (buf[i] != 0) CMP_ERR(buf[i], 0);
    }
}

all_ones(buf, op)
char *buf;
int op;
{
    unsigned int i;

    for (i = 0;i < buf_size;i++)
    {
	if (op == FILL_BUF) buf[i] = 0xffffffff;
	else if (buf[i] != 0xffffffff) CMP_ERR(buf[i], 0xffffffff);
    }
}

alternate_ones_zeroes(buf, op)
unsigned char *buf;
int op;
{
    int left_over;
    int i;

    left_over = 0;
    if ((buf_size%8)!=0)
        left_over = (buf_size % 8);
    for (i=0;i<((buf_size-left_over)/8);i++)
    {
        if (op == FILL_BUF) buf[i*8]   = 0xff;
        else if (buf[i*8] != 0xff) CMP_ERR(buf[i*8], 0xff);
        if (op == FILL_BUF) buf[i*8+1]   = 0xff;
        else if (buf[i*8+1] != 0xff) CMP_ERR(buf[i*8+1], 0xff);
        if (op == FILL_BUF) buf[i*8+2]   = 0xff;
        else if (buf[i*8+2] != 0xff) CMP_ERR(buf[i*8+2], 0xff);
        if (op == FILL_BUF) buf[i*8+3]   = 0xff;
        else if (buf[i*8+3] != 0xff) CMP_ERR(buf[i*8+3], 0xff);
        if (op == FILL_BUF) buf[i*8+4]   = 0;
        else if (buf[i*8+4] != 0) CMP_ERR(buf[i*8+4], 0);
        if (op == FILL_BUF) buf[i*8+5]   = 0;
        else if (buf[i*8+5] != 0) CMP_ERR(buf[i*8+5], 0);
        if (op == FILL_BUF) buf[i*8+6]   = 0;
        else if (buf[i*8+6] != 0) CMP_ERR(buf[i*8+6], 0);
        if (op == FILL_BUF) buf[i*8+7]   = 0;
        else if (buf[i*8+7] != 0) CMP_ERR(buf[i*8+7], 0);
    }
 
    if (left_over !=0)
        switch(left_over)
        {
            case 1:
                if (op == FILL_BUF) buf[buf_size-1] = 0xff;
		else if (buf[buf_size-1] != 0xff) 
                         CMP_ERR(buf[buf_size-1], 0xff);
                break;
 
            case 2:
                if (op == FILL_BUF) buf[buf_size-2] = 0xff;
		else if (buf[buf_size-2] != 0xff) 
                         CMP_ERR(buf[buf_size-2], 0xff);
                if (op == FILL_BUF) buf[buf_size-1] = 0xff;
		else if (buf[buf_size-1] != 0xff) 
                         CMP_ERR(buf[buf_size-1], 0xff);
                break;

            case 3:
                if (op == FILL_BUF) buf[buf_size-3] = 0xff;
		else if (buf[buf_size-3] != 0xff) 
                         CMP_ERR(buf[buf_size-3], 0xff);
                if (op == FILL_BUF) buf[buf_size-2] = 0xff;
		else if (buf[buf_size-2] != 0xff) 
                         CMP_ERR(buf[buf_size-2], 0xff);
                if (op == FILL_BUF) buf[buf_size-1] = 0xff;
		else if (buf[buf_size-1] != 0xff) 
                         CMP_ERR(buf[buf_size-1], 0xff);
                break;
 
            case 4:
                if (op == FILL_BUF) buf[buf_size-4] = 0xff;
		else if (buf[buf_size-4] != 0xff) 
                         CMP_ERR(buf[buf_size-4], 0xff);
                if (op == FILL_BUF) buf[buf_size-3] = 0xff;
		else if (buf[buf_size-3] != 0xff) 
                         CMP_ERR(buf[buf_size-3], 0xff);
                if (op == FILL_BUF) buf[buf_size-2] = 0xff;
		else if (buf[buf_size-2] != 0xff) 
                         CMP_ERR(buf[buf_size-2], 0xff);
                if (op == FILL_BUF) buf[buf_size-1] = 0xff;
		else if (buf[buf_size-1] != 0xff) 
                         CMP_ERR(buf[buf_size-1], 0xff);
                break;
 
            case 5:
                if (op == FILL_BUF) buf[buf_size-5] = 0xff;
		else if (buf[buf_size-5] != 0xff) 
                         CMP_ERR(buf[buf_size-5], 0xff);
                if (op == FILL_BUF) buf[buf_size-4] = 0xff;
		else if (buf[buf_size-4] != 0xff) 
                         CMP_ERR(buf[buf_size-4], 0xff);
                if (op == FILL_BUF) buf[buf_size-3] = 0xff;
		else if (buf[buf_size-3] != 0xff) 
                         CMP_ERR(buf[buf_size-3], 0xff);
                if (op == FILL_BUF) buf[buf_size-2] = 0xff;
		else if (buf[buf_size-2] != 0xff) 
                         CMP_ERR(buf[buf_size-2], 0xff);
                if (op == FILL_BUF) buf[buf_size-1] = 0;
		else if (buf[buf_size-1] != 0) 
                         CMP_ERR(buf[buf_size-1], 0);
                break;
 
            case 6:
                if (op == FILL_BUF) buf[buf_size-6] = 0xff;
		else if (buf[buf_size-6] != 0xff) 
                         CMP_ERR(buf[buf_size-6], 0xff);
                if (op == FILL_BUF) buf[buf_size-5] = 0xff;
		else if (buf[buf_size-5] != 0xff) 
                         CMP_ERR(buf[buf_size-5], 0xff);
                if (op == FILL_BUF) buf[buf_size-4] = 0xff;
		else if (buf[buf_size-4] != 0xff) 
                         CMP_ERR(buf[buf_size-4], 0xff);
                if (op == FILL_BUF) buf[buf_size-3] = 0xff;
		else if (buf[buf_size-3] != 0xff) 
                         CMP_ERR(buf[buf_size-3], 0xff);
                if (op == FILL_BUF) buf[buf_size-2] = 0;
		else if (buf[buf_size-2] != 0) 
                         CMP_ERR(buf[buf_size-2], 0);
                if (op == FILL_BUF) buf[buf_size-1] = 0;
		else if (buf[buf_size-1] != 0) 
                         CMP_ERR(buf[buf_size-1], 0);
                break;
 
            case 7:
                if (op == FILL_BUF) buf[buf_size-7] = 0xff;
		else if (buf[buf_size-7] != 0xff) 
                         CMP_ERR(buf[buf_size-7], 0xff);
                if (op == FILL_BUF) buf[buf_size-6] = 0xff;
		else if (buf[buf_size-6] != 0xff) 
                         CMP_ERR(buf[buf_size-6], 0xff);
                if (op == FILL_BUF) buf[buf_size-5] = 0xff;
		else if (buf[buf_size-5] != 0xff) 
                         CMP_ERR(buf[buf_size-5], 0xff);
                if (op == FILL_BUF) buf[buf_size-4] = 0xff;
		else if (buf[buf_size-4] != 0xff) 
                         CMP_ERR(buf[buf_size-4], 0xff);
                if (op == FILL_BUF) buf[buf_size-3] = 0;
		else if (buf[buf_size-3] != 0) 
                         CMP_ERR(buf[buf_size-3], 0);
                if (op == FILL_BUF) buf[buf_size-2] = 0;
		else if (buf[buf_size-2] != 0) 
                         CMP_ERR(buf[buf_size-2], 0);
                if (op == FILL_BUF) buf[buf_size-1] = 0;
		else if (buf[buf_size-1] != 0) 
                         CMP_ERR(buf[buf_size-1], 0);
                break;
       }
}    

