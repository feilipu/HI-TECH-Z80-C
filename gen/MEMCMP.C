
memcmp(s1, s2, n)
register char *	s1, * s2;
register int	n;
{
	short	i;

	while(n--)
		if(i = (unsigned char)*s1++ - (unsigned char)*s2++)
			return i;
	return 0;
}
