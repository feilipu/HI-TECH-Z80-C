char *
memchr(s, c, n)
char *		s;
int		c;
unsigned	n;
{
	unsigned char	uc;

	uc = c;
	while(n--) {
		if((unsigned char)*s == uc)
			return s;
		++s;
	}
	return (char *)0;
}
