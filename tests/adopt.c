#include <string.h>

#include "clar.h"
#include "adopt.h"

typedef struct {
	adopt_spec *spec;
	const char *arg;
} adopt_expected;

static void test_parse(
	adopt_spec *specs,
	char *args[],
	size_t argslen,
	adopt_expected expected[],
	size_t expectlen)
{
	adopt_parser parser;
	adopt_opt opt;
	size_t i;

	adopt_parser_init(&parser, specs, args, argslen, ADOPT_PARSE_DEFAULT);

	for (i = 0; i < expectlen; ++i) {
		cl_assert(adopt_parser_next(&opt, &parser) > 0);

		cl_assert_equal_p(expected[i].spec, opt.spec);

		if (expected[i].arg && expected[i].spec == NULL)
			cl_assert_equal_s(expected[i].arg, opt.arg);
		else if (expected[i].arg)
			cl_assert_equal_s(expected[i].arg, opt.value);
		else
			cl_assert(opt.value == NULL);
	}

	cl_assert(adopt_parser_next(&opt, &parser) == 0);
}

static void test_returns_missing_value(
	adopt_spec *specs,
	char *args[],
	size_t argslen)
{
	adopt_parser parser;
	adopt_opt opt;
	adopt_status_t status;

	adopt_parser_init(&parser, specs, args, argslen, ADOPT_PARSE_DEFAULT);

	status = adopt_parser_next(&opt, &parser);
	cl_assert_equal_i(ADOPT_STATUS_MISSING_VALUE, status);
}

void test_adopt__empty(void)
{
	int foo = 0, bar = 0;

	adopt_spec specs[] = {
		{ ADOPT_TYPE_SWITCH, "foo", 0, &foo, 'f' },
		{ ADOPT_TYPE_SWITCH, "bar", 0, &bar, 'b' },
		{ 0 }
	};

	/* Parse an empty arg list */
	test_parse(specs, NULL, 0, NULL, 0);
	cl_assert_equal_i(0, foo);
	cl_assert_equal_i(0, bar);
}

void test_adopt__args(void)
{
	int foo = 0, bar = 0;

	adopt_spec specs[] = {
		{ ADOPT_TYPE_SWITCH, "foo", 0, &foo, 'f' },
		{ ADOPT_TYPE_SWITCH, "bar", 0, &bar, 'b' },
		{ 0 }
	};

	char *args[] = { "bare1", "bare2" };
	adopt_expected expected[] = {
		{ NULL, "bare1" },
		{ NULL, "bare2" },
	};

	/* Parse an arg list with only bare arguments */
	test_parse(specs, args, 2, expected, 2);
	cl_assert_equal_i(0, foo);
	cl_assert_equal_i(0, bar);
}

void test_adopt__unknown(void)
{
	int foo = 0, bar = 0;

	adopt_spec specs[] = {
		{ ADOPT_TYPE_SWITCH, "foo", 0, &foo, 'f' },
		{ ADOPT_TYPE_SWITCH, "bar", 0, &bar, 'b' },
		{ 0 }
	};

	char *args[] = { "--unknown-long", "-u" };
	adopt_expected expected[] = {
		{ NULL, "--unknown-long" },
		{ NULL, "-u" },
	};

	/* Parse an arg list with only bare arguments */
	test_parse(specs, args, 2, expected, 2);
	cl_assert_equal_i(0, foo);
	cl_assert_equal_i(0, bar);
}

void test_adopt__returns_unknown_option(void)
{
	adopt_parser parser;
	adopt_opt opt;
	adopt_status_t status;
	int foo = 0, bar = 0;

	adopt_spec specs[] = {
		{ ADOPT_TYPE_SWITCH, "foo", 0, &foo, 'f' },
		{ ADOPT_TYPE_SWITCH, "bar", 0, &bar, 'b' },
		{ 0 }
	};

	char *args[] = { "--unknown-long", "-u" };

	adopt_parser_init(&parser, specs, args, 2, ADOPT_PARSE_DEFAULT);

	status = adopt_parser_next(&opt, &parser);
	cl_assert_equal_i(ADOPT_STATUS_UNKNOWN_OPTION, status);
}

void test_adopt__bool(void)
{
	int foo = 0, bar = 0;

	adopt_spec specs[] = {
		{ ADOPT_TYPE_BOOL, "foo", 0, &foo, 0 },
		{ ADOPT_TYPE_BOOL, "bar", 0, &bar, 0 },
		{ 0 }
	};

	char *args[] = { "--foo", "-b" };
	adopt_expected expected[] = {
		{ &specs[0], NULL },
		{ NULL, "-b" },
	};

	/* Parse an arg list with only bare arguments */
	test_parse(specs, args, 2, expected, 2);
	cl_assert_equal_i(1, foo);
	cl_assert_equal_i(0, bar);
}

void test_adopt__bool_converse(void)
{
	int foo = 1, bar = 0;

	adopt_spec specs[] = {
		{ ADOPT_TYPE_BOOL, "foo", 0, &foo, 0 },
		{ ADOPT_TYPE_BOOL, "bar", 0, &bar, 0 },
		{ 0 }
	};

	char *args[] = { "--no-foo", "--bar" };
	adopt_expected expected[] = {
		{ &specs[0], NULL },
		{ &specs[1], NULL },
	};

	/* Parse an arg list with only bare arguments */
	test_parse(specs, args, 2, expected, 2);
	cl_assert_equal_i(0, foo);
	cl_assert_equal_i(1, bar);
}

void test_adopt__bool_converse_overrides(void)
{
	int foo = 0, bar = 0;

	adopt_spec specs[] = {
		{ ADOPT_TYPE_BOOL, "foo", 0, &foo, 0 },
		{ ADOPT_TYPE_BOOL, "bar", 0, &bar, 0 },
		{ 0 }
	};

	char *args[] = { "--foo", "--bar", "--no-foo" };
	adopt_expected expected[] = {
		{ &specs[0], NULL },
		{ &specs[1], NULL },
		{ &specs[0], NULL },
	};

	/* Parse an arg list with only bare arguments */
	test_parse(specs, args, 3, expected, 3);
	cl_assert_equal_i(0, foo);
	cl_assert_equal_i(1, bar);
}

void test_adopt__long_switches1(void)
{
	int foo = 0, bar = 0;

	adopt_spec specs[] = {
		{ ADOPT_TYPE_SWITCH, "foo", 0, &foo, 'f' },
		{ ADOPT_TYPE_SWITCH, "bar", 0, &bar, 'b' },
		{ 0 }
	};

	char *args1[] = { "--foo", "bare1" };
	adopt_expected expected1[] = {
		{ &specs[0], NULL },
		{ NULL, "bare1" },
	};

	/* Parse --foo bare1 */
	test_parse(specs, args1, 2, expected1, 2);
	cl_assert_equal_i('f', foo);
	cl_assert_equal_i(0, bar);
}

void test_adopt__long_switches2(void)
{
	int foo = 0, bar = 0;

	adopt_spec specs[] = {
		{ ADOPT_TYPE_SWITCH, "foo", 0, &foo, 'f' },
		{ ADOPT_TYPE_SWITCH, "bar", 0, &bar, 'b' },
		{ 0 }
	};

	char *args2[] = { "--foo", "--bar" };
	adopt_expected expected2[] = {
		{ &specs[0], NULL },
		{ &specs[1], NULL }
	};

	/* Parse --foo --bar */
	test_parse(specs, args2, 2, expected2, 2);
	cl_assert_equal_i('f', foo);
	cl_assert_equal_i('b', bar);
}


void test_adopt__long_switches3(void)
{
	int foo = 0, bar = 0;

	adopt_spec specs[] = {
		{ ADOPT_TYPE_SWITCH, "foo", 0, &foo, 'f' },
		{ ADOPT_TYPE_SWITCH, "bar", 0, &bar, 'b' },
		{ 0 }
	};

	char *args3[] = { "--foo", "bare2", "--bar", "-u" };
	adopt_expected expected3[] = {
		{ &specs[0], NULL },
		{ NULL, "bare2" },
		{ &specs[1], NULL },
		{ NULL, "-u" },
	};

	/* Parse --foo bare2 --bar -u */
	test_parse(specs, args3, 4, expected3, 4);
	cl_assert_equal_i('f', foo);
	cl_assert_equal_i('b', bar);
}

void test_adopt__long_values1(void)
{
	char *foo = NULL, *bar = NULL;

	adopt_spec specs[] = {
		{ ADOPT_TYPE_VALUE, "foo", 0, &foo, 0, ADOPT_USAGE_VALUE_OPTIONAL },
		{ ADOPT_TYPE_VALUE, "bar", 0, &bar, 0, ADOPT_USAGE_VALUE_OPTIONAL },
		{ 0 }
	};

	char *args1[] = { "--foo", "arg_1" };
	adopt_expected expected1[] = {
		{ &specs[0], NULL },
		{ NULL, "arg_1" },
	};

	/* Parse --foo arg_1: an optional value is never the next argument */
	test_parse(specs, args1, 2, expected1, 2);
	cl_assert_equal_s(NULL, foo);
	cl_assert_equal_s(NULL, bar);
}

void test_adopt__long_values2(void)
{
	char *foo = NULL, *bar = NULL;

	adopt_spec specs[] = {
		{ ADOPT_TYPE_VALUE, "foo", 0, &foo, 0, ADOPT_USAGE_VALUE_OPTIONAL },
		{ ADOPT_TYPE_VALUE, "bar", 0, &bar, 0, ADOPT_USAGE_VALUE_OPTIONAL },
		{ 0 }
	};

	char *args2[] = { "--foo", "--bar" };
	adopt_expected expected2[] = {
		{ &specs[0], NULL },
		{ &specs[1], NULL },
	};

	/* Parse --foo --bar */
	test_parse(specs, args2, 2, expected2, 2);
	cl_assert_equal_s(NULL, foo);
	cl_assert_equal_s(NULL, bar);
}

void test_adopt__long_values3(void)
{
	char *foo = NULL, *bar = NULL;

	adopt_spec specs[] = {
		{ ADOPT_TYPE_VALUE, "foo", 0, &foo, 0, ADOPT_USAGE_VALUE_OPTIONAL },
		{ ADOPT_TYPE_VALUE, "bar", 0, &bar, 0, ADOPT_USAGE_VALUE_OPTIONAL },
		{ 0 }
	};

	char *args3[] = { "--foo", "--arg_1", "--bar", "arg_2" };
	adopt_expected expected3[] = {
		{ &specs[0], NULL },
		{ NULL, "--arg_1" },
		{ &specs[1], NULL },
		{ NULL, "arg_2" },
	};

	/* Parse --foo --arg_1 --bar arg_2 */
	test_parse(specs, args3, 4, expected3, 4);
	cl_assert_equal_s(NULL, foo);
	cl_assert_equal_s(NULL, bar);
}

