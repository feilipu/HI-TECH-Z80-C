char *
strpbrk(s, set)
char *	s;
char *	set;
{
	char *	p;

	for(; *s; s++) {
		for(p = set; *p; p++)
			if(*p == *s)
				return s;
	}
	return (char *)0;
}
