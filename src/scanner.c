#include "tree_sitter/parser.h"
#include <string.h>

enum TokenType { NEWLINE, SEPARATOR, TEXT, CUE_IDENTIFIER, TAG_START };

static void advance(TSLexer *lexer) { lexer->advance(lexer, false); }
static bool digit(int32_t c) { return c >= '0' && c <= '9'; }

static bool timestamp(TSLexer *lexer) {
  unsigned lengths[3] = {0};
  unsigned first_digits[3] = {0};
  unsigned count = 0;
  do {
    if (count == 3 || !digit(lexer->lookahead)) return false;
    first_digits[count] = lexer->lookahead - '0';
    do {
      lengths[count]++;
      advance(lexer);
    } while (digit(lexer->lookahead));
    count++;
    if (lexer->lookahead != ':') break;
    advance(lexer);
  } while (true);
  if (count < 2 || lengths[0] < 2) return false;
  for (unsigned i = count == 3 ? 1 : 0; i < count; i++) {
    if (lengths[i] != 2 || first_digits[i] > 5) return false;
  }
  if (lexer->lookahead != '.') return false;
  advance(lexer);
  for (unsigned i = 0; i < 3; i++) {
    if (!digit(lexer->lookahead)) return false;
    advance(lexer);
  }
  return lexer->lookahead == '>';
}

static bool tag(TSLexer *lexer) {
  if (digit(lexer->lookahead)) return timestamp(lexer);
  bool closing = lexer->lookahead == '/';
  if (closing) advance(lexer);
  char name[5] = {0};
  unsigned length = 0;
  while (lexer->lookahead >= 'a' && lexer->lookahead <= 'z') {
    if (length == sizeof(name) - 1) return false;
    name[length++] = (char)lexer->lookahead;
    advance(lexer);
  }
  if (strcmp(name, "c") && strcmp(name, "b") && strcmp(name, "i") &&
      strcmp(name, "u") && strcmp(name, "ruby") && strcmp(name, "rt") &&
      strcmp(name, "v") && strcmp(name, "lang")) return false;
  if (closing) return lexer->lookahead == '>';
  while (lexer->lookahead == '.') {
    advance(lexer);
    bool content = false;
    while (!lexer->eof(lexer) && lexer->lookahead != '\t' &&
           lexer->lookahead != '\n' && lexer->lookahead != '\f' &&
           lexer->lookahead != '\r' && lexer->lookahead != ' ' &&
           lexer->lookahead != '.' && lexer->lookahead != '>') {
      advance(lexer);
      content = true;
    }
    if (!content) return false;
  }
  if (lexer->lookahead == ' ' || lexer->lookahead == '\t') {
    do { advance(lexer); } while (!lexer->eof(lexer) &&
        lexer->lookahead != '\r' && lexer->lookahead != '\n' && lexer->lookahead != '>');
  }
  return lexer->lookahead == '>';
}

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

  if (valid_symbols[TAG_START] && lexer->lookahead == '<') {
    advance(lexer);
    lexer->mark_end(lexer);
    // Keep incomplete and unknown markup available to the text fallback.
    if (!tag(lexer)) return false;
    lexer->result_symbol = TAG_START;
    return true;
  }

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
