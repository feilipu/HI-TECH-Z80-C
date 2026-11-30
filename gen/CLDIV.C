/*	C89 ldiv. The assembly module ldiv is gen/LDIV.AS and has no underscore. */

typedef struct {
	long	quot;
	long	rem;
} ldiv_t;

ldiv_t
ldiv(numer, denom)
long	numer;
long	denom;
{
	ldiv_t	r;

	r.quot = numer / denom;
	r.rem = numer % denom;
	return r;
}
