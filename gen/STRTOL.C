#include	<ctype.h>
#include	<errno.h>

static int
val(c)
int	c;
{
	if(c >= '0' && c <= '9')
		return c - '0';
	if(c >= 'a' && c <= 'z')
		return c - 'a' + 10;
	if(c >= 'A' && c <= 'Z')
		return c - 'A' + 10;
	return 99;
}

static unsigned long
scan(s, end, base, negp, ovfp)
char *		s;
char **		end;
int		base;
int *		negp;
int *		ovfp;
{
	char *		start;
	unsigned long	acc;
	unsigned long	lim;
	int		neg;
	int		any;
	int		d;
	int		ovf;

	start = s;
	neg = 0;
	any = 0;
	ovf = 0;
	acc = 0;
	while((_ctype_+1)[(unsigned char)*s] & _S)
		s++;
	if(*s == '-' || *s == '+') {
		if(*s == '-')
			neg = 1;
		s++;
	}
	if(base == 0) {
		if(*s == '0' && (s[1] == 'x' || s[1] == 'X') && val((unsigned char)s[2]) < 16)
			base = 16;
		else if(*s == '0')
			base = 8;
		else
			base = 10;
	}
	if(base < 2 || base > 36) {
		if(end)
			*end = start;
		*negp = 0;
		*ovfp = 0;
		return 0;
	}
	if(base == 16 && *s == '0' && (s[1] == 'x' || s[1] == 'X') && val((unsigned char)s[2]) < 16)
		s += 2;
	lim = ~0L;
	while((d = val((unsigned char)*s)) < base) {
		if(ovf || acc > lim / base || (acc == lim / base && (unsigned)d > lim % base))
			ovf = 1;
		else {
			any = 1;
			acc = acc * base + d;
		}
		s++;
	}
	if(!any) {
		if(end)
			*end = start;
		*negp = 0;
		*ovfp = 0;
		return 0;
	}
	if(end)
		*end = s;
	*negp = neg;
	*ovfp = ovf;
	return acc;
}

long
strtol(s, end, base)
char *	s;
char **	end;
int	base;
{
	int		neg;
	int		ovf;
	unsigned long	mag;
	unsigned long	neg_lim;

	mag = scan(s, end, base, &neg, &ovf);
	neg_lim = (unsigned long)0x8000 << 16;
	if(neg) {
		if(ovf || mag > neg_lim) {
			errno = ERANGE;
			return -2147483647L - 1;
		}
		if(mag == neg_lim)
			return -2147483647L - 1;
		return -(long)mag;
	}
	if(ovf || mag > neg_lim - 1) {
		errno = ERANGE;
		return 2147483647L;
	}
	return (long)mag;
}

unsigned long
strtoul(s, end, base)
char *	s;
char **	end;
int	base;
{
	int		neg;
	int		ovf;
	unsigned long	mag;

	mag = scan(s, end, base, &neg, &ovf);
	if(ovf) {
		errno = ERANGE;
		return ~0L;
	}
	if(neg)
		return 0L - mag;
	return mag;
}
