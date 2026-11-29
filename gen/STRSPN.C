unsigned
strspn(s, set)
char *	s;
char *	set;
{
	char *		p;
	unsigned	n;

	n = 0;
	for(; *s; s++, n++) {
		for(p = set; *p; p++)
			if(*p == *s)
				break;
		if(*p == 0)
			return n;
	}
	return n;
}
