/*
 *	calloc - alloc space for n items of size s, and clear it to nulls
 */

extern char * malloc();
extern void	free(void *);

char *
calloc(n, s)
unsigned n, s;
{
	register char *cp;

	if(s != 0)
		if(n > 65535 / s)
			return((char *)0);
	cp = malloc(n *= s);
	if(cp == (char *)0)
		return((char *)0);
	if(n) {
		*cp = 0;
		if(--n)
			bmove(cp, &cp[1], n);
	}
	return(cp);
}

cfree(s)
void *	s;
{
	free(s);
}
