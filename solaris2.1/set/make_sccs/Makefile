
all install install_codemgr clean get_only: FRC
	@if [ `/usr/bin/uname -r` = "5.0" ]; then \
		TARGET_RELEASE=5.0; \
	else \
		TARGET_RELEASE=4.1; \
	fi; \
	cd src; ${MAKE} TARGET_RELEASE=$${TARGET_RELEASE} DESTDIR=${DESTDIR} $@ ; \

FRC:
