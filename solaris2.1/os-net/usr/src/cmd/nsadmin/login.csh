#ident	"@(#)login.csh	1.3	92/07/14 SMI"

#       The initial machine wide defaults for csh.

if ( ! $?TERM ) \
	setenv TERM sun

# If TERM is set to NULL, set it to sun.
if ( $TERM == "") then
	setenv TERM sun
endif

if ( ! $?MANSECTS ) \
	setenv MANSECTS \\1:1m:1c:1f:1s:1b:2:\\3:3c:3i:3n:3m:3k:3g:3e:3x11:3xt:3w:3b:9:4:5:7:8

cat -s /etc/motd

# XXX - should figure out if you have *new* mail
if ( `mail -e` ) then
	echo "you have mail"
endif
