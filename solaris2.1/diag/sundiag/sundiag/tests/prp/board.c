static char     sccsid[] = "@(#)board.c 1.5 7/24/92 Copyright 1984 Sun Micro";

#include "brd_dscp.h"

extern int	true();
int		isdragon();

#define         BW0_A           0x00000001
#define         BW1_A           0x00000002
#define         VM_A            0x0000000c 
#define         USEA            0x00000010 
#define         BW0_B           0x00000020 
#define         BW1_B           0x00000040 
#define         VM_B            0x00000180
#define         USEB            0x00000200 
#define         IOC0            0x00000400 
#define         IOC1            0x00000800 
#define         SBI             0x00001000
#define         USEIO           0x00002000 
#define         BB              0x00004000 
#define         MQH0            0x00008000 
#define         MQH1            0x00010000 
#define         D0              0x00020000 
#define         D1              0x00040000 
#define         DNUM            0x00180000 
#define         PRESNT          0x00200000 
#define         MS              0x00400000 
#define         RESRV           0x00800000 
 
#define		DRAGON		0x00080000

char *prsnt[] = {"not present", "present" };
char *dnum[] = { "Scorpion", "Dragon", "unknown", "unknown" };
char *vm[] = { "not present", "bad", "unknown", "good"};
char *info[] = { "failed", "good" } ;

BIT_DESCRIPTION board[] =
{
/*
	true,	PRESNT,	"\tBoard ",		prsnt,0,	QUIT_IF_FAIL,
	true,	DNUM,   "\tBorad type: ",	dnum,2,		NL,
*/
	true,	VM_A,	"\tViking Module A: ",	vm,-2,		NL,
	true,	BW0_A,	"\tVM-A Bus Watcher 0: ",	info,0,		NL,
    isdragon,	BW1_A,	"\tVM-A Bus Watcher 1: ",	info,0,		NL,
	true,	VM_B,	"\tViking Module B: ",	vm,-2,		NL,
	true,	BW0_B,	"\tVM-B Bus Watcher 0: ",	info,0,		NL,
    isdragon,	BW1_B,	"\tVM-B Bus Watcher 1: ",	info,0,		NL,
	true,	IOC0,	"\tIOC0: ",		info,0,		NL,
    isdragon,	IOC1,	"\tIOC1: ",		info,0,		NL,
	true,	SBI,	"\tSBI :",		info,0,		NL,
	true,	D0,	"\tDynabus 0: ",	info,0,		NL,
    isdragon,	D1,	"\tDynabus 1: ",	info,0,		NL,
	true,	BB,	"\tSome device on BootBus: ",info,0,	NL,
	true,	MQH0,	"\tMQH0: ",		info,	0,	NL,
    isdragon,	MQH1,	"\tMQH1: ",		info,	0,	END,
};

isdragon(msk)
unsigned msk ;
{
	if ( (msk & DNUM) == DRAGON ) return(1);
	return(0);
}

board_present(msk)
unsigned msk ;
{
	return(msk & PRESNT );
}
