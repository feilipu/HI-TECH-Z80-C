unsigned
strxfrm(s1, s2, n)
char *		s1;
char *		s2;
unsigned	n;
{
	unsigned	i;
	unsigned	len;

	len = 0;
	while(s2[len])
		len++;
	if(n != 0) {
		i = 0;
		while(i + 1 < n && s2[i]) {
			s1[i] = s2[i];
			i++;
		}
		s1[i] = 0;
	}
	return len;
}
