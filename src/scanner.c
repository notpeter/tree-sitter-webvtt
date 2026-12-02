#include "tree_sitter/parser.h"
#include <string.h>

enum TokenType { NEWLINE, SEPARATOR, TEXT, CUE_IDENTIFIER };

void *tree_sitter_webvtt_external_scanner_create(void) { return NULL; }
void tree_sitter_webvtt_external_scanner_destroy(void *payload) { (void)payload; }
unsigned tree_sitter_webvtt_external_scanner_serialize(void *payload, char *buffer) {
  (void)payload;
  (void)buffer;
  return 0;
}
void tree_sitter_webvtt_external_scanner_deserialize(void *payload,
                                                   const char *buffer,
                                                   unsigned length) {
  (void)payload;
  (void)buffer;
  (void)length;
}

bool tree_sitter_webvtt_external_scanner_scan(void *payload, TSLexer *lexer,
                                            const bool *valid_symbols) {
  (void)payload;
  if (valid_symbols[NEWLINE] && valid_symbols[SEPARATOR] &&
      valid_symbols[TEXT] && valid_symbols[CUE_IDENTIFIER]) return false;

  if (valid_symbols[CUE_IDENTIFIER] && lexer->lookahead != '\r' &&
      lexer->lookahead != '\n') {
    char prefix[7] = {0};
    unsigned length = 0;
    unsigned hyphens = 0;
    bool style_suffix = true;
    bool region_suffix = true;
    while (!lexer->eof(lexer) && lexer->lookahead != '\r' && lexer->lookahead != '\n') {
      int32_t c = lexer->lookahead;
      if (c == '>' && hyphens >= 2) return false;
      hyphens = c == '-' ? hyphens + 1 : 0;
      if (length < sizeof(prefix)) prefix[length] = c < 128 ? (char)c : '?';
      if (c != ' ' && c != '\t') {
        if (length >= 5) style_suffix = false;
        if (length >= 6) region_suffix = false;
      }
      length++;
      lexer->advance(lexer, false);
    }
    if (length == 0) return false;
    // Block keywords are reserved only at their specified boundaries.
    if (length >= 4 && memcmp(prefix, "NOTE", 4) == 0 &&
        (length == 4 || prefix[4] == ' ' || prefix[4] == '\t')) return false;
    if (length >= 5 && memcmp(prefix, "STYLE", 5) == 0 && style_suffix) return false;
    if (length >= 6 && memcmp(prefix, "REGION", 6) == 0 && region_suffix) return false;
    lexer->mark_end(lexer);
    lexer->result_symbol = CUE_IDENTIFIER;
    return true;
  }

  if (valid_symbols[TEXT] && lexer->lookahead != '\r' && lexer->lookahead != '\n') {
    bool content = false;
    while (!lexer->eof(lexer) && lexer->lookahead != '\r' &&
           lexer->lookahead != '\n' && lexer->lookahead != '<' &&
           lexer->lookahead != '&') {
      if (lexer->lookahead == '-') {
        unsigned hyphens = 0;
        while (lexer->lookahead == '-') {
          lexer->advance(lexer, false);
          hyphens++;
        }
        // Leave reserved arrows to Tree-sitter's error recovery.
        if (hyphens >= 2 && lexer->lookahead == '>') {
          lexer->result_symbol = TEXT;
          return content;
        }
      } else {
        lexer->advance(lexer, false);
      }
      content = true;
      lexer->mark_end(lexer);
    }
    lexer->result_symbol = TEXT;
    return content;
  }

  if (!valid_symbols[NEWLINE] && !valid_symbols[SEPARATOR]) return false;

  unsigned count = 0;
  while (lexer->lookahead == '\r' || lexer->lookahead == '\n') {
    bool cr = lexer->lookahead == '\r';
    lexer->advance(lexer, false);
    if (cr && lexer->lookahead == '\n') lexer->advance(lexer, false);
    count++;
  }
  if (count == 0) return false;

  enum TokenType token = count > 1 || lexer->eof(lexer) ? SEPARATOR : NEWLINE;
  if (!valid_symbols[token]) return false;
  lexer->result_symbol = token;
  lexer->mark_end(lexer);
  return true;
}
