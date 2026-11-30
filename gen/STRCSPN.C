unsigned
strcspn(s, set)
char *	s;
char *	set;
{
	char *		p;
	unsigned	n;

	n = 0;
	for(; *s; s++, n++) {
		for(p = set; *p; p++)
			if(*p == *s)
				return n;
	}
	return n;
}
