/*
 *	fclose - for HI-TECH C Z80 CP/M stdio
 */

#include	<stdio.h>
#include	<unixio.h>

static char	_tmpn[_NFILE][13];

void
_settmp(f, s)
FILE *	f;
char *	s;
{
	register char *	d;
	int		i;

	i = f - _iob;
	if(i < 0 || i >= _NFILE)
		return;
	d = _tmpn[i];
	while(*s && d < _tmpn[i] + 12)
		*d++ = *s++;
	*d = 0;
}

fclose(f)
register FILE *	f;
{
	int	i;
	int	n;

	if(!(f->_flag & (_IOREAD|_IOWRT)))
		return(EOF);
	fflush(f);
	f->_flag &= ~(_IOREAD|_IOWRT|_IONBF|_IOLBF);
	if(f->_base && !(f->_flag & _IOMYBUF)) {
		_buffree(f->_base);
		f->_base = (char *)NULL;
	}
	i = f - _iob;
	if(close(fileno(f)) == -1 || f->_flag & _IOERR)
		n = EOF;
	else
		n = 0;
	if(i >= 0 && i < _NFILE && _tmpn[i][0]) {
		unlink(_tmpn[i]);
		_tmpn[i][0] = 0;
	}
	return n;
}
