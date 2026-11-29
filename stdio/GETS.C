/*
 *  gets and fgets for HI-TECH C stdio
 */

#include    <stdio.h>
#include    <string.h>

char *fgets(char *s, int n, register FILE *f)
{
    char *s1 = s;
    int c;
    int n0;

    n0 = n;
    while (--n && (c = fgetc(f)) != EOF && (*s++ = c) != '\n')
        /* VOID */;
    *s = 0;
    if (s == s1) {
        if (n0 == 1)
            return s1;
        return (char *)NULL;
    }
    return s1;
}

char *gets(char *s)
{
    if ((s = fgets(s, -1, stdin)) == (char *)NULL)
        return (char *)NULL;
    if (s[strlen(s)-1] == '\n')
        s[strlen(s)-1] = 0;
    return s;
}
