#include	<ctype.h>

long
atol(s)
register char *	s;
{
	long	a;
	unsigned char	sign;

	while((_ctype_+1)[(unsigned char)*s] & _S)
		s++;
	a = 0;
	sign = 0;
	if(*s == '-') {
		sign++;
		s++;
	} else if(*s == '+')
		s++;
	while(isdigit((unsigned char)*s))
		a = a*10L + ((unsigned char)*s++ - '0');
	if(sign)
		return -a;
	return a;
}
