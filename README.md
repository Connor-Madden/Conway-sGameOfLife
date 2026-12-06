To run the simulation run:

gcc displayDemo.c -o demo -lraylib -lm -lpthread -ldl -lrt -lX11

./demo 


The other files all contain no visualisation for performance purposes, but can be compiled and run with these commands:

gcc serial.c -o serial

./serial row col seed max_steps

where all arguments are integers. Similar for other implementations: 


gcc openMP.c -o openMP -fopenmp

./openMP row col seed max_steps

gcc pthreads.c -o pthreads 

./pthreads row col seed max_steps
