#include	<stdio.h>
#include	<string.h>

extern	int	errno;

static void ps(char *s)
{
    while(*s)
        putc(*s++, stderr);
}

void perror(char *s)
{
    if(s && *s) {
        ps(s);
        ps(": ");
    }
    ps(strerror(errno));
    putc('\n', stderr);
}
