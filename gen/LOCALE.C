#include	<locale.h>
#include	<limits.h>

static char		cname[] = "C";
static char		empty[] = "";
static char		dot[] = ".";
static struct lconv	conv;

char *
setlocale(cat, name)
int	cat;
char *	name;
{
	if(cat < LC_ALL || cat > LC_TIME)
		return 0;
	if(name == 0 || name[0] == 0)
		return cname;
	if(name[0] == 'C' && name[1] == 0)
		return cname;
	return 0;
}

struct lconv *
localeconv()
{
	conv.decimal_point = dot;
	conv.thousands_sep = empty;
	conv.grouping = empty;
	conv.int_curr_symbol = empty;
	conv.currency_symbol = empty;
	conv.mon_decimal_point = empty;
	conv.mon_thousands_sep = empty;
	conv.mon_grouping = empty;
	conv.positive_sign = empty;
	conv.negative_sign = empty;
	conv.int_frac_digits = CHAR_MAX;
	conv.frac_digits = CHAR_MAX;
	conv.p_cs_precedes = CHAR_MAX;
	conv.p_sep_by_space = CHAR_MAX;
	conv.n_cs_precedes = CHAR_MAX;
	conv.n_sep_by_space = CHAR_MAX;
	conv.p_sign_posn = CHAR_MAX;
	conv.n_sign_posn = CHAR_MAX;
	return &conv;
}
