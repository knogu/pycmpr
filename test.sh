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

assert 55 '
def main() -> int:
    return fib(9)

def fib(x: int) -> int:
    if x <= 1:
        return 1
    return fib(x-1) + fib(x-2)
'
assert 1 '
def main() -> int:
    return sub2(4, 3)

def sub2(x: int, y: int) -> int:
    return x - y
'
assert 7 '
def main() -> int:
    return add2(3, 4)

def add2(x: int, y: int) -> int:
    return x + y
'
assert 1 '
def main() -> int:
    if 1:
        a: int = 1
        return a
    else:
        return 3
'
assert 3 '
def main() -> int:
    return main3()

def main3() -> int:
    return 3
'
assert 2 '
def main() -> int:
    return main2()

def main2() -> int:
    return 2
'
assert 21 '
def main() -> int:
    return add6(1,2,3,4,5,6)
'
assert 8 '
def main() -> int:
    return add(3, 5)
'
assert 2 '
def main() -> int:
    return sub(5, 3)
'
assert 5 '
def main() -> int:
    return ret5()
'
assert 3 '
def main() -> int:
    return ret3()
'
assert 3 '
def main() -> int:
    if 0:
        a: int = 1
        return a
    else:
        b: int = 3
        return b
'
assert 55 '
def main() -> int:
    i: int = 0
    j: int = 0
    while i <= 10:
        j = i + j
        i = i + 1
    return j
'
assert 10 '
def main() -> int:
    i: int = 0
    while i < 10:
        i = i + 1
    return i
'
assert 1 '
def main() -> int:
    if 1:
        return 1
    else:
        return 3
'
assert 3 '
def main() -> int:
    if 0:
        return 1
    else:
        return 3
'
assert 1 '
def main() -> int:
    if 1:
        return 1
    return 3
'
assert 3 '
def main() -> int:
    if 0:
        return 1
    return 3
'
assert 4 '
def main() -> int:
    foo: int =4
    return foo
'
assert 8 '
def main() -> int:
    foo123: int =3
    bar: int =5
    return foo123 + bar
'
assert 3 '
def main() -> int:
    a: int =3
    return a
'
assert 8 '
def main() -> int:
    a: int =3
    z: int =5
    return a+z
'
assert 1 '
def main() -> int:
    return 1
    2
    3
'
assert 2 '
def main() -> int:
    1
    return 2
    3
'
assert 3 '
def main() -> int:
    1
    2
    return 3
'
assert 42 '
def main() -> int:
    return 42
'
assert 0 '
def main() -> int:
    return 0
'
assert 21 '
def main() -> int:
    return 5+20-4
'
assert 41 '
def main() -> int:
    return 12 + 34 - 5
'
assert 47 '
def main() -> int:
    return 5+6*7
'
assert 15 '
def main() -> int:
    return 5*(9-6)
'
assert 4 '
def main() -> int:
    return (3+5)/2
'
assert 0 '
def main() -> int:
    return 0==1
'
assert 1 '
def main() -> int:
    return 42==42
'
assert 1 '
def main() -> int:
    return 0!=1
'
assert 0 '
def main() -> int:
    return 42!=42
'
assert 1 '
def main() -> int:
    return 0<1
'
assert 0 '
def main() -> int:
    return 1<1
'
assert 0 '
def main() -> int:
    return 2<1
'
assert 1 '
def main() -> int:
    return 0<=1
'
assert 1 '
def main() -> int:
    return 1<=1
'
assert 0 '
def main() -> int:
    return 2<=1
'
assert 1 '
def main() -> int:
    return 1>0
'
assert 0 '
def main() -> int:
    return 1>1
'
assert 0 '
def main() -> int:
    return 1>2
'
assert 1 '
def main() -> int:
    return 1>=0
'
assert 1 '
def main() -> int:
    return 1>=1
'
assert 0 '
def main() -> int:
    return 1>=2
'

echo OK