#ifndef lint
#define lint
static char sccsid [] = "@(#)npsecurity.h 1.1 91/05/23 Sun Microsystems, Inc.";
#endif

#define MONTH	"12"
#define DAY		"31"
#define YEAR	"99"
#define PW_LEN	10

#define	SLS_PRODUCT	"NeWSprint"
#define	SLS_FNAME	"Courier"

static char sls_key[] = {
		(char)  7, (char)  4, (char) 11, (char) 11, (char) 14, 
		(char) 17, (char)  8, (char)  2, (char)  7, (char)  0, 
		(char) 17, (char)  3, (char)  7, (char) 14, (char) 22, 
		(char)  0, (char) 17, (char)  4, (char) 24, (char) 14, 
		(char) 20, (char) 19, (char) 14, (char)  3, (char)  0, 
		(char) 24, (char)  6, (char) 14, (char) 14, (char) 3};
#define	SLS_DECODE_KEY	sls_key
#define	SLS_DECODE_KEY_LEN	30
#define	SLS_PRIME			9875
#define	SLS_VERSION	1
#define	SLS_ID_PROMPT	"Host-id"
#define	SLS_OPTIONS	""