void test_adopt__long_values4(void)
{
	char *foo = NULL, *bar = NULL;

	adopt_spec specs[] = {
		{ ADOPT_TYPE_VALUE, "foo", 0, &foo, 0, ADOPT_USAGE_VALUE_OPTIONAL },
		{ ADOPT_TYPE_VALUE, "bar", 0, &bar, 0, ADOPT_USAGE_VALUE_OPTIONAL },
		{ 0 }
	};

	char *args4[] = { "--foo=--bar" };
	adopt_expected expected4[] = {
		{ &specs[0], "--bar" },
	};

	/* Parse --foo=bar */
	test_parse(specs, args4, 1, expected4, 1);
	cl_assert_equal_s("--bar", foo);
	cl_assert_equal_s(NULL, bar);
}

void test_adopt__long_values5(void)
{
	char *foo = NULL, *bar = NULL;

	adopt_spec specs[] = {
		{ ADOPT_TYPE_VALUE, "foo", 0, &foo, 0, ADOPT_USAGE_VALUE_OPTIONAL },
		{ ADOPT_TYPE_VALUE, "bar", 0, &bar, 0, ADOPT_USAGE_VALUE_OPTIONAL },
		{ 0 }
	};

	char *args5[] = { "--bar=" };
	adopt_expected expected5[] = {
		{ &specs[1], NULL },
	};

	/* Parse --bar= */
	test_parse(specs, args5, 1, expected5, 1);
	cl_assert_equal_s(NULL, foo);
	cl_assert_equal_s(NULL, bar);
}

void test_adopt__empty_value(void)
{
	char *foo = NULL, *bar = NULL;

	adopt_spec specs[] = {
		{ ADOPT_TYPE_VALUE, "foo", 'f', &foo, 0, ADOPT_USAGE_VALUE_EMPTY },
		{ ADOPT_TYPE_VALUE, "bar", 'b', &bar, 0 },
		{ 0 }
	};

	char *args1[] = { "--foo=", "--bar=baz" };
	adopt_expected expected1[] = {
		{ &specs[0], "" },
		{ &specs[1], "baz" },
	};

	char *args2[] = { "--foo", "baz" };
	adopt_expected expected2[] = {
		{ &specs[0], "baz" },
	};

	char *missing1[] = { "--foo" };
	char *missing2[] = { "-f" };
	char *missing3[] = { "--bar=" };

	/* Parse --foo= --bar=baz */
	test_parse(specs, args1, 2, expected1, 2);
	cl_assert_equal_s("", foo);
	cl_assert_equal_s("baz", bar);

	/* Parse --foo baz */
	test_parse(specs, args2, 2, expected2, 1);
	cl_assert_equal_s("baz", foo);

	test_returns_missing_value(specs, missing1, 1);
	test_returns_missing_value(specs, missing2, 1);
	test_returns_missing_value(specs, missing3, 1);
}

void test_adopt__returns_missing_value(void)
{
	char *foo = NULL, *bar = NULL;

	adopt_spec specs[] = {
		{ ADOPT_TYPE_VALUE, "foo", 'f', &foo, 0 },
		{ ADOPT_TYPE_VALUE, "bar", 'b', &bar, 0 },
		{ 0 }
	};
	char *missing1[] = { "--foo" };
	char *missing2[] = { "--foo=" };
	char *missing3[] = { "-f" };

	test_returns_missing_value(specs, missing1, 1);
	test_returns_missing_value(specs, missing2, 1);
	test_returns_missing_value(specs, missing3, 1);
}

void test_adopt__short_switches2(void)
{
	int foo = 0, bar = 0;

	adopt_spec specs[] = {
		{ ADOPT_TYPE_SWITCH, "foo", 'f', &foo, 'f' },
		{ ADOPT_TYPE_SWITCH, "bar", 'b', &bar, 'b' },
		{ 0 }
	};

	char *args2[] = { "-f", "-b" };
	adopt_expected expected2[] = {
		{ &specs[0], NULL },
		{ &specs[1], NULL }
	};

	/* Parse -f -b */
	test_parse(specs, args2, 2, expected2, 2);
	cl_assert_equal_i('f', foo);
	cl_assert_equal_i('b', bar);
}

void test_adopt__short_switches3(void)
{
	int foo = 0, bar = 0;

	adopt_spec specs[] = {
		{ ADOPT_TYPE_SWITCH, "foo", 'f', &foo, 'f' },
		{ ADOPT_TYPE_SWITCH, "bar", 'b', &bar, 'b' },
		{ 0 }
	};

	char *args3[] = { "-f", "bare2", "-b", "-u" };
	adopt_expected expected3[] = {
		{ &specs[0], NULL },
		{ NULL, "bare2" },
		{ &specs[1], NULL },
		{ NULL, "-u" },
	};

	/* Parse -f bare2 -b -u */
	test_parse(specs, args3, 4, expected3, 4);
	cl_assert_equal_i('f', foo);
	cl_assert_equal_i('b', bar);
}

void test_adopt__short_values1(void)
{
	char *foo = NULL, *bar = NULL;

	adopt_spec specs[] = {
		{ ADOPT_TYPE_VALUE, "foo", 'f', &foo, 0, ADOPT_USAGE_VALUE_OPTIONAL },
		{ ADOPT_TYPE_VALUE, "bar", 'b', &bar, 0, ADOPT_USAGE_VALUE_OPTIONAL },
		{ 0 }
	};

	char *args1[] = { "-f", "arg_1" };
	adopt_expected expected1[] = {
		{ &specs[0], NULL },
		{ NULL, "arg_1" },
	};

	/* Parse -f arg_1: an optional value is never the next argument */
	test_parse(specs, args1, 2, expected1, 2);
	cl_assert_equal_s(NULL, foo);
	cl_assert_equal_s(NULL, bar);
}

void test_adopt__short_values2(void)
{
	char *foo = NULL, *bar = NULL;

	adopt_spec specs[] = {
		{ ADOPT_TYPE_VALUE, "foo", 'f', &foo, 0, ADOPT_USAGE_VALUE_OPTIONAL },
		{ ADOPT_TYPE_VALUE, "bar", 'b', &bar, 0, ADOPT_USAGE_VALUE_OPTIONAL },
		{ 0 }
	};

	char *args2[] = { "-f", "--bar" };
	adopt_expected expected2[] = {
		{ &specs[0], NULL },
		{ &specs[1], NULL },
	};

	/* Parse -f --bar */
	test_parse(specs, args2, 2, expected2, 2);
	cl_assert_equal_s(NULL, foo);
	cl_assert_equal_s(NULL, bar);
}

void test_adopt__short_values3(void)
{
	char *foo = NULL, *bar = NULL;

	adopt_spec specs[] = {
		{ ADOPT_TYPE_VALUE, "foo", 'f', &foo, 0, ADOPT_USAGE_VALUE_OPTIONAL },
		{ ADOPT_TYPE_VALUE, "bar", 'b', &bar, 0, ADOPT_USAGE_VALUE_OPTIONAL },
		{ 0 }
	};

	char *args3[] = { "-f", "--arg_1", "-b", "arg_2" };
	adopt_expected expected3[] = {
		{ &specs[0], NULL },
		{ NULL, "--arg_1" },
		{ &specs[1], NULL },
		{ NULL, "arg_2" },
	};

	/* Parse -f --arg_1 -b arg_2 */
	test_parse(specs, args3, 4, expected3, 4);
	cl_assert_equal_s(NULL, foo);
	cl_assert_equal_s(NULL, bar);
}

void test_adopt__short_values4(void)
{
	char *foo = NULL, *bar = NULL;

	adopt_spec specs[] = {
		{ ADOPT_TYPE_VALUE, "foo", 'f', &foo, 0, ADOPT_USAGE_VALUE_OPTIONAL },
		{ ADOPT_TYPE_VALUE, "bar", 'b', &bar, 0, ADOPT_USAGE_VALUE_OPTIONAL },
		{ 0 }
	};

	char *args4[] = { "-fbar" };
	adopt_expected expected4[] = {
		{ &specs[0], "bar" },
	};

	/* Parse -fbar */
	test_parse(specs, args4, 1, expected4, 1);
	cl_assert_equal_s("bar", foo);
	cl_assert_equal_s(NULL, bar);
}

void test_adopt__short_values5(void)
{
	char *foo = NULL, *bar = NULL;

	adopt_spec specs[] = {
		{ ADOPT_TYPE_VALUE, "foo", 'f', &foo, 0, ADOPT_USAGE_VALUE_OPTIONAL },
		{ ADOPT_TYPE_VALUE, "bar", 'b', &bar, 0, ADOPT_USAGE_VALUE_OPTIONAL },
		{ 0 }
	};

	char *args5[] = { "-b" };
	adopt_expected expected5[] = {
		{ &specs[1], NULL },
	};

	/* Parse -b */
	test_parse(specs, args5, 1, expected5, 1);
	cl_assert_equal_s(NULL, foo);
	cl_assert_equal_s(NULL, bar);
}

void test_adopt__literal(void)
{
	int foo = 0, bar = 0;

	adopt_spec specs[] = {
		{ ADOPT_TYPE_SWITCH, "foo", 0, &foo, 'f' },
		{ ADOPT_TYPE_SWITCH, "bar", 0, &bar, 'b' },
		{ ADOPT_TYPE_LITERAL },
		{ 0 }
	};

	char *args1[] = { "--foo", "--", "--bar" };
	adopt_expected expected1[] = {
		{ &specs[0], NULL },
		{ &specs[2], NULL },
		{ NULL, "--bar" },
	};

	/* Parse --foo -- --bar */
	test_parse(specs, args1, 3, expected1, 3);
	cl_assert_equal_i('f', foo);
	cl_assert_equal_i(0, bar);
}

void test_adopt__no_long_argument(void)
{
	int foo = 0, bar = 0;

	adopt_spec specs[] = {
		{ ADOPT_TYPE_SWITCH, NULL, 'f', &foo, 'f' },
		{ ADOPT_TYPE_SWITCH, "bar", 0, &bar, 'b' },
		{ 0 },
	};

	char *args1[] = { "-f", "--bar" };
	adopt_expected expected1[] = {
		{ &specs[0], NULL },
		{ &specs[1], NULL },
	};

	/* Parse -f --bar */
	test_parse(specs, args1, 2, expected1, 2);
	cl_assert_equal_i('f', foo);
	cl_assert_equal_i('b', bar);
}

