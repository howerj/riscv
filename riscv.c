// TODO: Get opts, help, load/save image and program, peripherals
#define RISCV_IMPLEMENTATION
#include "riscv.h"
#include <stdio.h>
#include <stdlib.h>

typedef struct {
	char *arg;   /* parsed argument */
	int index,   /* index into argument list */
	    option,  /* parsed option */
	    reset;   /* set to reset */
	char *place; /* internal use: scanner position */
	int  init;   /* internal use: initialized or not */
	FILE *error; /* turn error reporting on/off */
} custom_getopt_t;   /* getopt clone; with a few modifications */

/* Adapted from: <https://stackoverflow.com/questions/10404448>, this
 * could be extended to parse out numeric values, and do other things, but
 * that is not needed here. The function and structure should be turned
 * into a header only library. */
static int custom_getopt(custom_getopt_t *opt, const int argc, char *const argv[], const char *fmt) {
	assert(opt);
	assert(fmt);
	assert(argv);
	enum { BADARG_E = ':', BADCH_E = '?', BADIO_E = '!', };

	if (!(opt->init)) {
		opt->place = ""; /* option letter processing */
		opt->init  = 1;
		opt->index = 1;
	}

	if (opt->reset || !*opt->place) { /* update scanning pointer */
		opt->reset = 0;
		if (opt->index >= argc || *(opt->place = argv[opt->index]) != '-') {
			opt->place = "";
			return -1;
		}
		if (opt->place[1] && *++opt->place == '-') { /* found "--" */
			opt->index++;
			opt->place = "";
			return -1;
		}
	}

	const char *oli = NULL; /* option letter list index */
	if ((opt->option = *opt->place++) == ':' || !(oli = strchr(fmt, opt->option))) { /* option letter okay? */
		 /* if the user didn't specify '-' as an option, assume it means -1.  */
		if (opt->option == '-')
			return -1;
		if (!*opt->place)
			opt->index++;
		if (opt->error && *fmt != ':')
			if (fprintf(opt->error, "illegal option -- %c\n", opt->option) < 0)
				return BADIO_E;
		return BADCH_E;
	}

	if (*++oli != ':') { /* don't need argument */
		opt->arg = NULL;
		if (!*opt->place)
			opt->index++;
	} else {  /* need an argument */
		if (*opt->place) { /* no white space */
			opt->arg = opt->place;
		} else if (argc <= ++opt->index) { /* no arg */
			opt->place = "";
			if (*fmt == ':')
				return BADARG_E;
			if (opt->error)
				if (fprintf(opt->error, "option requires an argument -- %c\n", opt->option) < 0)
					return BADIO_E;
			return BADCH_E;
		} else	{ /* white space */
			opt->arg = argv[opt->index];
		}
		opt->place = "";
		opt->index++;
	}
	return opt->option; /* dump back option letter */
}

static int help(FILE *out, const char *arg0) {
	assert(out);
	assert(arg0);
	return fprintf(out, 
		"Usage: %s \n\n"
		"Project: A small RISC-V simulator built around a header only library\n"
		"License: " RISCV_PROJECT_LICENSE "\n"
		"Author:  " RISCV_PROJECT_AUTHOR "\n"
		"Repo:    " RISCV_PROJECT_REPO "\n"
		"Email:   " RISCV_PROJECT_EMAIL "\n"
		"\nOptions:\n"
		"\t-h, display this help message and quit.\n"
		"\nThis program return non-zero on error.\n\n"
		, arg0);
}

typedef struct {
	uint64_t *m;
	size_t mbytes;
} riscv_bus_t;

static int riscv_bus_fn(riscv_t *rv, const uint64_t addr, const int width, const int store, uint64_t *data) {
	assert(rv);
	assert(data);
	assert(width == 1 || width == 2 || width == 4 || width == 8);

	return 0;
}

int main(int argc, char **argv) {
	static uint64_t memory[1024 * 1024 * 8];
	custom_getopt_t opt = { .init = 0, .error = stderr, };
	riscv_t rv = { .init = 0, };
	riscv_bus_t bus = { .m = memory, .mbytes = sizeof (memory), };
	long cycles = 0;

	for (int ch = 0; (ch = custom_getopt(&opt, argc, argv, "hc:")) != -1;) {
		switch (ch) {
		case 'h': return help(stderr, argv[0]) < 0;
		case 'c': cycles = atol(opt.arg); break;
		default: return 1;
		}
	}

	if (riscv_init(&rv, riscv_bus_fn, &bus, 0) < 0) return 1;

	for (long count = 0; !cycles || count < cycles; count++) {
		if (riscv_cycle(&rv))
			break;
	}

	return 0;
}

