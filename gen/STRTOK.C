/*
**  strtok -- the two-argument C89 tokenizer STRING.H declares.
**  The first call passes the string. A later call with a null pointer
**  resumes after the token just returned. Leading delimiters are skipped
**  and the token is terminated in place. An empty delimiter string makes
**  the rest of the string one token.
**
**  tokscan is the previous four-argument copier: source, buffer, length,
**  and break characters. It copies into the buffer and returns the remainder
**  of the source. STRING.H does not declare it. Nothing in this tree calls it.
*/

#include <stddef.h>

static char *savs;

char *
strtok(s, delim)
char *s;
char *delim;
{
      char *tok;
      char *d;

      if (s == 0)
      {
            s = savs;
            if (s == 0)
                  return 0;
      }
      while (*s)
      {
            for (d = delim; *d; d++)
                  if (*s == *d)
                        break;
            if (*d == 0)
                  break;
            s++;
      }
      if (*s == 0)
      {
            savs = s;
            return 0;
      }
      tok = s;
      while (*s)
      {
            for (d = delim; *d; d++)
                  if (*s == *d)
                        break;
            if (*d)
                  break;
            s++;
      }
      if (*s)
            *s++ = 0;
      savs = s;
      return tok;
}

char *tokscan(char *s, char *tok, size_t toklen, char *brk)
{
      char *lim, *b;

      if (!*s)
            return NULL;

      lim = tok + toklen - 1;
      while (*s && (tok<lim))
      {
            for (b=brk;*b;b++)
            {
                  if (*s==*b)
                  {
                        *tok=0;
                        return(s);
                  }
            }
            *tok++ = *s++;
      }
      *tok = 0;
      return(s);
}
