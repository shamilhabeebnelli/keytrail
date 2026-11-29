#!/bin/sh
# keytrail test suite: fixtures and expectations are inline. Nonzero exit on any failure.
cd "$(dirname "$0")/.." || exit 2
BIN=./keytrail
fails=0
T=$(mktemp -d); trap 'rm -rf "$T"' EXIT

cat > "$T/sample.json" <<'EOF'
{
  "user": {
    "name": "Asha",
    "age": 30,
    "tags": ["admin", "editor"],
    "address": { "city": "Kochi", "zip": "682001" }
  },
  "admins": [
    { "name": "Asha", "level": 2 },
    { "name": "Biju", "level": 1, "note": "on leave" }
  ],
  "active": true,
  "retry": null,
  "weird key": { "dot.key": "deep" },
  "മലയാളം": "unicode"
}
EOF
echo '{"broken": ' > "$T/invalid.json"

check() { # name | expected exit | expected stdout (exact) | command...
  name=$1; want_exit=$2; want_out=$3; shift 3
  got_out=$("$@" 2>/dev/null); got_exit=$?
  if [ "$got_exit" = "$want_exit" ] && [ "$got_out" = "$want_out" ]; then
    echo "PASS $name"
  else
    echo "FAIL $name (exit $got_exit want $want_exit)"
    echo "--- got"; echo "$got_out"; echo "--- want"; echo "$want_out"
    fails=$((fails + 1))
  fi
}
check key-name 0 '.user.name
.admins[0].name
.admins[1].name' $BIN --key name "$T/sample.json"
check key-name-jsonpath 0 '$["user"]["name"]
$["admins"][0]["name"]
$["admins"][1]["name"]' $BIN --jsonpath --key name "$T/sample.json"
check value-number 0 '.user.age' $BIN --value 30 "$T/sample.json"
check value-string-dup 0 '.user.name
.admins[0].name' $BIN --value Asha "$T/sample.json"
check value-bool 0 '.active' $BIN --value true "$T/sample.json"
check value-null 0 '.retry' $BIN --value null "$T/sample.json"
check contains 0 '.admins[1].note' $BIN --contains leave "$T/sample.json"
check weird-keys 0 '.["weird key"].["dot.key"]' $BIN --value deep "$T/sample.json"
check unicode 0 '.["മലയാളം"]' $BIN --key മലയാളം "$T/sample.json"
check show-values 0 '.admins[0].level  =  2
.admins[1].level  =  1' $BIN --values --key level "$T/sample.json"
check no-match 1 '' $BIN --value nonexistent "$T/sample.json"
check multi-flag 0 '.user.address.city
.user.address.zip' $BIN --key city --key zip "$T/sample.json"
check stdin 0 '.a[1].b' sh -c 'printf "%s" "{\"a\":[1,{\"b\":2}]}" | '"$BIN"' --value 2'
check invalid-json 2 '' $BIN --value 2 "$T/invalid.json"
check no-query-error 2 '' $BIN "$T/sample.json"
check top-scalar 0 '.' sh -c 'printf "%s" "\"just a string\"" | '"$BIN"' --value "just a string"'
check version 0 '1.0.0' $BIN --version

if [ "$fails" = 0 ]; then echo "ALL TESTS PASSED (17)"; else echo "$fails FAILURES"; exit 1; fi
