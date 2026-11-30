extern void	_cleanup();
extern void	_exit();

#define	NEXIT	32

static void	(*funcs[NEXIT])();
static int	nexit;

int
atexit(fn)
void	(*fn)();
{
	if(nexit >= NEXIT)
		return 1;
	funcs[nexit++] = fn;
	return 0;
}

exit(v)
int	v;
{
	while(nexit)
		(*funcs[--nexit])();
	_cleanup();
	_exit(v);
}
