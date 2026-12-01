<p align="center"><img src="logo.svg" width="128" alt="keytrail logo"></p>

# keytrail

Find every path to a key or value in a JSON document. One small C++17 binary, no runtime dependencies, reads a file or stdin.

"Where in this 4 MB API response is `port` set?" is a question people keep asking ([Stack Overflow: find all paths to a certain key in jq](https://stackoverflow.com/questions/39800718/how-to-use-jq-to-find-all-paths-to-a-certain-key)). jq can answer it with `paths` if you know the language; keytrail answers it directly.

## Build

```
make            # downloads the pinned parser header (hash-checked), then compiles
```

`make` fetches the only dependency, the [nlohmann/json](https://github.com/nlohmann/json) 3.11.3 single header (Fork-and-Use License (permission required to modify)), from a pinned URL and verifies its SHA-256 before compiling, so builds are reproducible. Needs `g++`, `curl` and `sha256sum`. Offline build: place that header at `vendor/json.hpp` yourself first. See [THIRD_PARTY.md](THIRD_PARTY.md).

## Use

```
keytrail [options] [file.json]     # stdin when no file is given
  --key NAME       final key equals NAME (repeatable)
  --value V        scalar value equals V: string, number, true/false/null (repeatable)
  --contains SUB   string value contains SUB (repeatable)
  --values         also print the value at each matching path
  --jsonpath       print $["a"][0] paths instead of jq-style .a[0]
```

Exit code is 0 when at least one path matches, 1 when none, 2 on error — so it composes in scripts.

```
$ keytrail --key port demo.json
.services.api.port
.services.worker.port
.legacy.port

$ keytrail --value 8080 --values demo.json
.services.api.port  =  8080

$ keytrail --jsonpath --key queue demo.json
$["services"]["worker"]["queue"]
```

Object keys are visited in document order. Keys that are not jq identifiers (spaces, dots, non-ASCII) print in the always-valid `.["key"]` form. Paths to array elements use `[index]`.

## Alternatives

- **jq**: `jq 'paths(scalars) as $p | select($p[-1]=="port") | $p' file.json` — full query language, steeper to remember; jq is the right tool when you also need to transform.
- **gron** (`tomnomnom/gron`, Go): flattens JSON into greppable assignments; grep for the key, then read the path backwards.
- **jsonpath** tools: query by path expression, but cannot search "everywhere this key appears" without knowing the shape first.

keytrail is for the narrow case: you know the key or the value, not the shape, and you want the paths and nothing else.

## Tests

```
make test       # 17 checks in tests/run.sh (self-contained: fixtures inline)
```

## License

Fork-and-Use License (permission required to modify) — see [LICENSE](LICENSE). The nlohmann/json parser header is Fork-and-Use License (permission required to modify) too; see [THIRD_PARTY.md](THIRD_PARTY.md).

---
Copyright © 2026 shamilhabeebnelli. Copying strictly prohibited beyond the Fork-and-Use License (permission required to modify) terms.