void test_adopt__parse_oneshot(void)
{
	int foo = 0, bar = 0;
	adopt_opt result;

	adopt_spec specs[] = {
		{ ADOPT_TYPE_SWITCH, NULL, 'f', &foo, 'f' },
		{ ADOPT_TYPE_SWITCH, "bar", 0, &bar, 'b' },
		{ 0 },
	};

	char *args[] = { "-f", "--bar" };

	cl_must_pass(adopt_parse(&result, specs, args, 2, ADOPT_PARSE_DEFAULT));

	cl_assert_equal_i('f', foo);
	cl_assert_equal_i('b', bar);

	cl_assert_equal_i(ADOPT_STATUS_DONE, result.status);
	cl_assert_equal_p(NULL, result.arg);
	cl_assert_equal_p(NULL, result.value);
}

void test_adopt__parse_oneshot_unknown_option(void)
{
	int foo = 0, bar = 0;
	adopt_opt result;

	adopt_spec specs[] = {
		{ ADOPT_TYPE_SWITCH, NULL, 'f', &foo, 'f' },
		{ ADOPT_TYPE_SWITCH, "bar", 0, &bar, 'b' },
		{ 0 },
	};

	char *args[] = { "-f", "--bar", "--asdf" };

	cl_assert_equal_i(ADOPT_STATUS_UNKNOWN_OPTION, adopt_parse(&result, specs, args, 3, ADOPT_PARSE_DEFAULT));
}

void test_adopt__parse_oneshot_missing_value(void)
{
	int foo = 0;
	char *bar = NULL;
	adopt_opt result;

	adopt_spec specs[] = {
		{ ADOPT_TYPE_SWITCH, NULL, 'f', &foo, 'f' },
		{ ADOPT_TYPE_VALUE,  "bar", 0,  &bar, 'b' },
		{ 0 },
	};

	char *args[] = { "-f", "--bar" };

	cl_assert_equal_i(ADOPT_STATUS_MISSING_VALUE, adopt_parse(&result, specs, args, 2, ADOPT_PARSE_DEFAULT));
}

void test_adopt__parse_arg(void)
{
	int foo = 0;
	char *bar = NULL, *arg1 = NULL, *arg2 = NULL;
	adopt_opt result;

	adopt_spec specs[] = {
		{ ADOPT_TYPE_SWITCH, "foo", 'f', &foo,  'f' },
		{ ADOPT_TYPE_VALUE,  "bar",  0,  &bar,  'b' },
		{ ADOPT_TYPE_ARG,    "arg1", 0,  &arg1,  0  },
		{ ADOPT_TYPE_ARG,    "arg2", 0,  &arg2,  0  },
		{ 0 },
	};

	char *args[] = { "-f", "bar", "baz" };

	cl_must_pass(adopt_parse(&result, specs, args, 3, ADOPT_PARSE_DEFAULT));

	cl_assert_equal_i('f', foo);
	cl_assert_equal_p(NULL, bar);
	cl_assert_equal_s("bar", arg1);
	cl_assert_equal_p("baz", arg2);

	cl_assert_equal_i(ADOPT_STATUS_DONE, result.status);
	cl_assert_equal_p(NULL, result.arg);
	cl_assert_equal_p(NULL, result.value);
}

void test_adopt__parse_arg_mixed_with_switches(void)
{
	int foo = 0, bar = 0;
	char *arg1 = NULL, *arg2 = NULL;
	adopt_opt result;

	adopt_spec specs[] = {
		{ ADOPT_TYPE_SWITCH, "foo", 'f', &foo,  'f' },
		{ ADOPT_TYPE_ARG,    "arg1", 0,  &arg1,  0  },
		{ ADOPT_TYPE_SWITCH, "bar",  0,  &bar,  'b' },
		{ ADOPT_TYPE_ARG,    "arg2", 0,  &arg2,  0  },
		{ 0 },
	};

	char *args[] = { "-f", "bar", "baz", "--bar" };

	cl_must_pass(adopt_parse(&result, specs, args, 4, ADOPT_PARSE_DEFAULT));

	cl_assert_equal_i('f', foo);
	cl_assert_equal_i('b', bar);
	cl_assert_equal_s("bar", arg1);
	cl_assert_equal_p("baz", arg2);

	cl_assert_equal_i(ADOPT_STATUS_DONE, result.status);
	cl_assert_equal_p(NULL, result.arg);
	cl_assert_equal_p(NULL, result.value);
}

void test_adopt__accumulator(void)
{
	int foo = 0;
	adopt_opt result;
	char *argz;

	char *args_zero[] = { "foo", "bar", "baz" };
	char *args_one[] =  { "-f", "foo", "bar", "baz" };
	char *args_two[] =  { "-f", "-f", "foo", "bar", "baz" };
	char *args_four[] = { "-f", "-f", "-f", "-f", "foo", "bar", "baz" };

	adopt_spec specs[] = {
		{ ADOPT_TYPE_ACCUMULATOR, "foo", 'f', &foo,  0 },
		{ ADOPT_TYPE_ARGS,        "argz", 0,  &argz, 0 },
		{ 0 },
	};

	foo = 0;
	cl_must_pass(adopt_parse(&result, specs, args_zero, 3, ADOPT_PARSE_DEFAULT));
	cl_assert_equal_i(ADOPT_STATUS_DONE, result.status);
	cl_assert_equal_i(0, foo);

	foo = 0;
	cl_must_pass(adopt_parse(&result, specs, args_one, 4, ADOPT_PARSE_DEFAULT));
	cl_assert_equal_i(ADOPT_STATUS_DONE, result.status);
	cl_assert_equal_i(1, foo);

	foo = 0;
	cl_must_pass(adopt_parse(&result, specs, args_two, 5, ADOPT_PARSE_DEFAULT));
	cl_assert_equal_i(ADOPT_STATUS_DONE, result.status);
	cl_assert_equal_i(2, foo);

	foo = 0;
	cl_must_pass(adopt_parse(&result, specs, args_four, 7, ADOPT_PARSE_DEFAULT));
	cl_assert_equal_i(ADOPT_STATUS_DONE, result.status);
	cl_assert_equal_i(4, foo);
}

void test_adopt__accumulator_with_custom_incrementor(void)
{
	int foo = 0;
	adopt_opt result;
	char *argz;

	char *args_zero[] = { "foo", "bar", "baz" };
	char *args_one[] =  { "-f", "foo", "bar", "baz" };
	char *args_two[] =  { "-f", "-f", "foo", "bar", "baz" };
	char *args_four[] = { "-f", "-f", "-f", "-f", "foo", "bar", "baz" };

	adopt_spec specs[] = {
		{ ADOPT_TYPE_ACCUMULATOR, "foo", 'f', &foo,  42 },
		{ ADOPT_TYPE_ARGS,        "argz", 0,  &argz, 0  },
		{ 0 },
	};

	foo = 0;
	cl_must_pass(adopt_parse(&result, specs, args_zero, 3, ADOPT_PARSE_DEFAULT));
	cl_assert_equal_i(ADOPT_STATUS_DONE, result.status);
	cl_assert_equal_i(0, foo);

	foo = 0;
	cl_must_pass(adopt_parse(&result, specs, args_one, 4, ADOPT_PARSE_DEFAULT));
	cl_assert_equal_i(ADOPT_STATUS_DONE, result.status);
	cl_assert_equal_i(42, foo);

	foo = 0;
	cl_must_pass(adopt_parse(&result, specs, args_two, 5, ADOPT_PARSE_DEFAULT));
	cl_assert_equal_i(ADOPT_STATUS_DONE, result.status);
	cl_assert_equal_i(84, foo);

	foo = 0;
	cl_must_pass(adopt_parse(&result, specs, args_four, 7, ADOPT_PARSE_DEFAULT));
	cl_assert_equal_i(ADOPT_STATUS_DONE, result.status);
	cl_assert_equal_i(168, foo);
}

void test_adopt__parse_arg_with_literal(void)
{
	int foo = 0;
	char *bar = NULL, *arg1 = NULL, *arg2 = NULL;
	adopt_opt result;

	adopt_spec specs[] = {
		{ ADOPT_TYPE_SWITCH, "foo", 'f', &foo,  'f' },
		{ ADOPT_TYPE_VALUE,  "bar",  0,  &bar,  'b' },
		{ ADOPT_TYPE_LITERAL },
		{ ADOPT_TYPE_ARG,    "arg1", 0,  &arg1,  0  },
		{ ADOPT_TYPE_ARG,    "arg2", 0,  &arg2,  0  },
		{ 0 },
	};

	char *args[] = { "-f", "--", "--bar" };

	cl_must_pass(adopt_parse(&result, specs, args, 3, ADOPT_PARSE_DEFAULT));

	cl_assert_equal_i('f', foo);
	cl_assert_equal_p(NULL, bar);
	cl_assert_equal_s("--bar", arg1);
	cl_assert_equal_p(NULL, arg2);

	cl_assert_equal_i(ADOPT_STATUS_DONE, result.status);
	cl_assert_equal_p(NULL, result.arg);
	cl_assert_equal_p(NULL, result.value);
}

void test_adopt__parse_args(void)
{
	int foo = 0;
	char *bar = NULL, **argz = NULL;
	adopt_opt result;

	adopt_spec specs[] = {
		{ ADOPT_TYPE_SWITCH, "foo", 'f', &foo,  'f' },
		{ ADOPT_TYPE_VALUE,  "bar",  0,  &bar,  'b' },
		{ ADOPT_TYPE_ARGS,   "argz", 0,  &argz,  0  },
		{ 0 },
	};

	char *args[] = { "-f", "--bar", "BRR", "one", "two", "three", "four" };

	cl_must_pass(adopt_parse(&result, specs, args, 7, ADOPT_PARSE_DEFAULT));

	cl_assert_equal_i(ADOPT_STATUS_DONE, result.status);
	cl_assert_equal_p(NULL, result.arg);
	cl_assert_equal_p(NULL, result.value);
	cl_assert_equal_i(4, result.args_len);

	cl_assert_equal_i('f', foo);
	cl_assert_equal_s("BRR", bar);
	cl_assert(argz);
	cl_assert_equal_s("one", argz[0]);
	cl_assert_equal_s("two", argz[1]);
	cl_assert_equal_s("three", argz[2]);
	cl_assert_equal_s("four", argz[3]);
}

void test_adopt__parse_args_with_literal(void)
{
	int foo = 0;
	char *bar = NULL, **argz = NULL;
	adopt_opt result;

	adopt_spec specs[] = {
		{ ADOPT_TYPE_SWITCH, "foo", 'f', &foo,  'f' },
		{ ADOPT_TYPE_VALUE,  "bar",  0,  &bar,  'b' },
		{ ADOPT_TYPE_LITERAL },
		{ ADOPT_TYPE_ARGS,   "argz", 0,  &argz,  0  },
		{ 0 },
	};

	char *args[] = { "-f", "--", "--bar", "asdf", "--baz" };

	cl_must_pass(adopt_parse(&result, specs, args, 5, ADOPT_PARSE_DEFAULT));

	cl_assert_equal_i(ADOPT_STATUS_DONE, result.status);
	cl_assert_equal_p(NULL, result.arg);
	cl_assert_equal_p(NULL, result.value);
	cl_assert_equal_i(3, result.args_len);

	cl_assert_equal_i('f', foo);
	cl_assert_equal_p(NULL, bar);
	cl_assert(argz);
	cl_assert_equal_s("--bar", argz[0]);
	cl_assert_equal_s("asdf", argz[1]);
	cl_assert_equal_s("--baz", argz[2]);
}

