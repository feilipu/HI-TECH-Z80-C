/*
 *	fopen.c - stdio fopen 
 */

#include	<stdio.h>
#include	<unixio.h>

extern void	_settmp();

FILE *
fopen(name, mode)
char *	name, * mode;
{
	register FILE *	f;

	for(f = _iob ; f != &_iob[_NFILE] ; f++)
		if(!(f->_flag & (_IOREAD|_IOWRT)))
			break;
	if(f == &_iob[_NFILE])
		return((FILE *)NULL);
	return freopen(name, mode, f);
}

/*
 *	Adopt a descriptor from open() or creat(). _file is that same index.
 *	The caller still owns the descriptor if this returns NULL.
 */

FILE *
fdopen(fd, mode)
int	fd;
char *	mode;
{
	register FILE *	f;
	uchar		c;

	if(fd < 0)
		return (FILE *)NULL;
	for(f = _iob ; f != &_iob[_NFILE] ; f++)
		if(!(f->_flag & (_IOREAD|_IOWRT)))
			break;
	if(f == &_iob[_NFILE])
		return (FILE *)NULL;
	f->_flag &= _IOMYBUF;
	c = 0;
	switch(*mode) {

	case 'w':
		c++;
	case 'a':
		c++;
	case 'r':
		break;
	default:
		return (FILE *)NULL;
	}
	while(*++mode)
		if(*mode == 'b')
			f->_flag |= _IOBINARY;
		else if(*mode == '+')
			f->_flag |= _IORW;
		else
			break;
	f->_file = fd;
	if(!(f->_flag & (_IONBF|_IOMYBUF))) {
		f->_base = _bufallo();
		f->_size = BUFSIZ;
		if(f->_base == (char *)0)
			f->_base = (char *)-1;
	}
	if(f->_base == (char *)-1) {
		f->_base = (char *)0;
		f->_flag = 0;
		return (FILE *)NULL;
	}
	f->_ptr = f->_base;
	f->_cnt = 0;
	if(c)
		f->_flag |= _IOWRT;
	else
		f->_flag |= _IOREAD;
	if(c == 1)
		fseek(f, 0L, 2);
	return f;
}

char *
tmpnam(s)
char *	s;
{
	static char	buf[13];
	static unsigned	n;
	unsigned	k;
	int		i;
	int		fd;
	char *		p;

	if(!s)
		s = buf;
	for(i = 0 ; i < TMP_MAX ; i++) {
		k = n++;
		p = s;
		*p++ = 'T';
		*p++ = '0' + (k / 1000) % 10;
		*p++ = '0' + (k / 100) % 10;
		*p++ = '0' + (k / 10) % 10;
		*p++ = '0' + k % 10;
		*p++ = '.';
		*p++ = '$';
		*p++ = '$';
		*p++ = '$';
		*p = 0;
		fd = open(s, 0);
		if(fd < 0)
			return s;
		close(fd);
	}
	return (char *)0;
}

FILE *
tmpfile()
{
	char	name[13];
	FILE *	f;

	if(tmpnam(name) == (char *)0)
		return (FILE *)NULL;
	f = fopen(name, "w+b");
	if(!f) {
		remove(name);
		return (FILE *)NULL;
	}
	_settmp(f, name);
	return f;
}
