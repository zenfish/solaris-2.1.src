#ifndef lint
static  char sccsid[] = "@(#)test_prom.c 1.2 92/04/20 Copyr 1990 Sun Micro";
#endif

#include <sys/types.h>
#include <stdio.h>
#include "lego.h"
#include "macro.h"
#include <stdio.h>
#include <sys/file.h>
#include <sys/fcntl.h>
#include <signal.h>
#include <sgtty.h>
#include "fbio.h"
#include "cg6var.h"

test_prom()
{
unsigned short csumobs, csumexp;
unsigned char obsdata, *addr;
int maxromsize, j;
extern map_lego_rom();

/* Still to be put is a check if GX is on mother board. In that case
   this test should not be performed. Hopefull there will not be any
   P4 GX supported!! */

	addr = (unsigned char *)(int *)map_lego_rom();
	if (addr == (u_char *)-1) return(-1);
        csumobs = 0;
        csumexp = 0;
        maxromsize = 0x8000;
        for ( j = 0; j < maxromsize - 2; j++ ) {
                obsdata = *addr++ & 0xff;
                csumobs += (unsigned short) obsdata;
if(j<20)
printf("addr: 0x%x, *addr: %x\n", addr, *addr);
        }
        obsdata = (unsigned char) *addr++ & 0xff;
        csumexp = obsdata << 8;
        obsdata = (unsigned char) *addr & 0xff;
        csumexp |= obsdata;
 
        if(csumobs != csumexp)
	printf("Checksum test failed for PROM. Observed: %x, Expected: %x\n", csumobs, csumexp);
}