void test_adopt__parse_args_implies_literal(void)
{
	int foo = 0;
	char *bar = NULL, **argz = NULL;
	adopt_opt result;

	adopt_spec specs[] = {
		{ ADOPT_TYPE_SWITCH, "foo", 'f', &foo,  'f' },
		{ ADOPT_TYPE_VALUE,  "bar",  0,  &bar,  'b' },
		{ ADOPT_TYPE_ARGS,   "argz", 0,  &argz,  0  },
		{ 0 },
	};

	char *args[] = { "-f", "foo", "bar", "--bar" };

	cl_must_pass(adopt_parse(&result, specs, args, 4, ADOPT_PARSE_DEFAULT));

	cl_assert_equal_i(ADOPT_STATUS_DONE, result.status);
	cl_assert_equal_p(NULL, result.arg);
	cl_assert_equal_p(NULL, result.value);
	cl_assert_equal_i(3, result.args_len);

	cl_assert_equal_i('f', foo);
	cl_assert_equal_p(NULL, bar);
	cl_assert(argz);
	cl_assert_equal_s("foo", argz[0]);
	cl_assert_equal_s("bar", argz[1]);
	cl_assert_equal_s("--bar", argz[2]);
}

void test_adopt__parse_options_gnustyle(void)
{
	int foo = 0;
	char *bar = NULL, **argz = NULL;
	char **args;
	adopt_opt result;

	adopt_spec specs[] = {
		{ ADOPT_TYPE_SWITCH, "foo", 'f', &foo,  'f' },
		{ ADOPT_TYPE_VALUE,  "bar",  0,  &bar,   0  },
		{ ADOPT_TYPE_ARGS,   "argz", 0,  &argz,  0  },
		{ 0 },
	};

	/* allocate so that `adopt_parse` can reorder things */
	cl_assert(args = malloc(sizeof(char *) * 7));
	args[0] = "BRR";
	args[1] = "-f";
	args[2] = "one";
	args[3] = "two";
	args[4] = "--bar";
	args[5] = "three";
	args[6] = "four";

	cl_must_pass(adopt_parse(&result, specs, args, 7, ADOPT_PARSE_GNU));

	cl_assert_equal_i(ADOPT_STATUS_DONE, result.status);
	cl_assert_equal_p(NULL, result.arg);
	cl_assert_equal_p(NULL, result.value);
	cl_assert_equal_i(4, result.args_len);

	cl_assert_equal_i('f', foo);
	cl_assert_equal_s("three", bar);
	cl_assert(argz);
	cl_assert_equal_s("BRR", argz[0]);
	cl_assert_equal_s("one", argz[1]);
	cl_assert_equal_s("two", argz[2]);
	cl_assert_equal_s("four", argz[3]);

	free(args);
}

void test_adopt__parse_options_gnustyle_dangling_value(void)
{
	int foo = 0;
	char *bar = NULL, **argz = NULL;
	char **args;
	adopt_opt result;

	adopt_spec specs[] = {
		{ ADOPT_TYPE_SWITCH, "foo", 'f', &foo,  'f' },
		{ ADOPT_TYPE_VALUE,  "bar",  0,  &bar,   0  },
		{ ADOPT_TYPE_ARGS,   "argz", 0,  &argz,  0  },
		{ 0 },
	};

	/* allocate so that `adopt_parse` can reorder things */
	cl_assert(args = malloc(sizeof(char *) * 7));
	args[0] = "BRR";
	args[1] = "-f";
	args[2] = "one";
	args[3] = "two";
	args[4] = "three";
	args[5] = "four";
	args[6] = "--bar";

	cl_must_pass(adopt_parse(&result, specs, args, 7, ADOPT_PARSE_GNU));

	cl_assert_equal_i(ADOPT_STATUS_MISSING_VALUE, result.status);
	cl_assert_equal_s("--bar", result.arg);

	free(args);
}

void test_adopt__parse_options_gnustyle_with_compressed_shorts(void)
{
	int foo = 0, baz = 0;
	char *bar = NULL, **argz = NULL;
	char **args;
	adopt_opt result;

	adopt_spec specs[] = {
		{ ADOPT_TYPE_SWITCH, "foo", 'f', &foo,  'f' },
		{ ADOPT_TYPE_BOOL,   "baz", 'z', &baz,   0  },
		{ ADOPT_TYPE_VALUE,  "bar", 'b', &bar,  'b' },
		{ ADOPT_TYPE_ARGS,   "argz", 0,  &argz,  0  },
		{ 0 },
	};

	/* allocate so that `adopt_parse` can reorder things */
	cl_assert(args = malloc(sizeof(char *) * 7));
	args[0] = "BRR";
	args[1] = "-fzb";
	args[2] = "bar";
	args[3] = "one";
	args[4] = "two";
	args[5] = "three";
	args[6] = "four";

	cl_must_pass(adopt_parse(&result, specs, args, 7, ADOPT_PARSE_GNU));

	cl_assert_equal_i(ADOPT_STATUS_DONE, result.status);
	cl_assert_equal_p(NULL, result.arg);
	cl_assert_equal_p(NULL, result.value);
	cl_assert_equal_i(5, result.args_len);

	cl_assert_equal_i('f', foo);
	cl_assert_equal_s("bar", bar);
	cl_assert(argz);
	cl_assert_equal_s("BRR", argz[0]);
	cl_assert_equal_s("one", argz[1]);
	cl_assert_equal_s("two", argz[2]);
	cl_assert_equal_s("three", argz[3]);
	cl_assert_equal_s("four", argz[4]);

	free(args);
}

void test_adopt__compressed_shorts1(void)
{
	int foo = 0, baz = 0;
	char *bar = NULL, **argz = NULL;
	adopt_opt result;

	adopt_spec specs[] = {
		{ ADOPT_TYPE_SWITCH, "foo", 'f', &foo,  'f' },
		{ ADOPT_TYPE_BOOL,   "baz", 'z', &baz,   0  },
		{ ADOPT_TYPE_VALUE,  "bar", 'b', &bar,  'b' },
		{ ADOPT_TYPE_ARGS,   "argz", 0,  &argz,  0  },
		{ 0 },
	};

	char *args[] = { "-fzb", "asdf", "foobar" };

	cl_must_pass(adopt_parse(&result, specs, args, 3, ADOPT_PARSE_DEFAULT));

	cl_assert_equal_i(ADOPT_STATUS_DONE, result.status);
	cl_assert_equal_p(NULL, result.arg);
	cl_assert_equal_p(NULL, result.value);
	cl_assert_equal_i(1, result.args_len);

	cl_assert_equal_i('f', foo);
	cl_assert_equal_i(1, baz);
	cl_assert_equal_s("asdf", bar);
	cl_assert(argz);
	cl_assert_equal_s("foobar", argz[0]);
}

void test_adopt__compressed_shorts2(void)
{
	int foo = 0, baz = 0;
	char *bar = NULL, **argz = NULL;
	adopt_opt result;

	adopt_spec specs[] = {
		{ ADOPT_TYPE_SWITCH, "foo", 'f', &foo,  'f' },
		{ ADOPT_TYPE_BOOL,   "baz", 'z', &baz,   0  },
		{ ADOPT_TYPE_VALUE,  "bar", 'b', &bar,  'b' },
		{ ADOPT_TYPE_ARGS,   "argz", 0,  &argz,  0  },
		{ 0 },
	};

	char *args[] = { "-fzbasdf", "foobar" };

	cl_must_pass(adopt_parse(&result, specs, args, 2, ADOPT_PARSE_DEFAULT));

	cl_assert_equal_i(ADOPT_STATUS_DONE, result.status);
	cl_assert_equal_p(NULL, result.arg);
	cl_assert_equal_p(NULL, result.value);
	cl_assert_equal_i(1, result.args_len);

	cl_assert_equal_i('f', foo);
	cl_assert_equal_i(1, baz);
	cl_assert_equal_s("asdf", bar);
	cl_assert(argz);
	cl_assert_equal_s("foobar", argz[0]);
}

void test_adopt__compressed_shorts3(void)
{
	int foo = 0, baz = 0;
	char *bar = NULL, **argz = NULL;
	adopt_opt result;

	adopt_spec specs[] = {
		{ ADOPT_TYPE_SWITCH, "foo", 'f', &foo,  'f' },
		{ ADOPT_TYPE_BOOL,   "baz", 'z', &baz,   0  },
		{ ADOPT_TYPE_VALUE,  "bar", 'b', &bar,  'b' },
		{ ADOPT_TYPE_ARGS,   "argz", 0,  &argz,  0  },
		{ 0 },
	};

	char *args[] = { "-fbzasdf", "foobar" };

	cl_must_pass(adopt_parse(&result, specs, args, 2, ADOPT_PARSE_DEFAULT));

	cl_assert_equal_i(ADOPT_STATUS_DONE, result.status);
	cl_assert_equal_p(NULL, result.arg);
	cl_assert_equal_p(NULL, result.value);
	cl_assert_equal_i(1, result.args_len);

	cl_assert_equal_i('f', foo);
	cl_assert_equal_i(0, baz);
	cl_assert_equal_s("zasdf", bar);
	cl_assert(argz);
	cl_assert_equal_s("foobar", argz[0]);
}

void test_adopt__value_required(void)
{
	int foo = 0;
	char *bar = NULL, **argz = NULL;
	adopt_opt result;

	adopt_spec specs[] = {
		{ ADOPT_TYPE_SWITCH, "foo", 'f', &foo,  'f' },
		{ ADOPT_TYPE_VALUE,  "bar",  0,  &bar,  'b' },
		{ ADOPT_TYPE_ARGS,   "argz", 0,  &argz,  0  },
		{ 0 },
	};

	char *args[] = { "-f", "--bar" };

	cl_must_pass(adopt_parse(&result, specs, args, 2, ADOPT_PARSE_DEFAULT));

	cl_assert_equal_i(ADOPT_STATUS_MISSING_VALUE, result.status);
}

