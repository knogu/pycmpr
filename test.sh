#!/bin/bash
assert() {
  expected="$1"
  input="$2"

  ~/pycmpr/cmake-build-debug/pycmpr "$input" > tmp.s
  scp ./tmp.s "$user@$host":~/tmp.s > /dev/null
  ssh "$user@$host" 'gcc -static -o tmp tmp.s && ./tmp'
  actual="$?"

  if [ "$actual" = "$expected" ]; then
    echo "$input => $actual"
  else
    echo "$input => $expected expected, but got $actual"
    exit 1
  fi
}

assert 0 0
assert 42 42
assert 21 '5+20-4'
assert 41 ' 12 + 34 - 5 '

echo OK