#!/bin/bash
assert() {
  expected="$1"
  input="$2"

  # echo adds newline at the end of input
  echo "$input" | ~/pycmpr/cmake-build-debug/pycmpr > tmp.s
  scp ./tmp.s "$user@$host":~/tmp.s > /dev/null
  ssh "$user@$host" 'gcc -static -o tmp tmp.s && ./tmp'
  actual="$?"

  if [ "$actual" = "$expected" ]
 then
    echo "$input => $actual"
  else
    echo "$input => $expected expected, but got $actual"
    exit 1
  fi
}

assert 3 '1
2
3'

assert 42 '42'
assert 0 '0'
assert 21 '5+20-4'
assert 41 ' 12 + 34 - 5'
assert 47 '5+6*7'
assert 15 '5*(9-6)'
assert 4 '(3+5)/2'

assert 0 '0==1'
assert 1 '42==42'
assert 1 '0!=1'
assert 0 '42!=42'

assert 1 '0<1'
assert 0 '1<1'
assert 0 '2<1'
assert 1 '0<=1'
assert 1 '1<=1'
assert 0 '2<=1'

assert 1 '1>0'
assert 0 '1>1'
assert 0 '1>2'
assert 1 '1>=0'
assert 1 '1>=1'
assert 0 '1>=2'

echo OK