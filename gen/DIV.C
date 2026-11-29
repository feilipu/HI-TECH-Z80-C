typedef struct {
	int	quot;
	int	rem;
} div_t;

div_t
div(numer, denom)
int	numer;
int	denom;
{
	div_t	r;

	r.quot = numer / denom;
	r.rem = numer % denom;
	return r;
}
