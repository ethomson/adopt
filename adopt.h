/*
 * Copyright (c), Edward Thomson <ethomson@edwardthomson.com>
 * All rights reserved.
 *
 * This file is part of adopt, distributed under the MIT license.
 * For full terms and conditions, see the included LICENSE file.
 */

#ifndef ADOPT_H
#define ADOPT_H

#include <stdio.h>
#include <stdint.h>

/**
 * The type of argument to be parsed.
 */
typedef enum {
	ADOPT_TYPE_NONE = 0,

	/**
	 * An option that, when specified, sets a given value to true.
	 * This is useful for options like "--debug".  A negation
	 * option (beginning with "no-") is implicitly specified; for
	 * example "--no-debug".  The `value` pointer in the returned
	 * option will be set to `1` when this is specified, and set to
	 * `0` when the negation "no-" option is specified.
	 */
	ADOPT_TYPE_BOOL,

	/**
	 * An option that, when specified, sets the given `value` pointer
	 * to the specified `switch_value`.  This is useful for booleans
	 * where you do not want the implicit negation that comes with an
	 * `ADOPT_TYPE_BOOL`, or for switches that multiplex a value, like
	 * setting a mode.  For example, `--read` may set the `value` to
	 * `MODE_READ` and `--write` may set the `value` to `MODE_WRITE`.
	 */
	ADOPT_TYPE_SWITCH,

	/**
	 * An option that, when specified, increments the given
	 * `value` by the given `switch_value`.  This can be specified
	 * multiple times to continue to increment the `value`.
	 * (For example, "-vvv" to set verbosity to 3.)
	 */
	ADOPT_TYPE_ACCUMULATOR,

	/**
	 * An option that takes a value, for example `-n value`,
	 * `-nvalue`, `--name value` or `--name=value`.
	 */
	ADOPT_TYPE_VALUE,

	/**
	 * A number given as an option itself, like the "-5" in "head -5".
	 * The `value` pointer will be set to the digits, without the dash.
	 * This is often a shorthand for an `ADOPT_TYPE_VALUE`: both can
	 * have the same `value` pointer, so that "-5" is the same as "-n 5".
	 *
	 * The whole argument must be the number; it cannot be combined with
	 * other short options.  The `name` and `alias` are not used.
	 */
	ADOPT_TYPE_NUMBER,

	/**
	 * A bare "--" that indicates that arguments following this are
	 * literal.  This allows callers to specify things that might
	 * otherwise look like options, for example to operate on a file
	 * named "-rf" then you can invoke "program -- -rf" to treat
	 * "-rf" as an argument not an option.
	 */
	ADOPT_TYPE_LITERAL,

	/**
	 * A single argument, not an option.  When options are exhausted,
	 * arguments will be matches in the order that they're specified
	 * in the spec list.  For example, if two `ADOPT_TYPE_ARGS` are
	 * specified, `input_file` and `output_file`, then the first bare
	 * argument on the command line will be `input_file` and the
	 * second will be `output_file`.
	 */
	ADOPT_TYPE_ARG,

	/**
	 * A collection of arguments.  This is useful when you want to take
	 * a list of arguments, for example, multiple paths.  When specified,
	 * the value will be set to the first argument in the list.
	 *
	 * This takes all the remaining arguments, except that it leaves
	 * one for each required `ADOPT_TYPE_ARG` that follows it in the
	 * spec list.  For example, if `paths` is followed by a required
	 * `destination`, then for "one two three", `paths` will be "one"
	 * and "two" and `destination` will be "three".  The required
	 * arguments are filled first: if there are only enough for them,
	 * the list is not given and its value is not set.
	 *
	 * An `ADOPT_TYPE_ARG` that follows this must be required (or be
	 * in a required choice); one that is optional is never set.
	 *
	 * If there is an `ADOPT_TYPE_LITERAL` between this and a required
	 * `ADOPT_TYPE_ARG`, then a "--" on the command line ends the list,
	 * and is not in it: everything before the "--" is the list, and
	 * everything after it is for the arguments that follow.  When the
	 * "--" is not given, the list is as described above.
	 */
	ADOPT_TYPE_ARGS,
} adopt_type_t;

