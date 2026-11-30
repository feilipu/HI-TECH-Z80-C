#include	<ctype.h>

double
atof(s)
register char *	s;
{
	char	sign;
	double	l;
	short	exp;
	short	eexp;
	char	expsign;
	double	ten;

	ten = 10.0;
	while(isspace((unsigned char)*s))
		s++;
	expsign = sign = 0;
	if(*s == '-') {
		s++;
		sign = 1;
	} else if(*s == '+')
		s++;
	l = 0;
	exp = 0;
	while(isdigit((unsigned char)*s))
		l = ten*l + (double)((unsigned char)*s++ - '0');
	if(*s == '.')
		while(isdigit((unsigned char)*++s)) {
			exp--;
			l = ten*l + (double)((unsigned char)*s - '0');
		}
	eexp = 0;
	if(*s == 'e' || *s == 'E') {
		if(*++s == '-') {
			expsign = 1;
			s++;
		}
		if(*s == '+')
			s++;
		while(isdigit((unsigned char)*s))
			eexp = eexp*10 + (unsigned char)*s++ - '0';
		if(expsign)
			eexp = -eexp;
	}
	exp += eexp;
	while(exp < 0) {
		l = l / ten;
		exp++;
	}
	while(exp > 0) {
		l = l * ten;
		exp--;
	}
	if(sign)
		return -l;
	return l;
}

double
strtod(s, end)
char *	s;
char **	end;
{
	char *	start;
	char	sign;
	double	l;
	short	exp;
	short	eexp;
	char	expsign;
	double	ten;
	char *	emark;
	int	any;
	int	edig;

	start = s;
	ten = 10.0;
	while(isspace((unsigned char)*s))
		s++;
	expsign = sign = 0;
	if(*s == '-') {
		s++;
		sign = 1;
	} else if(*s == '+')
		s++;
	l = 0;
	exp = 0;
	any = 0;
	while(isdigit((unsigned char)*s)) {
		any = 1;
		l = ten*l + (double)((unsigned char)*s++ - '0');
	}
	if(*s == '.') {
		s++;
		while(isdigit((unsigned char)*s)) {
			any = 1;
			exp--;
			l = ten*l + (double)((unsigned char)*s++ - '0');
		}
	}
	eexp = 0;
	if(any && (*s == 'e' || *s == 'E')) {
		emark = s;
		edig = 0;
		s++;
		if(*s == '-') {
			expsign = 1;
			s++;
		} else if(*s == '+')
			s++;
		while(isdigit((unsigned char)*s)) {
			edig = 1;
			eexp = eexp*10 + (unsigned char)*s++ - '0';
		}
		if(!edig)
			s = emark;
		else if(expsign)
			eexp = -eexp;
	}
	if(!any) {
		if(end)
			*end = start;
		return 0.0;
	}
	if(end)
		*end = s;
	exp += eexp;
	while(exp < 0) {
		l = l / ten;
		exp++;
	}
	while(exp > 0) {
		l = l * ten;
		exp--;
	}
	if(sign)
		return -l;
	return l;
}
