#
# Copyright (c) 1992 by Sun Microsystems, Inc.
#
#pragma	ident	"@(#)Makefile	1.34	92/11/02 SMI"
#
# uts/sun/sys/Makefile
#
# include global definitions
include ../../../Makefile.master

HDRS=  \
attr.h			audio_79C30.h		audiodebug.h \
audioio.h		audiovar.h \
autoconf.h		avintr.h \
bootconf.h		bpp_io.h		bpp_reg.h \
bpp_var.h		bustypes.h \
bw2reg.h		bw2var.h		cdio.h \
cg2reg.h		cg2var.h \
cg3var.h		cg4reg.h		cg4var.h \
cg6fbc.h		cg6reg.h		cg6tec.h \
cg6thc.h		cg6var.h \
cg8-p4reg.h		cg8-p4var.h		cg8reg.h \
cg8var.h		cg9reg.h \
cg9var.h		cms.h			cms_mono.h \
comvec.h		consdev.h		cursor_impl.h \
dbriio.h		dbrireg.h		dbrivar.h \
ddi_impldefs.h		ddi_implfuncs.h		ddidmareq.h \
ddimapreq.h		ddipropdefs.h		dditypes.h \
dedump.h		devops.h \
dkbad.h			dkio.h			dklabel.h \
dkmpio.h		dmaga.h			dumphdr.h \
eeprom_com.h \
esunddi.h		fbio.h \
fdreg.h			fdio.h			fdvar.h \
gp1cmds.h		gp1reg.h \
gp1var.h		gpio.h \
hdio.h			hwconf.h		i82586.h \
idprom.h		idvar.h			ie.h \
ieeefp.h		instance.h \
ipi3.h			ipi_chan.h \
ipi_driver.h		ipi_error.h \
isdev.h			isdnio.h		isvar.h \
kbd.h			kbdreg.h		kbio.h \
kstr.h			ksyms.h \
kvtopdata.h		lance.h			le.h \
mem.h			mem_rop_impl_ops.h	mem_rop_impl_util.h \
memfb.h	\
memreg.h		memvar.h		mmcodecreg.h \
modctl.h \
msgbuf.h		msio.h			msreg.h \
nexusdefs.h		obpdefs.h		openprom.h \
openpromio.h \
p4reg.h			pixrect.h		pr_dblbuf.h \
pr_impl_util.h		pr_planegroups.h	pr_util.h \
promcommon.h	\
promif.h		ptrace.h		pw_dblbuf.h \
ramdac.h		rect.h			rectlist.h \
seg_drv.h \
ser_async.h		ser_sync.h		ser_zscc.h \
strredir.h		strsun.h		sunddi.h \
suntty.h		sysconf.h		syslog.h \
varargs.h		vtoc.h \
vuid_event.h		vuid_queue.h		vuid_state.h \
vuid_store.h		win_cursor.h		win_enum.h \
win_input.h		win_ioctl.h		win_lock.h \
win_screen.h		winlist.h		winlockio.h \
wintree.h \
xdcreg.h		xderr.h			xdreg.h	\
xdvar.h			xtreg.h			xtvar.h \
xycom.h			xycreg.h		xyerr.h \
xyreg.h			xyvar.h			zsdev.h

DBHDRS=			debug.h			debugger.h

SCSIHDRS=  \
scsi.h			scsi_address.h		scsi_ctl.h  \
scsi_params.h		scsi_pkt.h		scsi_resource.h  \
scsi_types.h

SCSIADHDRS= \
espreg.h		espvar.h	\
ncrctl.h		ncrreg.h		ncrsbc.h

SCSICONFHDRS=		autoconf.h		device.h

SCSIGENHDRS = \
commands.h	inquiry.h	mode.h		status.h	\
dad_mode.h	message.h	sense.h
 
SCSIIMPLHDRS= \
commands.h	mode.h		sense.h		status.h	types.h \
inquiry.h	pkt_wrapper.h	services.h	transport.h	uscsi.h

SCSITARGHDRS= \
sddef.h			stdef.h

ROOTDIR=	$(ROOT)/usr/include/sys
ROOTDIRS=	$(ROOTDIR) \
		$(ROOTDIR)/debug \
		$(ROOTDIR)/scsi \
		$(ROOTDIR)/scsi/adapters \
		$(ROOTDIR)/scsi/conf \
		$(ROOTDIR)/scsi/generic \
		$(ROOTDIR)/scsi/impl \
		$(ROOTDIR)/scsi/targets

ROOTHDRS= $(HDRS:%=$(ROOTDIR)/%)
ROOTDBHDRS= $(DBHDRS:%=$(ROOTDIR)/debug/%)
ROOTSCSIHDRS= $(SCSIHDRS:%=$(ROOTDIR)/scsi/%)
ROOTSCSIADHDRS= $(SCSIADHDRS:%=$(ROOTDIR)/scsi/adapters/%)
ROOTSCSICONFHDRS= $(SCSICONFHDRS:%=$(ROOTDIR)/scsi/conf/%)
ROOTSCSIGENHDRS= $(SCSIGENHDRS:%=$(ROOTDIR)/scsi/generic/%)
ROOTSCSIIMPLHDRS= $(SCSIIMPLHDRS:%=$(ROOTDIR)/scsi/impl/%)
ROOTSCSITARGHDRS= $(SCSITARGHDRS:%=$(ROOTDIR)/scsi/targets/%)

# install rules
$(ROOTDIR)/%: %
	$(INS.file)

$(ROOTDIR)/debug/%: debug/%
	$(INS.file)

$(ROOTDIR)/scsi/%: scsi/%
	$(INS.file)

$(ROOTDIR)/scsi/adapters/%: scsi/adapters/%
	$(INS.file)

$(ROOTDIR)/scsi/conf/%: scsi/conf/%
	$(INS.file)

$(ROOTDIR)/scsi/generic/%: scsi/generic/%
	$(INS.file)

$(ROOTDIR)/scsi/impl/%: scsi/impl/%
	$(INS.file)

$(ROOTDIR)/scsi/targets/%: scsi/targets/%
	$(INS.file)

.KEEP_STATE:

install_h: $(ROOTDIRS) $(ROOTHDRS) $(ROOTDBHDRS) $(ROOTSCSIHDRS) \
	   $(ROOTSCSIADHDRS) $(ROOTSCSICONFHDRS) $(ROOTSCSIGENHDRS) \
	   $(ROOTSCSIIMPLHDRS) $(ROOTSCSITARGHDRS)

$(ROOTDIRS):
	$(INS.dir)
