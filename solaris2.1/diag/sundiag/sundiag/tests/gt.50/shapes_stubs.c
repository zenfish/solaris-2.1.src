
#ifndef lint
static  char sccsid[] = "@(#)shapes_stubs.c 1.5 92/10/26 Copyr 1990 Sun Micro";
#endif


/* Shapes stubs for ld - not affecting gttest */
osi_server_message() {}
osi_server_shutdown() {}
gp1_sync() {}
sh_init_cg12() {}
sh_init_gp() {}
sh_init_cg2() {}
sh_init_cg6() {}
cs_cmapgrab_sunwindows() {}
sh_smc_open() {}
sh_init_smc() {}
sh_init_cg5() {}
sh_wg_set_grab_sys() {}

/* From $(BASE)/bin/xnews/libnpsiSun/libSunOSI */
extern void xnewscopy(/* char* dst, char* src, int n */);
extern char
    	*memccpy(),
    	*memchr(),
    	*memcpy(),
    	*memset();
extern int memcmp();

void
xnewscopy(char* dst, char* src, int n)
{
    if ((src >= dst && src < (dst+n))
	|| (dst > src && dst < (src+n)))
	memmove(dst, src, n);
    else
    	memcpy(dst, src, n);
}
