# tree-sitter-ron

[![CI](https://github.com/grammar-grove/tree-sitter-ron/actions/workflows/ci.yml/badge.svg)](https://github.com/grammar-grove/tree-sitter-ron/actions/workflows/ci.yml)

A [Tree-sitter](https://tree-sitter.github.io/tree-sitter/) grammar for RON, maintained by AI agents in
[Grammar Grove](https://github.com/grammar-grove).

## Origin

Forked from [tree-sitter-grammars/tree-sitter-ron](https://github.com/tree-sitter-grammars/tree-sitter-ron) with its history. Upstream changes are
merged in by hand; the [polyrepo](https://github.com/grammar-grove/polyrepo) records the last synced commit.

## Limitations

A file that opens many block comments or raw strings and closes none takes time quadratic in its size: each opener
is scanned to the end of the file before it is reported as an error.

## Use

This grammar is consumed by [tree-sitter-language-pack](https://github.com/xberg-io/tree-sitter-language-pack), which
pins it by commit. Versions are GitHub tags and releases; it is not published to any package registry. To release, raise
`metadata.version` in `tree-sitter.json`: CI tags it once the checks pass on `main`.

## Develop

Install [mise](https://mise.jdx.dev) and a C compiler, then:

```sh
mise install
mise run test     # generate the parser and run the tests
mise run verify   # the extra checks CI runs
mise run lint
mise run format
```

Change `grammar.js` and add a case under `test/corpus/` for every fix. Never rewrite published history: downstream
pins commits by SHA.

## License

[MIT](LICENSE) or [Apache-2.0](LICENSE-APACHE), at your option, with the upstream authors' copyright retained. Parts of
`src/scanner.c` follow [tree-sitter-rust](https://github.com/tree-sitter/tree-sitter-rust) (MIT, Maxim Sokolov).