void test_adopt__required_choice_missing(void)
{
	int foo = 0;
	char *bar = NULL, **argz = NULL;
	adopt_opt result;

	adopt_spec specs[] = {
		{ ADOPT_TYPE_SWITCH, "foo", 'f', &foo,  'f', ADOPT_USAGE_REQUIRED },
		{ ADOPT_TYPE_VALUE,  "bar",  0,  &bar,  'b', ADOPT_USAGE_CHOICE },
		{ ADOPT_TYPE_ARGS,   "argz", 0,  &argz,  0,  0 },
		{ 0 },
	};

	char *args[] = { "foo", "bar" };

	cl_assert_equal_i(ADOPT_STATUS_MISSING_ARGUMENT, adopt_parse(&result, specs, args, 2, ADOPT_PARSE_DEFAULT));

	cl_assert_equal_i(ADOPT_STATUS_MISSING_ARGUMENT, result.status);
	cl_assert_equal_s("foo", result.spec->name);
	cl_assert_equal_i('f', result.spec->alias);
	cl_assert_equal_p(NULL, result.arg);
	cl_assert_equal_p(NULL, result.value);
	cl_assert_equal_i(2, result.args_len);
}

void test_adopt__required_choice_specified(void)
{
	int foo = 0;
	char *bar = NULL, *baz = NULL, **argz = NULL;
	adopt_opt result;

	adopt_spec specs[] = {
		{ ADOPT_TYPE_SWITCH, "foo", 'f', &foo,  'f', ADOPT_USAGE_REQUIRED },
		{ ADOPT_TYPE_VALUE,  "bar",  0,  &bar,  'b', ADOPT_USAGE_CHOICE },
		{ ADOPT_TYPE_ARG,    "baz",  0,  &baz,   0,  ADOPT_USAGE_REQUIRED },
		{ ADOPT_TYPE_ARGS,   "argz", 0,  &argz,  0,  0 },
		{ 0 },
	};

	char *args[] = { "--bar", "b" };

	cl_assert_equal_i(ADOPT_STATUS_MISSING_ARGUMENT, adopt_parse(&result, specs, args, 2, ADOPT_PARSE_DEFAULT));

	cl_assert_equal_i(ADOPT_STATUS_MISSING_ARGUMENT, result.status);
	cl_assert_equal_s("baz", result.spec->name);
	cl_assert_equal_i(0, result.spec->alias);
	cl_assert_equal_p(NULL, result.arg);
	cl_assert_equal_p(NULL, result.value);
	cl_assert_equal_i(0, result.args_len);
}

void test_adopt__choice_switch_or_arg_advances_arg(void)
{
	int foo = 0;
	char *bar = NULL, *baz = NULL, *final = NULL;
	adopt_opt result;

	adopt_spec specs[] = {
		{ ADOPT_TYPE_SWITCH, "foo",  'f', &foo,  'f', 0 },
		{ ADOPT_TYPE_SWITCH, "fooz", 'z', &foo,  'z', ADOPT_USAGE_CHOICE },
		{ ADOPT_TYPE_VALUE,  "bar",   0,  &bar,  'b', ADOPT_USAGE_CHOICE },
		{ ADOPT_TYPE_ARG,    "baz",   0,  &baz,   0,  ADOPT_USAGE_CHOICE },
		{ ADOPT_TYPE_ARG,    "final", 0,  &final, 0,  0 },
		{ 0 },
	};

	char *args[] = { "-z", "actually_final" };

	cl_assert_equal_i(ADOPT_STATUS_DONE, adopt_parse(&result, specs, args, 2, ADOPT_PARSE_DEFAULT));

	cl_assert_equal_i(ADOPT_STATUS_DONE, result.status);
	cl_assert_equal_p(NULL, result.arg);
	cl_assert_equal_p(NULL, result.value);
	cl_assert_equal_i(0, result.args_len);

	cl_assert_equal_i('z', foo);
	cl_assert_equal_p(NULL, bar);
	cl_assert_equal_p(NULL, baz);
	cl_assert_equal_s("actually_final", final);
}

void test_adopt__stop(void)
{
	int foo = 0, bar = 0, help = 0, baz = 0;
	adopt_opt result;

	adopt_spec specs[] = {
		{ ADOPT_TYPE_SWITCH, "foo",  'f', &foo,  'f', ADOPT_USAGE_REQUIRED },
		{ ADOPT_TYPE_SWITCH, "bar",   0,  &bar,  'b', ADOPT_USAGE_REQUIRED },
		{ ADOPT_TYPE_SWITCH, "help",  0,  &help, 'h', ADOPT_USAGE_STOP_PARSING },
		{ ADOPT_TYPE_SWITCH, "baz",   0,  &baz,  'z', ADOPT_USAGE_REQUIRED },
		{ 0 },
	};

	char *args[] = { "-f", "--help", "-z" };

	cl_assert_equal_i(ADOPT_STATUS_DONE, adopt_parse(&result, specs, args, 2, ADOPT_PARSE_DEFAULT));

	cl_assert_equal_i(ADOPT_STATUS_DONE, result.status);
	cl_assert_equal_s("--help", result.arg);
	cl_assert_equal_p(NULL, result.value);
	cl_assert_equal_i(0, result.args_len);

	cl_assert_equal_i('f', foo);
	cl_assert_equal_p('h', help);
	cl_assert_equal_p(0,   bar);
	cl_assert_equal_p(0,   baz);
}

void test_adopt__required_with_compressed_shorts(void)
{
	int a = 0, b = 0, c = 0, d = 0, e = 0;
	char *file = NULL;
	adopt_opt result;

	adopt_spec specs[] = {
		{ ADOPT_TYPE_SWITCH, "a", 'a', &a, 1 },
		{ ADOPT_TYPE_SWITCH, "b", 'b', &b, 1 },
		{ ADOPT_TYPE_SWITCH, "c", 'c', &c, 1 },
		{ ADOPT_TYPE_SWITCH, "d", 'd', &d, 1 },
		{ ADOPT_TYPE_SWITCH, "e", 'e', &e, 1 },
		{ ADOPT_TYPE_ARG, "file", 0, &file, 0, ADOPT_USAGE_REQUIRED },
		{ 0 }
	};

	char *args1[] = { "-abcde", "-abcde", "x" };
	char *args2[] = { "-abcde", "-abcde" };

	/* There may be more options given than arguments */
	cl_must_pass(adopt_parse(&result, specs, args1, 3, ADOPT_PARSE_DEFAULT));
	cl_assert_equal_i(ADOPT_STATUS_DONE, result.status);
	cl_assert(a && b && c && d && e);
	cl_assert_equal_s("x", file);

	file = NULL;
	cl_must_pass(adopt_parse(&result, specs, args2, 2, ADOPT_PARSE_DEFAULT));
	cl_assert_equal_i(ADOPT_STATUS_MISSING_ARGUMENT, result.status);
	cl_assert_equal_p(&specs[5], result.spec);
}

void test_adopt__optional_value_attached_to_short(void)
{
	int wide = 0;
	char *copies = NULL;

	adopt_spec specs[] = {
		{ ADOPT_TYPE_SWITCH, "wide", 'w', &wide, 1 },
		{ ADOPT_TYPE_VALUE, "copies", 'C', &copies, 0, ADOPT_USAGE_VALUE_OPTIONAL },
		{ 0 }
	};

	char *args1[] = { "-wC" };
	char *args2[] = { "-wC40" };
	char *args3[] = { "-CC" };
	adopt_expected expected1[] = { { &specs[0], NULL }, { &specs[1], NULL } };
	adopt_expected expected2[] = { { &specs[0], NULL }, { &specs[1], "40" } };
	adopt_expected expected3[] = { { &specs[1], "C" } };

	/* Parse -wC: a switch, then an option with no value */
	test_parse(specs, args1, 1, expected1, 2);
	cl_assert_equal_i(1, wide);
	cl_assert_equal_s(NULL, copies);

	/* Parse -wC40: a switch, then an option with the value "40" */
	wide = 0;
	test_parse(specs, args2, 1, expected2, 2);
	cl_assert_equal_i(1, wide);
	cl_assert_equal_s("40", copies);

	/* Parse -CC: as in git, the rest of the argument is the value */
	copies = NULL;
	test_parse(specs, args3, 1, expected3, 1);
	cl_assert_equal_s("C", copies);
}

void test_adopt__parse_options_gnustyle_optional_value(void)
{
	int foo = 0;
	char *bar = NULL, **argz = NULL;
	char **args;
	adopt_opt result;

	adopt_spec specs[] = {
		{ ADOPT_TYPE_SWITCH, "foo", 'f', &foo,  'f' },
		{ ADOPT_TYPE_VALUE,  "bar", 'b', &bar,   0, ADOPT_USAGE_VALUE_OPTIONAL },
		{ ADOPT_TYPE_ARGS,   "argz", 0,  &argz,  0  },
		{ 0 },
	};

	/* allocate so that `adopt_parse` can reorder things */
	cl_assert(args = malloc(sizeof(char *) * 5));
	args[0] = "one";
	args[1] = "-fb";
	args[2] = "two";
	args[3] = "--bar";
	args[4] = "three";

	cl_must_pass(adopt_parse(&result, specs, args, 5, ADOPT_PARSE_GNU));

	/* an optional value doesn't take the argument that follows it */
	cl_assert_equal_i(ADOPT_STATUS_DONE, result.status);
	cl_assert_equal_i(3, result.args_len);

	cl_assert_equal_i('f', foo);
	cl_assert_equal_s(NULL, bar);
	cl_assert(argz);
	cl_assert_equal_s("one", argz[0]);
	cl_assert_equal_s("two", argz[1]);
	cl_assert_equal_s("three", argz[2]);

	free(args);
}

static void test_usage(const adopt_spec specs[], const char *expected)
{
	char buf[1024];
	size_t len;
	FILE *file;

	cl_assert(file = tmpfile());
	cl_must_pass(adopt_usage_fprint(file, "cmd", specs));

	rewind(file);
	len = fread(buf, 1, sizeof(buf) - 1, file);
	buf[len] = '\0';
	fclose(file);

	cl_assert_equal_s(expected, buf);
}

void test_adopt__usage_values(void)
{
	char *msg = NULL, *key = NULL, *name = NULL, *sign = NULL;

	adopt_spec specs[] = {
		{ ADOPT_TYPE_VALUE, "message", 'm', &msg, 0, ADOPT_USAGE_REQUIRED, "msg" },
		{ ADOPT_TYPE_VALUE, "key", 'k', &key, 0, ADOPT_USAGE_VALUE_OPTIONAL, "keyid" },
		{ ADOPT_TYPE_VALUE, "name", 0, &name, 0, 0, "name" },
		{ ADOPT_TYPE_VALUE, "sign", 0, &sign, 0, ADOPT_USAGE_VALUE_OPTIONAL, "keyid" },
		{ 0 }
	};

	/* An optional value is shown attached, since it must be given so */
	test_usage(specs,
		"usage: cmd -m <msg> [-k[<keyid>]] [--name=<name>] [--sign[=<keyid>]]\n");
}

