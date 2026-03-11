$2 == "T" || $2 == "t" { split($3,arr,"_");
		if (arr[1] == "") 
			print $0;
		else 
			printf "%s %s %s\n", $1, "t", substr($3,4);
	}
