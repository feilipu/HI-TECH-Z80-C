#ifndef _HTC_STDARG_H
#define _HTC_STDARG_H

/*	Macros for accessing variable arguments */

typedef void *	va_list[1];

/* A smaller last parameter still occupies an int slot. */
#define	va_start(ap, parmn)	*ap = (char *)&parmn + (sizeof parmn < sizeof(int) ? sizeof(int) : sizeof parmn)

#define	va_arg(ap, type)	(*(*(type **)ap)++)

#define	va_end(ap)

#endif
