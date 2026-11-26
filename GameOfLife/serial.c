#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>

typedef struct {
    int rows;
    int columns;
    int seed;
    int **gameboard;
    int **nextgameboard;
} Gameboard;

bool allZero(Gameboard board) {
    for (int i = 0; i < board.rows; i++) {
        for (int j = 0; j < board.columns; j++) {
            if (board.gameboard[i][j] != 0) {
                return false;
            }
        }
    }

    return true;
}
Gameboard generate(int rows, int columns, int seed) {
    Gameboard board;

    board.rows = rows;
    board.columns = columns;
    board.seed = seed;

    board.gameboard = malloc(rows * sizeof(int *));
    board.nextgameboard = malloc(rows * sizeof(int *));

    for (int i = 0; i < rows; i++) {
        board.gameboard[i] = malloc(columns * sizeof(int));
        board.nextgameboard[i] = malloc(columns * sizeof(int));
    }

    srand(seed);

    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < columns; j++) {
            board.gameboard[i][j] = rand() % 2;
            board.nextgameboard[i][j] = 0;
        }
    }

    return board;
}

void printGameboard(Gameboard board) {
    for (int i = 0; i < board.rows; i++) {
        for (int j = 0; j < board.columns; j++) {
            printf("%d ", board.gameboard[i][j]);
        }
        printf("\n");
    }
}

void freeGameboard(Gameboard board) {
    for (int i = 0; i < board.rows; i++) {
        free(board.gameboard[i]);
        free(board.nextgameboard[i]);
    }

    free(board.gameboard);
    free(board.nextgameboard);
}

void step(Gameboard *board)
{
    int rowOffsets[] = {-1, -1, -1, 0, 0, 1, 1, 1};
    int colOffsets[] = {-1,  0,  1, -1, 1, -1, 0, 1};

    for(int i = 0; i < board->rows; i++)
    {
        for(int j = 0; j < board->columns; j++)
        {
            int neighbours = 0;

            for (int k = 0; k < 8; k++) {
                int neighbourRow = i + rowOffsets[k];
                int neighbourCol = j + colOffsets[k];

                if (neighbourRow >= 0 && neighbourRow < board->rows && neighbourCol >= 0 && neighbourCol < board->columns) {
                    if(board->gameboard[neighbourRow][neighbourCol] == 1) neighbours++;
                }
            }
            if(board->gameboard[i][j] == 0 && neighbours == 3) board->nextgameboard[i][j] = 1;
            else if(board->gameboard[i][j] == 1 && (neighbours == 2 || neighbours == 3)) board->nextgameboard[i][j] = 1;
            else board->nextgameboard[i][j] = 0;
        }
    }

    // Swap the boards
    int **temp = board->gameboard;
    board->gameboard = board->nextgameboard;
    board->nextgameboard = temp;
}

int main(int arc, char *argv[]) {
    
    int rows = atoi(argv[1]);
    int cols = atoi(argv[2]);
    int seed = atoi(argv[3]);
    int runtime = atoi(argv[4]);
    Gameboard gameboard = generate(rows, cols, seed);

    for(int i =0; i < runtime; i++)
    {
        if(allZero(gameboard)){ 
            printf("All cells dead");
            break;
        }
        printGameboard(gameboard);
        for(int i = 0; i < gameboard.columns*2; i++)
        {
            printf("_");
        }
        printf("\n");
        step(&gameboard);
    }
    freeGameboard(gameboard);

    return 0;
}
