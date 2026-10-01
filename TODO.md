# TODO

replace the strlen with strnlen etc
make string stuff more resistant

##  optimization
optimization of code, preallocate all variables


## udp 

=> this leads to threads ^^

2 basic ideas:

idea nr 1:

make var_mem at start, fixed OR dynamically allocated and 
start the "client" by passing the session (chunked) to the client

bottlenecks here:
- copying the data, bursts of data may cause problems
- time, slow lorris preventions etc

make a timer for possible thread cleanup, MAX TIME every x cycles ???
define how many threads are possible AT ALL => workers ?

make it possible to pass the script file, entry point + copy of current memory (var_mem allocated dynamically, inside of a thread var_mem arena with max size of threads)

here we can "start a new program with this entry point
which means we need a "loopback" into the old program
program execution depends on how OS handles starting, killing processes
pros is => OS handles memory and all the junk associated with the process

other option: let the user how many threads are possible within the application

define a way to 


while loops => syntax:

loop
  set 
  break

OOOOR

you have a callstack

fnA
fnB 

and so on (calling the stack already is already just for backtracking)
setting variables inside of a function modifies the content of the stack variables, so recursion has no memory of the previous stack variable
it overrides the stack variable value 

random thought: in some sort of way: listening to a strip of a conversation over time is an interpretation or compilation of language itself.
like a language server that tries to deduct the language


this will run maximally till the callstack is full
```

```
```echse

ff other_func(a, b)
  set str x is b
  !print(a)
  set str a is b
  set str b is a
  call other_func(a, b)

ff main(args)
  set str hello is 'A'
  set str hello_two is 'B'
  call other_func(hello, hello_two)

```
```
