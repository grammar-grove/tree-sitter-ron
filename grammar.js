/**
 * @file RON grammar for tree-sitter
 * @author Marius Cobzarenco <marius@reinfer.io>
 * @author Amaan Qureshi <amaanq12@gmail.com>
 * @license MIT
 * @see {@link https://github.com/ron-rs/ron/blob/master/docs/grammar.md|specification}
 */

/* eslint-disable arrow-parens */
/* eslint-disable camelcase */
/* eslint-disable-next-line spaced-comment */
/// <reference types="tree-sitter-cli/dsl" />
// @ts-check

module.exports = grammar({
  name: "ron",

  // RON also skips the left-to-right and right-to-left marks.
  extras: ($) => [/[\s\u200E\u200F]/, $.line_comment, $.block_comment],

  externals: ($) => [$._string_content, $.raw_string, $._float, $.block_comment],

  rules: {
    source_file: ($) => seq(repeat($.extension_attribute), $._value),

    extension_attribute: ($) => seq("#", "!", "[", "enable", "(", sepBy1(",", $.identifier), optional(","), ")", "]"),

    _value: ($) =>
      choice(
        $.array,
        $.map,
        $.struct,
        $.tuple,

        $._literal,

        $.enum_variant,

        $.range,
      ),

    // `a..b`, `a..=b`, `a..`, `..b`, `..=b` and `..`.
    range: ($) =>
      choice(
        seq(field("start", $._number), "..=", field("end", $._number)),
        seq(field("start", $._number), "..", optional(field("end", $._number))),
        seq("..=", field("end", $._number)),
        seq("..", optional(field("end", $._number))),
      ),

    _number: ($) => choice($.integer, $.float, $.negative, $.positive),

    enum_variant: ($) => $.identifier,

    array: ($) => seq("[", commaList($._value), "]"),

    map: ($) => seq("{", commaList($.map_entry), "}"),

    struct: ($) => choice($.unit_struct, $._tuple_struct, $._named_struct),

    unit_struct: (_) => choice("()"),

    struct_name: ($) => $.identifier,

    _tuple_struct: ($) => seq($.struct_name, $.tuple),

    _named_struct: ($) => seq(optional($.struct_name), field("body", $._struct_body)),

    _struct_body: ($) => seq("(", commaList($.struct_entry), ")"),

    tuple: ($) => seq("(", sepBy1(",", $._value), optional(","), ")"),

    map_entry: ($) => seq($._value, ":", $._value),

    // `inf`, `NaN`, `true` and `false` are values but ordinary names as fields.
    struct_entry: ($) =>
      seq(choice($.identifier, alias(choice("inf", "NaN", "true", "false"), $.identifier)), ":", $._value),

    _literal: ($) => choice($.string, $.char, $.boolean, $.integer, $.float, $.negative, $.positive),

    integer: (_) =>
      token(seq(choice(/[0-9][0-9_]*/, /0x[0-9a-fA-F_]+/, /0b[01_]+/, /0o[0-7_]+/), optional(/[iu](8|16|32|64|128)/))),

    float: ($) => choice($._float, "inf", "NaN"),

    negative: ($) => seq("-", choice($.integer, $.float)),

    positive: ($) => seq("+", choice($.integer, $.float)),

    string: ($) =>
      choice(
        $.raw_string,
        seq(
          alias(/b?"/, '"'),
          repeat(choice($._escape_sequence, alias($._line_continuation, $.escape_sequence), $._string_content)),
          token.immediate('"'),
        ),
      ),

    char: ($) =>
      // The `b` of a byte is part of the quote, so that `b` alone stays a name.
      seq(alias(/b?'/, "'"), choice($._escape_sequence, token.immediate(/[^\\']/)), "'"),

    _escape_sequence: ($) => $.escape_sequence,
    // A backslash at the end of a line continues the string, in strings only.
    _line_continuation: (_) => token.immediate(/\\\r?\n/),
    // The escapes RON itself reads; anything else is an error there.
    escape_sequence: (_) => token.immediate(/\\(["'\\nrt0]|x[0-9a-fA-F]{2}|u\{[0-9a-fA-F]{1,6}\})/),

    boolean: (_) => choice("true", "false"),

    // A raw identifier may also hold `.`, `+` and `-`.
    identifier: (_) => choice(/[_\p{XID_Start}][_\p{XID_Continue}]*/, /r#[_\p{XID_Continue}.+-]+/),

    comment: ($) => choice($.line_comment, $.block_comment),

    line_comment: (_) => token(seq("//", /.*/)),
  },
});

/**
 * Creates a rule to match one or more of the rules separated by the separator.
 *
 * @param {string|RegExp} sep - The separator to use.
 * @param {Rule|RegExp} rule
 *
 * @return {SeqRule}
 *
 */
function sepBy1(sep, rule) {
  return seq(rule, repeat(seq(sep, rule)));
}

/**
 * A comma-separated list, possibly empty, with an optional trailing comma after its last item.
 *
 * @param {Rule} rule
 *
 * @return {ChoiceRule}
 */
function commaList(rule) {
  return optional(seq(sepBy1(",", rule), optional(",")));
}
