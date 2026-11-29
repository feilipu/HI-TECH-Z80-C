char *
memcpy(d, s, n)
register char *	d, * s;
register int	n;
{
	char *	p;

	p = d;
	while(n--)
		*d++ = *s++;
	return p;
}
