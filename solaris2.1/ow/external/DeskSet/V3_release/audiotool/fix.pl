#!/usr/local/bin/perl

print "#include <intl_i18n.h>\n";

while (<>) {
    # find quoted strings (don't do XV_HELP_DATA & #include)

    if ( /\"[^\"]*\"/ && ! (/^\#include/ || /XV_HELP_DATA/) ) {
	printf "%sDGET(\"atool_labels\", %s)%s", $`, $&, $';
    } else {
	print $_;
    }
}