/**
 * Additional information about an option, including parsing
 * restrictions and usage information to be displayed to the end-user.
 */
typedef enum {
	/** Defaults for the argument. */
	ADOPT_USAGE_DEFAULT  = 0,

	/**
	 * This argument is required.  A required argument, or a required
	 * argument and the choices that follow it, is a required group;
	 * the specs given to `adopt_parse` can have up to 64 of them, or
	 * it fails with `ADOPT_STATUS_TOO_MANY_REQUIRED`.
	 */
	ADOPT_USAGE_REQUIRED = (1u << 0),

	/**
	 * This is a multiple choice argument, combined with the previous
	 * argument.  For example, when the previous argument is `-f` and
	 * this optional is applied to an argument of type `-b` then one
	 * of `-f` or `-b` may be specified.
	 */
	ADOPT_USAGE_CHOICE = (1u << 1),

	/**
	 * This argument short-circuits the remainder of parsing.
	 * Useful for arguments like `--help`.
	 */
	ADOPT_USAGE_STOP_PARSING = (1u << 2),

	/**
	 * The argument's value is optional.  When it is given, it must be
	 * attached to the option: "-n" or "-nfoo", "--name" or "--name=foo".
	 * A following argument is never taken as its value, so "-n foo" is
	 * the option "-n" without a value and then the argument "foo".
	 */
	ADOPT_USAGE_VALUE_OPTIONAL = (1u << 3),

	/** This argument should not be displayed in usage. */
	ADOPT_USAGE_HIDDEN = (1u << 4),

	/** In usage, show the long format instead of the abbreviated format. */
	ADOPT_USAGE_SHOW_LONG = (1u << 5),

	/**
	 * This value argument may be given more than once, and every value
	 * is kept, in the order given: the spec's `value` is an array of
	 * `ADOPT_REPEATABLE_SIZE` `char *`s, which the caller initializes
	 * to `NULL`.  The values given are set in it and it is kept `NULL`
	 * terminated, so it holds up to `ADOPT_REPEATABLE_SIZE - 1`
	 * values.  An optional value that is not given is kept as an empty
	 * string, so that each time the option is given is in the array.
	 */
	ADOPT_USAGE_REPEATABLE = (1u << 6),

	/**
	 * The argument's value may be empty: "--name=" is the option
	 * "--name" with an empty string as its value.  The value is still
	 * required, unlike `ADOPT_USAGE_VALUE_OPTIONAL`, so "--name" alone
	 * is missing its value.  Without this, "--name=" is, too.
	 */
	ADOPT_USAGE_VALUE_EMPTY = (1u << 7),
} adopt_usage_t;

/**
 * The size of the array that keeps the values of an option with
 * `ADOPT_USAGE_REPEATABLE`, including its `NULL` terminator.
 */
#define ADOPT_REPEATABLE_SIZE 64

typedef enum {
	/** Default parsing behavior. */
	ADOPT_PARSE_DEFAULT  = 0,

	/**
	 * Parse with GNU `getopt_long` style behavior, where options can
	 * be intermixed with arguments at any position (for example,
	 * "file1 --help file2".)  Like `getopt_long`, this can mutate the
	 * arguments given.
	 */
	ADOPT_PARSE_GNU = (1u << 0),

	/**
	 * Force GNU `getopt_long` style behavior; the `POSIXLY_CORRECT`
	 * environment variable is ignored.
	 */
	ADOPT_PARSE_FORCE_GNU = (1u << 1),
} adopt_flag_t;

