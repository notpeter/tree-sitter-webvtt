# tree-sitter-webvtt

A Tree-sitter grammar for [WebVTT](https://www.w3.org/TR/webvtt1/).

Supports headers, cue identifiers and timings, cue settings, multiline payloads,
NOTE comments, STYLE blocks, REGION blocks, inline tags, timestamp tags, and
character references. Includes C and Rust bindings, highlighting queries,
and CSS injection queries.

LF, CRLF, and CR line endings are supported, with an optional UTF-8 BOM and an
optional final newline. Header metadata lines such as X-TIMESTAMP-MAP are accepted
as opaque text.

## Development

Install the Tree-sitter CLI (0.27.x), Node.js for grammar generation, and a C
compiler, then run:

```sh
tree-sitter generate
tree-sitter test
cargo test
tree-sitter parse examples/captions.vtt
```

The generated parser is included in `src/`; consumers do not need the CLI.
The parser uses Tree-sitter language ABI 15 (Tree-sitter 0.25 or later).

## Rust

```rust
let mut parser = tree_sitter::Parser::new();
parser.set_language(&tree_sitter_webvtt::LANGUAGE.into()).unwrap();
let tree = parser.parse("WEBVTT\n\n00:00.000 --> 00:01.000\nHello.\n", None).unwrap();
assert!(!tree.root_node().has_error());
```

Run Rust binding tests with `cargo test`. For C, use `make` or CMake and include
`tree_sitter/tree-sitter-webvtt.h`.

CMake builds use the included parser without requiring Node.js or the CLI:

```sh
cmake -S . -B build/cmake
cmake --build build/cmake
```

Pass `-DTREE_SITTER_GENERATE=ON` to regenerate the parser during a CMake build.

## Syntax tree

The root is `document`. Each `cue` contains optional `cue_identifier`,
`cue_timings`, and optional `cue_text` nodes. Timing nodes expose `start` and `end`
fields; settings expose numeric and string values where applicable.

Inline markup appears as a flat sequence of `start_tag`, `end_tag`,
`timestamp_tag`, `entity`, and `text` nodes. Tags are complete leaf nodes, allowing
unclosed voice spans and raw angle brackets in metadata without imposing HTML
nesting rules. Unknown markup remains text. STYLE content is exposed as
`style_text` lines for CSS injection.

This is an editor syntax parser, not a conformance validator or a browser cue DOM
builder. It does not check timestamp ordering, percentage bounds, duplicate
identifiers/settings, matching tags, entity names, or CSS validity. Header-only files,
empty blocks, and omitted final newlines are accepted for editing. STYLE and
REGION blocks belong before the first cue.