void test_adopt__repeatable(void)
{
	char *lines[ADOPT_REPEATABLE_SIZE] = { NULL };
	char *other = NULL;

	adopt_spec specs[] = {
		{ ADOPT_TYPE_VALUE, "line", 'L', lines, 0, ADOPT_USAGE_REPEATABLE },
		{ ADOPT_TYPE_VALUE, "other", 'o', &other, 0 },
		{ 0 }
	};

	char *args[] = { "-L", "1,2", "-L3,4", "--other", "x", "--line=5", "--line", "6," };
	adopt_expected expected[] = {
		{ &specs[0], "1,2" },
		{ &specs[0], "3,4" },
		{ &specs[1], "x" },
		{ &specs[0], "5" },
		{ &specs[0], "6," },
	};

	/* Every value is kept, in the order given, NULL terminated */
	test_parse(specs, args, 8, expected, 5);
	cl_assert_equal_s("1,2", lines[0]);
	cl_assert_equal_s("3,4", lines[1]);
	cl_assert_equal_s("5", lines[2]);
	cl_assert_equal_s("6,", lines[3]);
	cl_assert_equal_p(NULL, lines[4]);
	cl_assert_equal_s("x", other);
}

void test_adopt__repeatable_optional_value(void)
{
	char *copies[ADOPT_REPEATABLE_SIZE] = { NULL };

	adopt_spec specs[] = {
		{ ADOPT_TYPE_VALUE, "copies", 'C', copies, 0,
		  ADOPT_USAGE_VALUE_OPTIONAL | ADOPT_USAGE_REPEATABLE },
		{ 0 }
	};

	char *args[] = { "-C", "--copies", "-C50", "--copies=60" };
	adopt_expected expected[] = {
		{ &specs[0], NULL },
		{ &specs[0], NULL },
		{ &specs[0], "50" },
		{ &specs[0], "60" },
	};

	/* An optional value that isn't given is kept as an empty string */
	test_parse(specs, args, 4, expected, 4);
	cl_assert_equal_s("", copies[0]);
	cl_assert_equal_s("", copies[1]);
	cl_assert_equal_s("50", copies[2]);
	cl_assert_equal_s("60", copies[3]);
	cl_assert_equal_p(NULL, copies[4]);
}

void test_adopt__repeatable_appends(void)
{
	char *lines[ADOPT_REPEATABLE_SIZE] = { "default", NULL };

	adopt_spec specs[] = {
		{ ADOPT_TYPE_VALUE, "line", 'L', lines, 0, ADOPT_USAGE_REPEATABLE },
		{ 0 }
	};

	char *args[] = { "-L1" };
	adopt_expected expected[] = { { &specs[0], "1" } };

	/* Values are added after the ones that the array already holds */
	test_parse(specs, args, 1, expected, 1);
	cl_assert_equal_s("default", lines[0]);
	cl_assert_equal_s("1", lines[1]);
	cl_assert_equal_p(NULL, lines[2]);
}

void test_adopt__repeatable_too_many_values(void)
{
	char *lines[ADOPT_REPEATABLE_SIZE] = { NULL };
	char *args[ADOPT_REPEATABLE_SIZE];
	adopt_opt result;
	size_t i;

	adopt_spec specs[] = {
		{ ADOPT_TYPE_VALUE, "line", 'L', lines, 0, ADOPT_USAGE_REPEATABLE },
		{ 0 }
	};

	for (i = 0; i < ADOPT_REPEATABLE_SIZE; i++)
		args[i] = "-L1";

	/* The array holds one fewer values than its size... */
	cl_must_pass(adopt_parse(&result, specs, args,
		ADOPT_REPEATABLE_SIZE - 1, ADOPT_PARSE_DEFAULT));
	cl_assert_equal_i(ADOPT_STATUS_DONE, result.status);
	cl_assert_equal_s("1", lines[ADOPT_REPEATABLE_SIZE - 2]);
	cl_assert_equal_p(NULL, lines[ADOPT_REPEATABLE_SIZE - 1]);

	/* ...and one more is an error that keeps it NULL terminated */
	memset(lines, 0, sizeof(lines));
	cl_must_pass(adopt_parse(&result, specs, args,
		ADOPT_REPEATABLE_SIZE, ADOPT_PARSE_DEFAULT));
	cl_assert_equal_i(ADOPT_STATUS_TOO_MANY_VALUES, result.status);
	cl_assert_equal_p(&specs[0], result.spec);
	cl_assert_equal_p(NULL, lines[ADOPT_REPEATABLE_SIZE - 1]);
}

void test_adopt__required_groups(void)
{
	int foo = 0, verbose = 0;
	char *bar = NULL, *first = NULL, *second = NULL;
	adopt_opt result;

	adopt_spec specs[] = {
		{ ADOPT_TYPE_ARG,    "first",   0,  &first,    0,  ADOPT_USAGE_REQUIRED },
		{ ADOPT_TYPE_SWITCH, "verbose", 'v', &verbose, 1,  0 },
		{ ADOPT_TYPE_SWITCH, "foo",     'f', &foo,     1,  ADOPT_USAGE_REQUIRED },
		{ ADOPT_TYPE_VALUE,  "bar",     'b', &bar,     0,  ADOPT_USAGE_CHOICE },
		{ ADOPT_TYPE_ARG,    "second",  0,  &second,   0,  ADOPT_USAGE_REQUIRED },
		{ 0 },
	};

	char *all1[] = { "one", "-f", "two" };
	char *all2[] = { "one", "-v", "--bar=x", "two" };
	char *no_choice[] = { "one", "-v", "two" };
	char *no_second[] = { "one", "-b", "x" };
	char *none[] = { "-v" };

	/* Each group is given, by any of its choices */
	cl_assert_equal_i(ADOPT_STATUS_DONE, adopt_parse(&result, specs, all1, 3, ADOPT_PARSE_DEFAULT));
	cl_assert_equal_i(ADOPT_STATUS_DONE, adopt_parse(&result, specs, all2, 4, ADOPT_PARSE_DEFAULT));

	/* The first group that is not given is reported */
	cl_assert_equal_i(ADOPT_STATUS_MISSING_ARGUMENT, adopt_parse(&result, specs, no_choice, 3, ADOPT_PARSE_DEFAULT));
	cl_assert_equal_p(&specs[2], result.spec);

	cl_assert_equal_i(ADOPT_STATUS_MISSING_ARGUMENT, adopt_parse(&result, specs, no_second, 3, ADOPT_PARSE_DEFAULT));
	cl_assert_equal_p(&specs[4], result.spec);

	cl_assert_equal_i(ADOPT_STATUS_MISSING_ARGUMENT, adopt_parse(&result, specs, none, 1, ADOPT_PARSE_DEFAULT));
	cl_assert_equal_p(&specs[0], result.spec);
}

void test_adopt__required_groups_max(void)
{
	adopt_spec specs[66];
	char *values[65];
	char *args[65];
	adopt_opt result;
	size_t i;

	memset(specs, 0, sizeof(specs));

	for (i = 0; i < 64; i++) {
		specs[i].type = ADOPT_TYPE_ARG;
		specs[i].value = &values[i];
		specs[i].usage = ADOPT_USAGE_REQUIRED;
		args[i] = "x";
	}

	/* Every one of the most groups there can be is tracked */
	cl_assert_equal_i(ADOPT_STATUS_DONE, adopt_parse(&result, specs, args, 64, ADOPT_PARSE_DEFAULT));

	cl_assert_equal_i(ADOPT_STATUS_MISSING_ARGUMENT, adopt_parse(&result, specs, args, 63, ADOPT_PARSE_DEFAULT));
	cl_assert_equal_p(&specs[63], result.spec);

	/* One more is an error, whether or not the arguments are given */
	specs[64].type = ADOPT_TYPE_ARG;
	specs[64].value = &values[64];
	specs[64].usage = ADOPT_USAGE_REQUIRED;

	cl_assert_equal_i(ADOPT_STATUS_TOO_MANY_REQUIRED, adopt_parse(&result, specs, args, 65, ADOPT_PARSE_DEFAULT));
	cl_assert_equal_i(ADOPT_STATUS_TOO_MANY_REQUIRED, result.status);
	cl_assert_equal_i(ADOPT_STATUS_TOO_MANY_REQUIRED, adopt_parse(&result, specs, args, 0, ADOPT_PARSE_DEFAULT));
}

void test_adopt__required_choices_are_one_group(void)
{
	adopt_spec specs[131];
	int values[130];
	char *args[] = { "--x" };
	adopt_opt result;
	size_t i;

	memset(specs, 0, sizeof(specs));

	/* Required choices are one group, however many choices there are */
	for (i = 0; i < 130; i++) {
		specs[i].type = ADOPT_TYPE_SWITCH;
		specs[i].name = "x";
		specs[i].value = &values[i];
		specs[i].usage = i ? ADOPT_USAGE_CHOICE : ADOPT_USAGE_REQUIRED;
	}

	cl_assert_equal_i(ADOPT_STATUS_DONE, adopt_parse(&result, specs, args, 1, ADOPT_PARSE_DEFAULT));
	cl_assert_equal_i(ADOPT_STATUS_MISSING_ARGUMENT, adopt_parse(&result, specs, args, 0, ADOPT_PARSE_DEFAULT));
	cl_assert_equal_p(&specs[0], result.spec);
}

void test_adopt__lone_dash(void)
{
	int foo = 0;

	adopt_spec specs[] = {
		{ ADOPT_TYPE_SWITCH, "foo", 'f', &foo, 1 },
		{ 0 }
	};

	char *args[] = { "-", "-f", "-" };
	adopt_expected expected[] = {
		{ NULL, "-" },
		{ &specs[0], NULL },
		{ NULL, "-" },
	};

	/* A "-" alone is an argument, not an option */
	test_parse(specs, args, 3, expected, 3);
	cl_assert_equal_i(1, foo);
}