/** Specification for an available option. */
typedef struct adopt_spec {
	/** Type of option expected. */
	adopt_type_t type;

	/** Name of the long option. */
	const char *name;

	/** The alias is the short (one-character) option alias. */
	const char alias;

	/**
	 * If this spec is of type `ADOPT_TYPE_BOOL`, this is a pointer
	 * to an `int` that will be set to `1` if the option is specified.
	 *
	 * If this spec is of type `ADOPT_TYPE_SWITCH`, this is a pointer
	 * to an `int` that will be set to the opt's `switch_value` (below)
	 * when this option is specified.
	 *
	 * If this spec is of type `ADOPT_TYPE_ACCUMULATOR`, this is a
	 * pointer to an `int` that will be incremented by the opt's
	 * `switch_value` (below).  If no `switch_value` is provided then
	 * the value will be incremented by 1.
	 *
	 * If this spec is of type `ADOPT_TYPE_VALUE`,
	 * `ADOPT_TYPE_NUMBER`, or `ADOPT_TYPE_ARG`, this is
	 * a pointer to a `char *` that will be set to the value
	 * specified on the command line.  If the spec has the usage
	 * `ADOPT_USAGE_REPEATABLE`, this is instead an array of
	 * `ADOPT_REPEATABLE_SIZE` `char *`s that every value is set in.
	 *
	 * If this spec is of type `ADOPT_TYPE_ARGS`, this is a pointer
	 * to a `char **` that will be set to the first of the values in
	 * the list.  The list is not `NULL` terminated: the number of
	 * values is the `args_len` of the `adopt_opt`, and values for any
	 * required arguments that follow the list are after it.
	 */
	void *value;

	/**
	 * If this spec is of type `ADOPT_TYPE_SWITCH`, this is the value
	 * to set in the option's `value` pointer when it is specified.  If
	 * this spec is of type `ADOPT_TYPE_ACCUMULATOR`, this is the value
	 * to increment in the option's `value` pointer when it is
	 * specified.  This is ignored for other opt types.
	 */
	int switch_value;

	/**
	 * Optional usage flags that change parsing behavior and how
	 * usage information is shown to the end-user.
	 */
	uint32_t usage;

	/**
	 * The name of the value, provided when creating usage information.
	 * This is required only for the functions that display usage
	 * information and only when a spec is of type `ADOPT_TYPE_VALUE`,
	 * `ADOPT_TYPE_NUMBER`, `ADOPT_TYPE_ARG` or `ADOPT_TYPE_ARGS`.
	 */
	const char *value_name;

	/**
	 * Optional short description of the option to display to the
	 * end-user.  This is only used when creating usage information.
	 */
	const char *help;
} adopt_spec;

/** Return value for `adopt_parser_next`. */
typedef enum {
	/** Parsing is complete; there are no more arguments. */
	ADOPT_STATUS_DONE = 0,

	/**
	 * This argument was parsed correctly; the `opt` structure is
	 * populated and the value pointer has been set.
	 */
	ADOPT_STATUS_OK = 1,

	/**
	 * The argument could not be parsed correctly, it does not match
	 * any of the specifications provided.
	 */
	ADOPT_STATUS_UNKNOWN_OPTION = 2,

	/**
	 * The argument matched a spec of type `ADOPT_VALUE`, but no value
	 * was provided.
	 */
	ADOPT_STATUS_MISSING_VALUE = 3,

	/** A required argument was not provided. */
	ADOPT_STATUS_MISSING_ARGUMENT = 4,

	/**
	 * A repeatable argument was given more times than its array can
	 * hold (`ADOPT_REPEATABLE_SIZE - 1`).
	 */
	ADOPT_STATUS_TOO_MANY_VALUES = 5,

	/**
	 * The specs have more than 64 required arguments, or choices of
	 * required arguments, which is more than can be validated.
	 */
	ADOPT_STATUS_TOO_MANY_REQUIRED = 6,
} adopt_status_t;

/** An option provided on the command-line. */
typedef struct adopt_opt {
	/** The status of parsing the most recent argument. */
	adopt_status_t status;

	/**
	 * The specification that was provided on the command-line, or
	 * `NULL` if the argument did not match an `adopt_spec`.
	 */
	const adopt_spec *spec;

	/**
	 * The argument as it was specified on the command-line, including
	 * dashes, eg, `-f` or `--foo`.
	 */
	char *arg;

	/**
	 * If the spec is of type `ADOPT_TYPE_VALUE` or `ADOPT_TYPE_NUMBER`,
	 * this is the value provided to the argument.
	 */
	char *value;

	/**
	 * If the argument is of type `ADOPT_ARGS`, this is the number of
	 * arguments in the list.  This value is persisted even when parsing
	 * is complete and `status` == `ADOPT_STATUS_DONE`.
	 */
	size_t args_len;
} adopt_opt;

