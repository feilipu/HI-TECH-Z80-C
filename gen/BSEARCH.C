char *
bsearch(key, base, nel, width, cmp)
char *		key;
char *		base;
unsigned	nel;
unsigned	width;
int		(*cmp)();
{
	unsigned	m;
	unsigned	n;
	int		c;
	char *		p;

	while(nel != 0) {
		m = nel / 2;
		n = m * width;
		p = base + n;
		c = (*cmp)(key, p);
		if(c == 0)
			return p;
		if(c > 0) {
			base = p + width;
			nel = nel - m - 1;
		} else
			nel = m;
	}
	return (char *)0;
}