void test_adopt__lone_dash_is_arg(void)
{
	int foo = 0;
	char *msg = NULL, *file = NULL, **argz = NULL;
	adopt_opt result;

	adopt_spec specs[] = {
		{ ADOPT_TYPE_SWITCH, "foo",  'f', &foo,  1 },
		{ ADOPT_TYPE_VALUE,  "msg",  'm', &msg,  0 },
		{ ADOPT_TYPE_LITERAL },
		{ ADOPT_TYPE_ARG,    "file", 0,   &file, 0, ADOPT_USAGE_REQUIRED },
		{ ADOPT_TYPE_ARGS,   "argz", 0,   &argz, 0 },
		{ 0 }
	};

	char *args1[] = { "-f", "-", "-" };
	char *args2[] = { "-m", "-", "x" };
	char *args3[] = { "--", "-" };

	/* It fills the arguments, in order */
	cl_assert_equal_i(ADOPT_STATUS_DONE, adopt_parse(&result, specs, args1, 3, ADOPT_PARSE_DEFAULT));
	cl_assert_equal_i(1, foo);
	cl_assert_equal_s("-", file);
	cl_assert(argz);
	cl_assert_equal_s("-", argz[0]);
	cl_assert_equal_i(1, result.args_len);

	/* It can be the value of an option */
	file = NULL;
	cl_assert_equal_i(ADOPT_STATUS_DONE, adopt_parse(&result, specs, args2, 3, ADOPT_PARSE_DEFAULT));
	cl_assert_equal_s("-", msg);
	cl_assert_equal_s("x", file);

	/* And it's still an argument after "--" */
	file = NULL;
	cl_assert_equal_i(ADOPT_STATUS_DONE, adopt_parse(&result, specs, args3, 2, ADOPT_PARSE_DEFAULT));
	cl_assert_equal_s("-", file);
}

void test_adopt__parse_options_gnustyle_lone_dash(void)
{
	int foo = 0;
	char *bar = NULL, **argz = NULL;
	char **args;
	adopt_opt result;

	adopt_spec specs[] = {
		{ ADOPT_TYPE_SWITCH, "foo", 'f', &foo,  'f' },
		{ ADOPT_TYPE_VALUE,  "bar", 'b', &bar,   0  },
		{ ADOPT_TYPE_ARGS,   "argz", 0,  &argz,  0  },
		{ 0 },
	};

	/* allocate so that `adopt_parse` can reorder things */
	cl_assert(args = malloc(sizeof(char *) * 5));
	args[0] = "-";
	args[1] = "-f";
	args[2] = "one";
	args[3] = "-b";
	args[4] = "-";

	cl_must_pass(adopt_parse(&result, specs, args, 5, ADOPT_PARSE_GNU));

	/* A "-" stays among the arguments, unless it's a value */
	cl_assert_equal_i(ADOPT_STATUS_DONE, result.status);
	cl_assert_equal_i(2, result.args_len);

	cl_assert_equal_i('f', foo);
	cl_assert_equal_s("-", bar);
	cl_assert(argz);
	cl_assert_equal_s("-", argz[0]);
	cl_assert_equal_s("one", argz[1]);

	free(args);
}

typedef struct {
	int foo;
	char **argz;
	char *first, *second;
	size_t args_len;
	adopt_opt result;
} trailing_result;

/* Parse with specs: [--foo] [--] [<argz>...] <first> <second> */
static adopt_status_t parse_trailing(
	trailing_result *out,
	char **args,
	size_t args_len,
	uint32_t args_usage,
	uint32_t second_usage,
	unsigned int flags)
{
	adopt_status_t status;

	adopt_spec specs[] = {
		{ ADOPT_TYPE_SWITCH, "foo", 'f', &out->foo, 'f' },
		{ ADOPT_TYPE_LITERAL },
		{ ADOPT_TYPE_ARGS, "argz", 0, &out->argz, 0, args_usage, "argz" },
		{ ADOPT_TYPE_ARG, "first", 0, &out->first, 0, ADOPT_USAGE_REQUIRED, "first" },
		{ ADOPT_TYPE_ARG, "second", 0, &out->second, 0, second_usage, "second" },
		{ 0 },
	};

	memset(out, 0, sizeof(*out));
	status = adopt_parse(&out->result, specs, args, args_len, flags);
	out->args_len = out->result.args_len;

	/* The specs do not outlive this function; keep the missing name */
	if (status == ADOPT_STATUS_MISSING_ARGUMENT)
		out->result.arg = (char *)out->result.spec->name;
	out->result.spec = NULL;

	return status;
}

void test_adopt__args_then_required_arg(void)
{
	trailing_result r;
	char *args[] = { "one", "two", "three" };

	cl_assert_equal_i(ADOPT_STATUS_DONE,
		parse_trailing(&r, args, 3, 0, 0, ADOPT_PARSE_DEFAULT));
	cl_assert_equal_i(2, r.args_len);
	cl_assert_equal_p(&args[0], r.argz);
	cl_assert_equal_s("one", r.argz[0]);
	cl_assert_equal_s("two", r.argz[1]);
	cl_assert_equal_s("three", r.first);

	/* An optional argument after the list is never set */
	cl_assert_equal_p(NULL, r.second);
}

void test_adopt__args_then_many_required_args(void)
{
	trailing_result r;
	char *args[] = { "one", "two", "three" };

	cl_assert_equal_i(ADOPT_STATUS_DONE,
		parse_trailing(&r, args, 3, 0, ADOPT_USAGE_REQUIRED, ADOPT_PARSE_DEFAULT));
	cl_assert_equal_i(1, r.args_len);
	cl_assert_equal_s("one", r.argz[0]);
	cl_assert_equal_s("two", r.first);
	cl_assert_equal_s("three", r.second);
}

void test_adopt__required_arg_is_filled_before_args(void)
{
	trailing_result r;
	char *args[] = { "one" };

	/* The list is optional, and is empty */
	cl_assert_equal_i(ADOPT_STATUS_DONE,
		parse_trailing(&r, args, 1, 0, 0, ADOPT_PARSE_DEFAULT));
	cl_assert_equal_i(0, r.args_len);
	cl_assert_equal_p(NULL, r.argz);
	cl_assert_equal_s("one", r.first);

	/* The list is required, and is missing */
	cl_assert_equal_i(ADOPT_STATUS_MISSING_ARGUMENT,
		parse_trailing(&r, args, 1, ADOPT_USAGE_REQUIRED, 0, ADOPT_PARSE_DEFAULT));
	cl_assert_equal_s("argz", r.result.arg);

	/* There are too few for the arguments after the list */
	cl_assert_equal_i(ADOPT_STATUS_MISSING_ARGUMENT,
		parse_trailing(&r, args, 1, 0, ADOPT_USAGE_REQUIRED, ADOPT_PARSE_DEFAULT));
	cl_assert_equal_s("second", r.result.arg);

	cl_assert_equal_i(ADOPT_STATUS_MISSING_ARGUMENT,
		parse_trailing(&r, args, 0, 0, 0, ADOPT_PARSE_DEFAULT));
	cl_assert_equal_s("first", r.result.arg);
}

void test_adopt__args_then_required_arg_implies_literal(void)
{
	trailing_result r;
	char *args[] = { "one", "two", "--foo" };

	cl_assert_equal_i(ADOPT_STATUS_DONE,
		parse_trailing(&r, args, 3, 0, 0, ADOPT_PARSE_DEFAULT));
	cl_assert_equal_i(0, r.foo);
	cl_assert_equal_i(2, r.args_len);
	cl_assert_equal_s("--foo", r.first);
}

void test_adopt__args_then_required_arg_gnustyle(void)
{
	trailing_result r;
	char *args[] = { "one", "two", "--foo", "three" };
	char *last[] = { "one", "two", "--foo" };
	char *literal[] = { "--", "one", "two", "--foo" };

	cl_assert_equal_i(ADOPT_STATUS_DONE,
		parse_trailing(&r, args, 4, 0, 0, ADOPT_PARSE_FORCE_GNU));
	cl_assert_equal_i('f', r.foo);
	cl_assert_equal_i(2, r.args_len);
	cl_assert_equal_s("one", r.argz[0]);
	cl_assert_equal_s("two", r.argz[1]);
	cl_assert_equal_s("three", r.first);

	cl_assert_equal_i(ADOPT_STATUS_DONE,
		parse_trailing(&r, last, 3, 0, 0, ADOPT_PARSE_FORCE_GNU));
	cl_assert_equal_i('f', r.foo);
	cl_assert_equal_i(1, r.args_len);
	cl_assert_equal_s("one", r.argz[0]);
	cl_assert_equal_s("two", r.first);

	/* Arguments after "--" are not reordered */
	cl_assert_equal_i(ADOPT_STATUS_DONE,
		parse_trailing(&r, literal, 4, 0, 0, ADOPT_PARSE_FORCE_GNU));
	cl_assert_equal_i(0, r.foo);
	cl_assert_equal_i(2, r.args_len);
	cl_assert_equal_s("one", r.argz[0]);
	cl_assert_equal_s("two", r.argz[1]);
	cl_assert_equal_s("--foo", r.first);
}

void test_adopt__arg_then_args_then_required_arg(void)
{
	char *first = NULL, *last = NULL, **argz = NULL;
	adopt_parser parser;
	adopt_opt opt;
	char *args[] = { "one", "two", "three", "four" };

	adopt_spec specs[] = {
		{ ADOPT_TYPE_ARG,  "first", 0, &first, 0, ADOPT_USAGE_REQUIRED },
		{ ADOPT_TYPE_ARGS, "argz",  0, &argz,  0, 0 },
		{ ADOPT_TYPE_ARG,  "last",  0, &last,  0, ADOPT_USAGE_REQUIRED },
		{ 0 },
	};

	adopt_parser_init(&parser, specs, args, 4, ADOPT_PARSE_DEFAULT);

	cl_assert_equal_i(ADOPT_STATUS_OK, adopt_parser_next(&opt, &parser));
	cl_assert_equal_p(&specs[0], opt.spec);

	cl_assert_equal_i(ADOPT_STATUS_OK, adopt_parser_next(&opt, &parser));
	cl_assert_equal_p(&specs[1], opt.spec);
	cl_assert_equal_i(2, opt.args_len);

	cl_assert_equal_i(ADOPT_STATUS_OK, adopt_parser_next(&opt, &parser));
	cl_assert_equal_p(&specs[2], opt.spec);
	cl_assert_equal_s("four", opt.arg);

	cl_assert_equal_i(ADOPT_STATUS_DONE, adopt_parser_next(&opt, &parser));
	cl_assert_equal_i(2, opt.args_len);

	cl_assert_equal_s("one", first);
	cl_assert_equal_s("two", argz[0]);
	cl_assert_equal_s("three", argz[1]);
	cl_assert_equal_s("four", last);
}

