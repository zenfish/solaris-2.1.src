#ifndef lint
static  char sccsid[] = "@(#)map.c 1.5 92/04/22 Copyr 1990 Sun Micro";
#endif

#include <fcntl.h>
#include <sys/types.h>
#include <sys/mman.h>
#include "cg6reg.h"
#include "lego-fhc-reg.h"
#include "lego-fbc-reg.h"
#define  read_lego_fbc(addr)             (*(addr))
#define busy() \
        while ( read_lego_fbc( fbc + L_FBC_STATUS) & L_FBC_BUSY );
#define read_lego_fhc(addr)             (*(addr))
#define write_lego_fbc(addr, datum)     ((*(addr)) = (datum))

static	char *fbctec = 0;
static	char *fhcthc = 0;
extern char *device_name;

extern char *getenv();

int *
map_lego_rom()
{
	int	fd, prot, flags;
	int	offset;
	char	*addr;
	char	*device;

	if (strcmp(device_name, "/dev/fb")==0)
	device = "/dev/fbs/cgsix0";
	else
	device = device_name;
	offset = 0;

	prot = PROT_READ|PROT_WRITE;
	flags = MAP_SHARED;

	fd = open ( device, O_RDWR );
	addr = (char *)mmap ( 0, CG6_ROM_SZ, prot, flags, fd, offset );
	close ( fd );
	return ( (int *)addr );
}

int *
map_lego_alt()
{
        int     fd, prot, flags;
        int     offset;
        char    *addr;
        char    *device;

	if (strcmp(device_name, "/dev/fb")==0)
	device = "/dev/fbs/cgsix0";
	else
        device = device_name;
        offset = 0x280000;
        flags = MAP_PRIVATE;

/*
*        device = getenv ("CG6DEVICE");
*        if ( device == 0 ) device = strdup ( "/dev/sbus1" );
*        offset = 0x280000;
*
*        prot = PROT_READ|PROT_WRITE;
*        flags = MAP_SHARED;
*/
        prot = PROT_READ|PROT_WRITE;
        fd = open ( device, O_RDWR );
        addr = (char *)mmap ( 0, CG6_ROM_SZ, prot, flags, fd, offset );
        close ( fd );
        return ( (int *)addr );
}


int *
map_lego_dac()
{
	int	fd, prot, flags;
	int	offset;
	char	*addr;
	char	*device;

	if (strcmp(device_name, "/dev/fb")==0)
	device = "/dev/fbs/cgsix0";
	else
	device = device_name;
	offset = CG6_VADDR_CMAP;
	flags = MAP_PRIVATE;

/*
*	if ( strncmp ( device, "/dev/fb/cgsix", 10 ) != 0 ) {
*		offset = CG6_ADDR_CMAP;
*		flags = MAP_SHARED;
*	}
*/
	prot = PROT_READ|PROT_WRITE;

	fd = open ( device, O_RDWR );
	addr = (char *)mmap ( 0, CG6_CMAP_SZ, prot, flags, fd, offset );
	close (fd);
	return ( (int *)addr );
}

int *
map_lego_tec()
{
	int	fd, prot, flags;
	int	offset;
	char	*addr;
	char	*device;

	if (strcmp(device_name, "/dev/fb")==0)
	device = "/dev/fb/cgsix0";
	else
	device = device_name;
	offset = CG6_VADDR_FBC;
	flags = MAP_PRIVATE;

/*
*	if ( strncmp ( device, "/dev/fbs/cgsix", 10 ) != 0 ) {
*		offset = CG6_ADDR_FBC;
*		flags = MAP_SHARED;
*	}
*/
	prot = PROT_READ|PROT_WRITE;

	fd = open ( device, O_RDWR );
	if ( fbctec == 0 ) {
		addr = (char *)mmap(0, CG6_FBCTEC_SZ, prot, flags, fd, offset);
		fbctec = addr;
	} else addr = fbctec;
	addr += CG6_TEC_POFF;
	close (fd);
	return ( (int *)addr );
}

int *
map_lego_thc()
{
	int	fd, prot, flags;
	int	offset;
	char	*addr;
	char	*device;

	if (strcmp(device_name, "/dev/fb")==0)
	device = "/dev/fbs/cgsix0";
	else
	device = device_name;
	offset = CG6_VADDR_FHC;
	flags = MAP_PRIVATE;
/*
*	if ( strncmp ( device, "/dev/fbs/cgsix", 10 ) != 0 ) {
*		offset = CG6_ADDR_FHC;
*		flags = MAP_SHARED;
*	}
*/
	prot = PROT_READ|PROT_WRITE;

	fd = open ( device, O_RDWR );
	if ( fhcthc == 0 ) {
		addr = (char *)mmap(0, CG6_FHCTHC_SZ, prot, flags, fd, offset);
		fhcthc = addr;
	} else addr = fhcthc;
	addr += CG6_THC_POFF;
	close (fd);
	return ( (int *)addr );
}

