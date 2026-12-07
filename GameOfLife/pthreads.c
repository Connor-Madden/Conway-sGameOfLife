//Required Console Arguments: <number of rows> <number of columns> <random seed value> <number of generations to run for>


// pthreads implementation
#define _GNU_SOURCE
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>

typedef struct {
    int rows;
    int columns;
    int seed;
    int** gameboard;
    int** nextgameboard;
} Gameboard;

// Per-thread work description
typedef struct {
    Gameboard* board;
    int startRow;          
    int endRow;           
    int runtime;
    int isFinalizer;
    pthread_barrier_t* barrier;
} ThreadArgs;


void freeGameboard(Gameboard* board) {

    if (board->gameboard != NULL) {
        for (int i = 0; i < board->rows; i++) {
            free(board->gameboard[i]);
        }
        free(board->gameboard);
    }

    if (board->nextgameboard != NULL) {
        for (int i = 0; i < board->rows; i++) {
            free(board->nextgameboard[i]);
        }
        free(board->nextgameboard);
    }
}


void generate(Gameboard* board, int rows, int columns, int seed) {

    board->rows = rows;
    board->columns = columns;
    board->seed = seed;

    board->gameboard = calloc(rows, sizeof(int*));
    board->nextgameboard = calloc(rows, sizeof(int*));

    if (board->gameboard == NULL || board->nextgameboard == NULL) {
        freeGameboard(board);
        exit(1);
    }

    for (int i = 0; i < rows; i++) {

        board->gameboard[i] = calloc(columns, sizeof(int));
        board->nextgameboard[i] = calloc(columns, sizeof(int));

        if (board->gameboard[i] == NULL ||
            board->nextgameboard[i] == NULL) {

            freeGameboard(board);
            exit(1);
        }
    }

    srand(seed);

    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < columns; j++) {
            board->gameboard[i][j] = rand() % 2;
        }
    }
}


// Computes the next generation for rows [startRow, endRow) only,
// reading from cur and writing to next
static void stepRows(int** cur, int** next, int rows, int columns,
                     int startRow, int endRow) {

    for (int row = startRow; row < endRow; row++) {

        int r0 = row > 0 ? row - 1 : 0;
        int r1 = row < rows - 1 ? row + 1 : rows - 1;

        for (int col = 0; col < columns; col++) {

            int c0 = col > 0 ? col - 1 : 0;
            int c1 = col < columns - 1 ? col + 1 : columns - 1;

            // Sum the 3x3 block (clipped to the board), then remove the cell itself
            int neighbors = 0;
            for (int r = r0; r <= r1; r++) {
                for (int c = c0; c <= c1; c++) {
                    neighbors += cur[r][c];
                }
            }
            int currentCell = cur[row][col];
            neighbors -= currentCell;

            next[row][col] = (neighbors == 3) || (currentCell && neighbors == 2);
        }
    }
}


// Worker thread: owns a fixed band of rows for the whole simulation.
// One barrier per generation is all that is needed. Each thread keeps its
// own cur/next pointers and swaps them locally, so no thread ever has to
// wait for a shared swap step.
static void* worker(void* arg) {

    ThreadArgs* a = (ThreadArgs*)arg;
    Gameboard* board = a->board;

    int** cur = board->gameboard;
    int** next = board->nextgameboard;

    for (int gen = 0; gen < a->runtime; gen++) {

        stepRows(cur, next, board->rows, board->columns, a->startRow, a->endRow);

        pthread_barrier_wait(a->barrier);

        int** temp = cur;
        cur = next;
        next = temp;
    }

    if (a->isFinalizer) {
        board->gameboard = cur;
        board->nextgameboard = next;
    }

    return NULL;
}


//sets up threads
void run(Gameboard* board, int runtime, int numThreads) {

    if (numThreads > board->rows) numThreads = board->rows;
    if (numThreads < 1) numThreads = 1;

    pthread_barrier_t barrier;
    pthread_barrier_init(&barrier, NULL, numThreads);

    pthread_t* threads = malloc(numThreads * sizeof(pthread_t));
    ThreadArgs* args = malloc(numThreads * sizeof(ThreadArgs));
    if (threads == NULL || args == NULL) {
        freeGameboard(board);
        exit(1);
    }

    // Splits the rows 
    int base = board->rows / numThreads;
    int extra = board->rows % numThreads;
    int start = 0;

    for (int t = 0; t < numThreads; t++) {
        int count = base + (t < extra ? 1 : 0);
        args[t].board = board;
        args[t].startRow = start;
        args[t].endRow = start + count;
        args[t].runtime = runtime;
        args[t].isFinalizer = (t == 0);
        args[t].barrier = &barrier;
        start += count;
    }

    //Spawns the threads
    int spawned = 0;
    for (int t = 1; t < numThreads; t++) {
        if (pthread_create(&threads[t], NULL, worker, &args[t]) != 0) {
            freeGameboard(board);
            exit(1);
        }
        spawned++;
    }

    worker(&args[0]);

    for (int t = 1; t <= spawned; t++) {
        pthread_join(threads[t], NULL);
    }

    pthread_barrier_destroy(&barrier);
    free(threads);
    free(args);
}


int main(int argc, char* argv[]) {

    if (argc != 5 && argc != 6) {
        return 1;
    }

    int rows = atoi(argv[1]);
    int columns = atoi(argv[2]);
    int seed = atoi(argv[3]);
    int runtime = atoi(argv[4]);

    if (rows <= 0 || columns <= 0 || runtime < 0) {
        return 1;
    }

    // defaults to the number of online cores, can be specified as 5th argument
    int numThreads = (int)sysconf(_SC_NPROCESSORS_ONLN);
    if (argc == 6) {
        numThreads = atoi(argv[5]);
    }
    if (numThreads < 1) numThreads = 1;

    Gameboard gameboard = {0};

    generate(&gameboard, rows, columns, seed);

    // Run the simulation
    run(&gameboard, runtime, numThreads);

    // Clean up
    freeGameboard(&gameboard);

    return 0;
}
