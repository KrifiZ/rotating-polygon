#include <ctype.h>
#include <errno.h>
#include <limits.h>

static int char_to_digit(int c)
{
	if (c >= '0' && c <= '9')
		return c - '0';
	else if (c >= 'A' && c <= 'Z')
		return c - 'A' + 10;
	else if (c >= 'a' && c <= 'z')
		return c - 'a' + 10;
	return 36;
}

static const char *skip_whitespace(const char *s)
{
	while (isspace((unsigned char)*s))
		s++;
	return s;
}

static const char *parse_sign(const char *s, int *negative)
{
	*negative = 0;
	if (*s == '-') {
		*negative = 1;
		s++;
	} else if (*s == '+') {
		s++;
	}
	return s;
}

static const char *detect_base(const char *s, int *base)
{
	if ((*base == 0 || *base == 16) &&
	    s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) {
		if (char_to_digit((unsigned char)s[2]) < 16) {
			*base = 16;
			return s + 2;
		}
		if (*base == 0)
			*base = 8;
		return s;
	}
	if (*base == 0)
		*base = (s[0] == '0') ? 8 : 10;
	return s;
}

static long accumulate_loop(const char *s, const char **end,
	int base, long cutoff, int cutlim,
	int *overflow, int *any, int negative)
{
	long result = 0;

	for (;;) {
		int dig = char_to_digit((unsigned char)*s);
		if (dig >= base)
			break;
		*any = 1;
		s++;
		if (*overflow)
			continue;
		if (negative ? (result < cutoff) :
		    (result > cutoff)) {
			*overflow = 1;
		} else if (result == cutoff && dig > cutlim) {
			*overflow = 1;
		}
		if (*overflow)
			continue;
		result = negative ? result * base - dig :
			result * base + dig;
	}
	*end = s;
	return result;
}

static long handle_result(long result, int overflow,
	int negative)
{
	if (overflow) {
		errno = ERANGE;
		return negative ? LONG_MIN : LONG_MAX;
	}
	return result;
}

static long convert_digits(const char *s, const char **end,
	int base, int negative, int *any)
{
	long cutoff;
	int cutlim, overflow = 0;
	long result;

	*any = 0;
	if (negative) {
		cutoff = LONG_MIN / base;
		cutlim = -(int)(LONG_MIN % base);
	} else {
		cutoff = LONG_MAX / base;
		cutlim = (int)(LONG_MAX % base);
	}
	result = accumulate_loop(s, end, base, cutoff, cutlim,
		&overflow, any, negative);
	return handle_result(result, overflow, negative);
}

long strtol(const char *nptr, char **endptr, int base)
{
	const char *s = nptr;
	int negative, any;
	long result;

	if (base != 0 && (base < 2 || base > 36)) {
		errno = EINVAL;
		if (endptr)
			*endptr = (char *)nptr;
		return 0;
	}
	s = skip_whitespace(s);
	s = parse_sign(s, &negative);
	s = detect_base(s, &base);
	result = convert_digits(s, &s, base, negative, &any);
	if (endptr)
		*endptr = (char *)(any ? s : nptr);
	return result;
}
