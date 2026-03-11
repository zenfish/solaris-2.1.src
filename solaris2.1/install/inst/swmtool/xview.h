/*
 * Copyright (c) 1992 SunSoft, Inc.  All Rights Reserved
 */

#ident  "@(#)xview.h 1.2 92/07/09"

/*	"$SunId: @(#)tty.h 1.8 92/04/03 SMI [RMTC] $"	*/

#ifndef	SWMTOOL_XVIEW_H
#define	SWMTOOL_XVIEW_H

#include "admin.h"
#include "software.h"
#include <sys/types.h>
#include <xview/xview.h>
#include <xview/panel.h>
#include <xview/xv_xrect.h>

#define	COLORMAP_SIZE   8

#define	WHITE           0
#define	BLACK           1
#define	RED             2
#define	GREEN           3
#define	BLUE            4
#define	MID_BLUE        5
#define	PURPLE          6
#define	FG              7

#define	APP_BG		WHITE
#define	APP_FG		BLACK

extern	Display	*display;

extern	int	use_color;		/* =1 if multi-plane display */
extern	int	ncolors;
extern	u_long	xcolors[COLORMAP_SIZE];

#ifdef __STDC__
extern	void InitMain(int, char **);
extern	void InitColors(Xv_opaque, short);
extern	void InitModules(caddr_t, Xv_opaque);
extern	Notify_value SelectModules(
		Xv_window, Event *, Notify_arg, Notify_event_type);
extern	void RepaintModules(
		Canvas, Xv_window, Display *, Window, Xv_xrectlist *);
extern	void DisplayModules(void);
extern	void ResetModules(void);
extern	void FillProperties(void);
extern	void SelectAllModules(int);
extern	Module *GetCurrentModule(void);
extern	void GetBasedir(void);
extern	void SetBasedir(void);
extern	void InitLevels(caddr_t, Xv_opaque);
extern	Notify_value SelectLevel(
		Xv_window, Event *, Notify_arg, Notify_event_type);
extern	void RepaintLevels(
		Canvas, Xv_window, Display *, Window, Xv_xrectlist *);
extern	void ClearLevels(void);
extern	void SetLevel(char *, Module *);
extern	Module *GetCurrentLevel(void);
extern	void GetPreviousLevel(void);
extern	void GetNextLevel(void);
extern	void InitCategory(void);
extern	void SetCategory(void);
extern	void ResetCategory(void);
extern	int server_image_xid(u_short *, int, int);
extern	Notify_value DispatchInternalEvent(
		Xv_window, Event *, Notify_arg, Notify_event_type);
extern	void GetAdmin(void);
extern	void SetAdmin(void);
extern	void AddMail(void);
extern	void DeleteMail(void);
extern	void ChangeMail(void);
extern	void ConfigInit(Config *);
extern	void SetDisplayModes(void);
extern	void ResetDisplayModes(void);
extern	void HostSelectMode(void);
extern	void HostEditMode(void);
extern	void GetHosts(void);
extern	void SetHosts(void);
extern	void AddHost(void);
extern	void DeleteHost(void);
extern	void ChangeHost(void);
extern	void ChangeHost(void);
extern	Media *LoadMedia(MediaType, char *, char *, char *);
extern	void SetMediaParams(char *, Media *);
extern	void SetMediaType(int);
extern	void EjectMedia(void);
extern	void UpdateMeter(int);
extern	Notify_value cleanup(Notify_client, Destroy_status);
extern	void setup(void);
extern	MediaType LoadTypeToMediaType(int);
extern	int error_proc(Xv_object, Attr_attribute *);
#else
extern	void InitMain();
extern	void InitColors();
extern	void InitModules();
extern	Notify_value SelectModules();
extern	void RepaintModules();
extern	void DisplayModules();
extern	void ResetModules();
extern	void FillProperties();
extern	void SelectAllModules();
extern	Module *GetCurrentModule();
extern	void GetBasedir();
extern	void SetBasedir();
extern	void InitLevels();
extern	Notify_value SelectLevel();
extern	void RepaintLevels();
extern	void ClearLevels();
extern	void SetLevel();
extern	Module *GetCurrentLevel();
extern	void GetPreviousLevel();
extern	void GetNextLevel();
extern	void InitCategory();
extern	void SetCategory();
extern	void ResetCategory();
extern	int server_image_xid();
extern	Notify_value DispatchInternalEvent();
extern	void GetAdmin();
extern	void SetAdmin();
extern	void AddMail();
extern	void DeleteMail();
extern	void ChangeMail();
extern	void ConfigInit();
extern	void SetDisplayModes();
extern	void ResetDisplayModes();
extern	void HostSelectMode();
extern	void HostEditMode();
extern	void GetHosts();
extern	void SetHosts();
extern	void AddHost();
extern	void DeleteHost();
extern	void ChangeHost();
extern	void ChangeHost();
extern	Media *LoadMedia();
extern	void SetMediaParams();
extern	void SetMediaType();
extern	void EjectMedia();
extern	void UpdateMeter();
extern	Notify_value cleanup();
extern	void setup();
extern	MediaType LoadTypeToMediaType();
extern	int error_proc();
#endif

#endif	/* !SWMTOOL_XVIEW_H */