int *
map_lego_fbc()
{
	int	fd, prot, flags;
	int	offset;
	char	*addr;
	char	*device;

	if (strcmp(device_name, "/dev/fb")==0)
	device = "/dev/fbs/cgsix0";
	else
	device = device_name;
	offset = CG6_VADDR_FBC;
	flags = MAP_PRIVATE;
/*
*	if ( strncmp ( device, "/dev/fbs/cgsix", 10 ) != 0 ) {
*		offset = CG6_ADDR_FBC;
*		flags = MAP_SHARED;
*	}
*/
	prot = PROT_READ|PROT_WRITE;

	fd = open ( device, O_RDWR );
	if ( fbctec == 0 ) {
		addr = (char *)mmap(0, CG6_FBCTEC_SZ, prot, flags, fd, offset);
		fbctec = addr;
	} else addr = fbctec;

	close (fd);
	return ( (int *)addr );
}

int *
map_lego_fhc()
{
	int	fd, prot, flags;
	int	offset;
	char	*addr;
	char	*device;

	if (strcmp(device_name, "/dev/fb")==0)
	device = "/dev/fbs/cgsix0";
	else
	device = device_name;
	offset = CG6_VADDR_FHC;
	flags = MAP_PRIVATE;

/*
*	if ( strncmp ( device, "/dev/fbs/cgsix", 10 ) != 0 ) {
*		offset = CG6_ADDR_FHC;
*		flags = MAP_SHARED;
*	}
*/
	prot = PROT_READ|PROT_WRITE;

	fd = open ( device, O_RDWR );
	if ( fhcthc == 0 ) {
		addr = (char *)mmap(0, CG6_FHCTHC_SZ, prot, flags, fd, offset);
		fhcthc = addr;
	} else addr = fhcthc;
	close (fd);
	return ( (int *)addr );
}

int *
map_lego_dfb()
{
	int	fd, prot, flags;
	int	offset;
	char	*addr;
	char	*device;

	if (strcmp(device_name, "/dev/fb")==0)
	device = "/dev/fbs/cgsix0";
	else
	device = device_name;
	offset = CG6_VADDR_COLOR;
	flags = MAP_PRIVATE;
/*
*	if (strncmp (device, "/dev/fbs/cgsix", 10 ) != 0 ) {
*		offset = CG6_ADDR_COLOR;
*		flags = MAP_SHARED;
*	}
*/
	prot = PROT_READ|PROT_WRITE;

	fd = open ( device, O_RDWR );
/*
*	addr = (char *)mmap ( 0, CG6_FB_SZ, prot, flags, fd, offset );
*/
	addr = (char *)mmap ( 0, 0x800000, prot, flags, fd, offset );
	close (fd);
	return ( (int *)addr );
}

/*
flip_buffer()
{
        long    tmp;
	int *fhc, *fbc;

	sleep(1);
	fhc = map_lego_fhc();
	fbc = map_lego_fbc();
        busy();
        tmp = read_lego_fhc ( fhc+L_FHC_CONFIG);
        tmp = read_lego_fbc ( fbc + L_FBC_MISC );
        tmp |= 0x2000000;
        write_lego_fbc ( fbc + L_FBC_MISC, tmp );

        while ( read_lego_fbc ( fbc + L_FBC_MISC ) & 0x1000000 ) ;
}

write_buff_0()

{
        long    tmp;
	int *fbc;
	fbc = map_lego_fbc();
        busy();
        tmp = read_lego_fbc ( fbc + L_FBC_MISC );
        tmp &= ~0xf00;

        tmp |= 0x600;
        write_lego_fbc ( fbc + L_FBC_MISC, tmp );
}
 
write_buff_1()
 
{
        long    tmp;
	int *fbc;
	fbc = map_lego_fbc();
 
        busy();
        tmp = read_lego_fbc ( fbc + L_FBC_MISC );
        tmp &= ~0xf00;
 
        tmp |= 0x900;
        write_lego_fbc ( fbc + L_FBC_MISC, tmp );
}

*/
