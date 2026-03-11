#
# @(#)Makefile 1.18 92/05/08
#
# Makefile for 50install config files
#

# FILES are used "as is"
FILES= admin disk partitions root_pkgs usr_pkgs root.copy \
	patch_list

# CMDS use implicit .sh rule
CMDS= root_cmds

# MISC need their own rules
MISC= Copyright 

.SILENT:

all: ${FILES} ${CMDS} ${MISC}

Copyright: Copyright.text ../RELEASE header
	rm -f Copyright
	echo "Updating Copyright file with header and supported architectures"
	echo "" > Copyright
	cat header >> Copyright
	cat Copyright.text >> Copyright

clean:
	rm -f ${FILES} ${CMDS} ${MISC}

