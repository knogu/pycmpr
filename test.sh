#!/bin/bash
assert() {
  expected="$1"
  input="$2"

  # echo adds newline at the end of input
  echo "$input" | ~/pycmpr/cmake-build-debug/pycmpr > tmp.s
  scp ./tmp.s "$user@$host":~/tmp.s > /dev/null
  scp ./tmp.c "$user@$host":~/tmp.c > /dev/null
  ssh "$user@$host" 'gcc -xc -c -o tmp2.o tmp.c && gcc -static -o tmp tmp.s tmp2.o && ./tmp'
  actual="$?"

  if [ "$actual" = "$expected" ]
 then
    echo "$input => $actual"
  else
    echo "$input => $expected expected, but got $actual"
    exit 1
  fi
}

assert 21 'return add6(1,2,3,4,5,6)'
assert 8 'return add(3, 5)'
assert 2 'return sub(5, 3)'
assert 5 'return ret5()'
assert 3 'return ret3()'
assert 1 'if 1:
    a = 1
    return a
else:
    return 3'
assert 3 'if 0:
    a = 1
    return a
else:
    b = 3
    return b'
assert 55 'i = 0
j = 0
while i <= 10:
    j = i + j
    i = i + 1
return j'
assert 10 'i = 0
while i < 10:
    i = i + 1
return i'
assert 1 'if 1:
    return 1
else:
    return 3'
assert 3 'if 0:
    return 1
else:
    return 3'
assert 1 'if 1:
    return 1
return 3'
assert 3 'if 0:
    return 1
return 3'
assert 4 'foo=4
return foo'
assert 8 'foo123=3
bar=5
return foo123 + bar'
assert 3 'a=3
return a'
assert 8 'a=3
z=5
return a+z'
assert 1 'return 1
2
3'
assert 2 '1
return 2
3'
assert 3 '1
2
return 3'
assert 42 'return 42'
assert 0 'return 0'
assert 21 'return 5+20-4'
assert 41 'return 12 + 34 - 5'
assert 47 'return 5+6*7'
assert 15 'return 5*(9-6)'
assert 4 'return (3+5)/2'

assert 0 'return 0==1'
assert 1 'return 42==42'
assert 1 'return 0!=1'
assert 0 'return 42!=42'

assert 1 'return 0<1'
assert 0 'return 1<1'
assert 0 'return 2<1'
assert 1 'return 0<=1'
assert 1 'return 1<=1'
assert 0 'return 2<=1'

assert 1 'return 1>0'
assert 0 'return 1>1'
assert 0 'return 1>2'
assert 1 'return 1>=0'
assert 1 'return 1>=1'
assert 0 'return 1>=2'

echo OK