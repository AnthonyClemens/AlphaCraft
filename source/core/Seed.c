#include <core/Seed.h>

#include <core/jmath.h>
#include <ctype.h>
#include <errno.h>
#include <stdlib.h>

static bool isBlank(const char* s) {
	for (; *s; s++)
		if (!isspace((unsigned char)*s)) return false;
	return true;
}

// Java String.hashCode over the UTF-16 code units; ASCII-only input maps 1:1.
static int32_t javaHashCode(const char* s) {
	int32_t h = 0;
	for (; *s; s++) h = jint_add(jint_mul(31, h), (unsigned char)*s);
	return h;
}

bool Seed_FromText(const char* text, int64_t* out_seed) {
	if (text == 0 || isBlank(text)) return false;

	char* end;
	errno = 0;
	long long n = strtoll(text, &end, 10);
	if (errno == 0 && end != text && *end == '\0') {
		*out_seed = (int64_t)n;
		return true;
	}

	*out_seed = javaHashCode(text);
	return true;
}