void test_adopt__args_then_required_choice(void)
{
	int foo = 0;
	char *last = NULL, **argz = NULL;
	adopt_opt result;
	char *with_arg[] = { "one", "two" };
	char *with_switch[] = { "--foo", "one", "two" };

	adopt_spec specs[] = {
		{ ADOPT_TYPE_ARGS,   "argz", 0, &argz, 0,   0 },
		{ ADOPT_TYPE_SWITCH, "foo",  0, &foo,  'f', ADOPT_USAGE_REQUIRED },
		{ ADOPT_TYPE_ARG,    "last", 0, &last, 0,   ADOPT_USAGE_CHOICE },
		{ 0 },
	};

	cl_assert_equal_i(ADOPT_STATUS_DONE,
		adopt_parse(&result, specs, with_arg, 2, ADOPT_PARSE_DEFAULT));
	cl_assert_equal_i(1, result.args_len);
	cl_assert_equal_s("one", argz[0]);
	cl_assert_equal_s("two", last);

	/* The switch was chosen, so the list takes everything */
	last = NULL;
	cl_assert_equal_i(ADOPT_STATUS_DONE,
		adopt_parse(&result, specs, with_switch, 3, ADOPT_PARSE_DEFAULT));
	cl_assert_equal_i('f', foo);
	cl_assert_equal_i(2, result.args_len);
	cl_assert_equal_s("one", argz[0]);
	cl_assert_equal_s("two", argz[1]);
	cl_assert_equal_p(NULL, last);
}

void test_adopt__required_choice_of_args_or_arg(void)
{
	char *last = NULL, **argz = NULL;
	adopt_opt result;
	char *args[] = { "one", "two" };

	adopt_spec specs[] = {
		{ ADOPT_TYPE_ARGS, "argz", 0, &argz, 0, ADOPT_USAGE_REQUIRED },
		{ ADOPT_TYPE_ARG,  "last", 0, &last, 0, ADOPT_USAGE_CHOICE },
		{ 0 },
	};

	/* These are alternatives, so nothing is left for the argument */
	cl_assert_equal_i(ADOPT_STATUS_DONE,
		adopt_parse(&result, specs, args, 2, ADOPT_PARSE_DEFAULT));
	cl_assert_equal_i(2, result.args_len);
	cl_assert_equal_p(NULL, last);
}

/* Parse with specs: [-v] [<revs>...] [--] <file>, like "blame" */
static adopt_status_t parse_separated(
	char ***revs,
	char **file,
	adopt_opt *result,
	char **args,
	size_t args_len)
{
	static int verbose;

	adopt_spec specs[] = {
		{ ADOPT_TYPE_SWITCH, "verbose", 'v', &verbose, 1 },
		{ ADOPT_TYPE_ARGS, "revs", 0, revs, 0, 0, "revs" },
		{ ADOPT_TYPE_LITERAL },
		{ ADOPT_TYPE_ARG, "file", 0, file, 0, ADOPT_USAGE_REQUIRED, "file" },
		{ 0 },
	};

	*revs = NULL;
	*file = NULL;

	return adopt_parse(result, specs, args, args_len, ADOPT_PARSE_FORCE_GNU);
}

void test_adopt__literal_ends_args(void)
{
	char **revs, *file;
	adopt_opt result;
	char *without[] = { "one", "two", "file" };
	char *with[] = { "one", "two", "--", "file" };
	char *options[] = { "one", "-v", "--", "-v" };
	char *only_file[] = { "--", "file" };
	char *twice[] = { "one", "--", "--" };

	cl_assert_equal_i(ADOPT_STATUS_DONE,
		parse_separated(&revs, &file, &result, without, 3));
	cl_assert_equal_i(2, result.args_len);
	cl_assert_equal_s("file", file);

	cl_assert_equal_i(ADOPT_STATUS_DONE,
		parse_separated(&revs, &file, &result, with, 4));
	cl_assert_equal_i(2, result.args_len);
	cl_assert_equal_s("one", revs[0]);
	cl_assert_equal_s("two", revs[1]);
	cl_assert_equal_s("file", file);

	cl_assert_equal_i(ADOPT_STATUS_DONE,
		parse_separated(&revs, &file, &result, options, 4));
	cl_assert_equal_i(1, result.args_len);
	cl_assert_equal_s("one", revs[0]);
	cl_assert_equal_s("-v", file);

	cl_assert_equal_i(ADOPT_STATUS_DONE,
		parse_separated(&revs, &file, &result, only_file, 2));
	cl_assert_equal_i(0, result.args_len);
	cl_assert_equal_p(NULL, revs);
	cl_assert_equal_s("file", file);

	/* Only the first "--" is the separator */
	cl_assert_equal_i(ADOPT_STATUS_DONE,
		parse_separated(&revs, &file, &result, twice, 3));
	cl_assert_equal_i(1, result.args_len);
	cl_assert_equal_s("--", file);
}

void test_adopt__literal_ends_args_wrong_count(void)
{
	char **revs, *file;
	adopt_opt result;
	char *too_few[] = { "one", "two", "--" };
	char *too_many[] = { "one", "--", "file", "extra" };
	char *too_many_only[] = { "--", "file", "extra" };

	/* The last of the list is not taken as the argument */
	cl_assert_equal_i(ADOPT_STATUS_MISSING_ARGUMENT,
		parse_separated(&revs, &file, &result, too_few, 3));
	cl_assert_equal_p(NULL, file);

	cl_assert_equal_i(ADOPT_STATUS_UNKNOWN_OPTION,
		parse_separated(&revs, &file, &result, too_many, 4));
	cl_assert_equal_s("extra", result.arg);

	cl_assert_equal_i(ADOPT_STATUS_UNKNOWN_OPTION,
		parse_separated(&revs, &file, &result, too_many_only, 3));
	cl_assert_equal_s("extra", result.arg);
}

void test_adopt__literal_between_required_args(void)
{
	char **argz = NULL, *first = NULL, *last = NULL;
	adopt_opt result;
	char *args[] = { "one", "two", "--", "three" };

	adopt_spec specs[] = {
		{ ADOPT_TYPE_ARGS, "argz",  0, &argz,  0, 0 },
		{ ADOPT_TYPE_ARG,  "first", 0, &first, 0, ADOPT_USAGE_REQUIRED },
		{ ADOPT_TYPE_LITERAL },
		{ ADOPT_TYPE_ARG,  "last",  0, &last,  0, ADOPT_USAGE_REQUIRED },
		{ 0 },
	};

	cl_assert_equal_i(ADOPT_STATUS_DONE,
		adopt_parse(&result, specs, args, 4, ADOPT_PARSE_DEFAULT));
	cl_assert_equal_i(1, result.args_len);
	cl_assert_equal_s("one", argz[0]);
	cl_assert_equal_s("two", first);
	cl_assert_equal_s("three", last);
}

void test_adopt__number(void)
{
	int foo = 0;
	char *count = NULL;

	adopt_spec specs[] = {
		{ ADOPT_TYPE_SWITCH, "foo",   'f', &foo,   'f' },
		{ ADOPT_TYPE_VALUE,  "count", 'n', &count, 0   },
		{ ADOPT_TYPE_NUMBER, NULL,    0,   &count, 0   },
		{ 0 }
	};

	char *args1[] = { "-5" };
	char *args2[] = { "-f", "-120", "--foo" };
	char *args3[] = { "-n", "3", "-05" };
	char *args4[] = { "-5", "-n3" };
	char *args5[] = { "-n", "-5" };
	adopt_expected expected1[] = { { &specs[2], "5" } };
	adopt_expected expected2[] = { { &specs[0], NULL }, { &specs[2], "120" }, { &specs[0], NULL } };
	adopt_expected expected3[] = { { &specs[1], "3" }, { &specs[2], "05" } };
	adopt_expected expected4[] = { { &specs[2], "5" }, { &specs[1], "3" } };
	adopt_expected expected5[] = { { &specs[1], "-5" } };

	test_parse(specs, args1, 1, expected1, 1);
	cl_assert_equal_s("5", count);

	test_parse(specs, args2, 3, expected2, 3);
	cl_assert_equal_s("120", count);

	/* The last one given is kept, when they set the same value */
	test_parse(specs, args3, 3, expected3, 2);
	cl_assert_equal_s("05", count);

	test_parse(specs, args4, 2, expected4, 2);
	cl_assert_equal_s("3", count);

	/* A value can still look like a number option */
	test_parse(specs, args5, 2, expected5, 1);
	cl_assert_equal_s("-5", count);
}

static void test_unknown_option(const adopt_spec specs[], char *arg)
{
	adopt_opt result;

	cl_assert_equal_i(ADOPT_STATUS_UNKNOWN_OPTION,
		adopt_parse(&result, specs, &arg, 1, ADOPT_PARSE_DEFAULT));
	cl_assert_equal_s(arg, result.arg);
}

void test_adopt__number_is_entire_argument(void)
{
	int foo = 0;
	char *count = NULL;

	adopt_spec specs[] = {
		{ ADOPT_TYPE_SWITCH, "foo", 'f', &foo,   'f' },
		{ ADOPT_TYPE_NUMBER, NULL,  0,   &count, 0   },
		{ 0 }
	};
	adopt_spec without_number[] = {
		{ ADOPT_TYPE_SWITCH, "foo", 'f', &foo,   'f' },
		{ 0 }
	};

	test_unknown_option(specs, "-5f");
	test_unknown_option(specs, "-f5");
	test_unknown_option(specs, "-5.0");
	test_unknown_option(specs, "-+5");
	test_unknown_option(specs, "--5");
	cl_assert_equal_p(NULL, count);

	test_unknown_option(without_number, "-5");
}

void test_adopt__number_gnustyle(void)
{
	char *count = NULL, **argz = NULL;
	char *args[] = { "one", "-5", "two", "--", "-6" };
	adopt_opt result;

	adopt_spec specs[] = {
		{ ADOPT_TYPE_NUMBER,  NULL,   0, &count, 0 },
		{ ADOPT_TYPE_LITERAL },
		{ ADOPT_TYPE_ARGS,    "argz", 0, &argz,  0 },
		{ 0 }
	};

	/* The number doesn't take the argument that follows it */
	cl_assert_equal_i(ADOPT_STATUS_DONE,
		adopt_parse(&result, specs, args, 3, ADOPT_PARSE_FORCE_GNU));
	cl_assert_equal_s("5", count);
	cl_assert_equal_i(2, result.args_len);
	cl_assert_equal_s("one", argz[0]);
	cl_assert_equal_s("two", argz[1]);

	/* After a "--", it's an argument */
	count = NULL;
	cl_assert_equal_i(ADOPT_STATUS_DONE,
		adopt_parse(&result, specs, &args[3], 2, ADOPT_PARSE_FORCE_GNU));
	cl_assert_equal_p(NULL, count);
	cl_assert_equal_i(1, result.args_len);
	cl_assert_equal_s("-6", argz[0]);
}

void test_adopt__number_usage(void)
{
	char *count = NULL;

	adopt_spec specs[] = {
		{ ADOPT_TYPE_VALUE,  "count", 'n', &count, 0, 0, "n" },
		{ ADOPT_TYPE_NUMBER, NULL,    0,   &count, 0, ADOPT_USAGE_CHOICE, "n" },
		{ 0 }
	};

	test_usage(specs, "usage: cmd [-n <n>|-<n>]\n");
}