/* The internal parser state.  Callers should not modify this structure. */
typedef struct adopt_parser {
	const adopt_spec *specs;
	char **args;
	size_t args_len;
	unsigned int flags;

	/* Parser state */
	size_t idx;
	size_t arg_idx;
	size_t in_args;
	size_t in_short;
	const adopt_spec *args_spec;
	const adopt_spec *separator;
	uint64_t given;
	unsigned int needs_sort : 1,
	             in_literal : 1;
} adopt_parser;

/**
 * Parses all the command-line arguments and updates all the options using
 * the pointers provided.  Parsing stops on any invalid argument and
 * information about the failure will be provided in the opt argument.
 *
 * This is the simplest way to parse options; it handles the initialization
 * (`parser_init`) and looping (`parser_next`).
 *
 * @param opt The The `adopt_opt` information that failed parsing
 * @param specs A NULL-terminated array of `adopt_spec`s that can be parsed
 * @param args The arguments that will be parsed
 * @param args_len The length of arguments to be parsed
 * @param flags The `adopt_flag_t flags for parsing
 */
adopt_status_t adopt_parse(
    adopt_opt *opt,
    const adopt_spec specs[],
    char **args,
    size_t args_len,
    unsigned int flags);

/**
 * Quickly executes the given callback for each argument.
 *
 * @param specs A NULL-terminated array of `adopt_spec`s that can be parsed
 * @param args The arguments that will be parsed
 * @param args_len The length of arguments to be parsed
 * @param flags The `adopt_flag_t flags for parsing
 * @param callback The callback to invoke for each specified option
 * @param callback_data Data to be provided to the callback
 */
int adopt_foreach(
	const adopt_spec specs[],
	char **args,
	size_t args_len,
	unsigned int flags,
	int (*callback)(adopt_opt *, void *),
	void *callback_data);

/**
 * Initializes a parser that parses the given arguments according to the
 * given specifications.
 *
 * @param parser The `adopt_parser` that will be initialized
 * @param specs A NULL-terminated array of `adopt_spec`s that can be parsed
 * @param args The arguments that will be parsed
 * @param args_len The length of arguments to be parsed
 * @param flags The `adopt_flag_t flags for parsing
 */
void adopt_parser_init(
	adopt_parser *parser,
	const adopt_spec specs[],
	char **args,
	size_t args_len,
	unsigned int flags);

/**
 * Parses the next command-line argument and places the information about
 * the argument into the given `opt` data.
 *
 * @param opt The `adopt_opt` information parsed from the argument
 * @param parser An `adopt_parser` that has been initialized with
 *        `adopt_parser_init`
 * @return true if the caller should continue iterating, or 0 if there are
 *         no arguments left to process.
 */
adopt_status_t adopt_parser_next(
	adopt_opt *opt,
	adopt_parser *parser);

/**
 * Prints the status after parsing the most recent argument.  This is
 * useful for printing an error message when an unknown argument was
 * specified, or when an argument was specified without a value.
 *
 * @param file The file to print information to
 * @param command The name of the command to use when printing (optional)
 * @param opt The option that failed to parse
 * @return 0 on success, -1 on failure
 */
int adopt_status_fprint(
	FILE *file,
	const char *command,
	const adopt_opt *opt);

/**
 * Prints usage information to the given file handle.
 *
 * @param file The file to print information to
 * @param command The name of the command to use when printing
 * @param specs The specifications allowed by the command
 * @return 0 on success, -1 on failure
 */
int adopt_usage_fprint(
	FILE *file,
	const char *command,
	const adopt_spec specs[]);

#endif /* ADOPT_H */
