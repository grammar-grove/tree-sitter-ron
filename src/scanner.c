#include "tree_sitter/parser.h"

#include <wctype.h>

enum TokenType {
    STRING_CONTENT,
    RAW_STRING,
    FLOAT,
    BLOCK_COMMENT,
};

void *tree_sitter_ron_external_scanner_create() { return NULL; }

void tree_sitter_ron_external_scanner_destroy(void *payload) {}

unsigned tree_sitter_ron_external_scanner_serialize(void *payload, char *buffer) { return 0; }

void tree_sitter_ron_external_scanner_deserialize(void *payload, const char *buffer, unsigned length) {}

static void advance(TSLexer *lexer) { lexer->advance(lexer, false); }

static bool is_num_char(int32_t c) { return c == '_' || iswdigit(c); }

bool tree_sitter_ron_external_scanner_scan(void *payload, TSLexer *lexer, const bool *valid_symbols) {
    if (valid_symbols[STRING_CONTENT] && !valid_symbols[FLOAT]) {
        bool has_content = false;
        for (;;) {
            if (lexer->lookahead == '\"' || lexer->lookahead == '\\') {
                break;
            }
            if (lexer->eof(lexer)) {
                return false;
            }
            has_content = true;
            advance(lexer);
        }
        lexer->result_symbol = STRING_CONTENT;
        return has_content;
    }

    while (iswspace(lexer->lookahead)) {
        lexer->advance(lexer, true);
    }

    if (valid_symbols[RAW_STRING] && (lexer->lookahead == 'r' || lexer->lookahead == 'b')) {
        lexer->result_symbol = RAW_STRING;
        if (lexer->lookahead == 'b') {
            advance(lexer);
        }
        if (lexer->lookahead != 'r') {
            return false;
        }
        advance(lexer);

        unsigned opening_hash_count = 0;
        while (lexer->lookahead == '#') {
            advance(lexer);
            opening_hash_count++;
        }

        if (lexer->lookahead != '"') {
            return false;
        }
        advance(lexer);

        for (;;) {
            if (lexer->lookahead == 0) {
                return false;
            }
            if (lexer->lookahead == '"') {
                advance(lexer);
                unsigned hash_count = 0;
                while (lexer->lookahead == '#' && hash_count < opening_hash_count) {
                    advance(lexer);
                    hash_count++;
                }
                if (hash_count == opening_hash_count) {
                    return true;
                }
            } else {
                advance(lexer);
            }
        }
    }

    if (valid_symbols[FLOAT] && (iswdigit(lexer->lookahead) || lexer->lookahead == '.')) {
        lexer->result_symbol = FLOAT;

        // A float may start with its dot, as in `.5`, but the dot needs a digit after it.
        bool leading_dot = lexer->lookahead == '.';
        advance(lexer);
        if (leading_dot && !iswdigit(lexer->lookahead)) {
            return false;
        }
        while (is_num_char(lexer->lookahead)) {
            advance(lexer);
        }

        bool has_fraction = leading_dot, has_exponent = false;

        if (!leading_dot && lexer->lookahead == '.') {
            has_fraction = true;
            advance(lexer);
            if (iswalpha(lexer->lookahead) && lexer->lookahead != 'e' && lexer->lookahead != 'E') {
                // `1.x` is not a float; `1.e5` is one.
                return false;
            }

            if (lexer->lookahead == '.') {
                return false;
            }
            while (is_num_char(lexer->lookahead)) {
                advance(lexer);
            }
        }

        lexer->mark_end(lexer);

        if (lexer->lookahead == 'e' || lexer->lookahead == 'E') {
            advance(lexer);
            if (lexer->lookahead == '+' || lexer->lookahead == '-') {
                advance(lexer);
            }
            if (!iswdigit(lexer->lookahead)) {
                // Not an exponent: the token ends before the `e`, if what precedes it is a float.
                return has_fraction;
            }
            has_exponent = true;
            advance(lexer);
            while (is_num_char(lexer->lookahead)) {
                advance(lexer);
            }

            lexer->mark_end(lexer);
        }

        // Without a dot or an exponent only the `f32` and `f64` suffixes make a float.
        if (!has_exponent && !has_fraction && lexer->lookahead != 'f') {
            return false;
        }

        if (lexer->lookahead != 'f') {
            return true;
        }
        advance(lexer);
        if (!iswdigit(lexer->lookahead)) {
            return true;
        }

        while (iswdigit(lexer->lookahead)) {
            advance(lexer);
        }

        lexer->mark_end(lexer);
        return true;
    }

    if (lexer->lookahead == '/') {
        advance(lexer);
        if (lexer->lookahead != '*') {
            return false;
        }
        advance(lexer);

        bool after_star = false;
        unsigned nesting_depth = 1;
        for (;;) {
            switch (lexer->lookahead) {
                case '\0':
                    return false;
                case '*':
                    advance(lexer);
                    after_star = true;
                    break;
                case '/':
                    if (after_star) {
                        advance(lexer);
                        after_star = false;
                        nesting_depth--;
                        if (nesting_depth == 0) {
                            lexer->result_symbol = BLOCK_COMMENT;
                            return true;
                        }
                    } else {
                        advance(lexer);
                        after_star = false;
                        if (lexer->lookahead == '*') {
                            nesting_depth++;
                            advance(lexer);
                        }
                    }
                    break;
                default:
                    advance(lexer);
                    after_star = false;
                    break;
            }
        }
    }

    return false;
}
