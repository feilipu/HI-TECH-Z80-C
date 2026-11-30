#include	<stdio.h>
#include	<stdarg.h>

extern int	_doprnt();

fprintf(file, f, a)
FILE *	file;
char *	f;
int	a;
{
	return(_doprnt(file, f, &a));
}

vfprintf(file, f, ap)
FILE *	file;
char *	f;
va_list	ap;
{
	return(_doprnt(file, f, *ap));
}
