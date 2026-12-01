//PARALLEL openMP implementation
//draws only the first and last generation to reduce overhead
#include "raylib.h"
#include <stdio.h>
#include <stdlib.h>
#include <omp.h>

#define SCREEN_WIDTH 1000
#define SCREEN_HEIGHT 800

#define HEADER_HEIGHT 60
#define GRID_HEIGHT (SCREEN_HEIGHT - HEADER_HEIGHT)

typedef struct {
    int rows;
    int columns;
    int seed;
    int** gameboard;
    int** nextgameboard;
} Gameboard;


// Frees the memory allocated for the gameboard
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


// Initializes the gameboard with random values
void generate(Gameboard* board, int rows, int columns, int seed) {

    board->rows = rows;
    board->columns = columns;
    board->seed = seed;

    board->gameboard = calloc(rows, sizeof(int*));
    board->nextgameboard = calloc(rows, sizeof(int*));

    if (board->gameboard == NULL || board->nextgameboard == NULL) {
        printf("Memory allocation failed.\n");
        freeGameboard(board);
        exit(1);
    }

    for (int i = 0; i < rows; i++) {

        board->gameboard[i] = calloc(columns, sizeof(int));
        board->nextgameboard[i] = calloc(columns, sizeof(int));

        if (board->gameboard[i] == NULL ||
            board->nextgameboard[i] == NULL) {

            printf("Memory allocation failed.\n");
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


// Calculates the next generation using OpenMP
void step(Gameboard* board) {

    int rowOffsets[] = {-1, -1, -1, 0, 0, 1, 1, 1};
    int colOffsets[] = {-1, 0, 1, -1, 1, -1, 0, 1};

    // Parallelize the calculation of each row
    #pragma omp parallel for schedule(static)
    for (int row = 0; row < board->rows; row++) {

        for (int col = 0; col < board->columns; col++) {

            int neighbors = 0;

            // Count the living neighbors
            for (int i = 0; i < 8; i++) {

                int neighborRow = row + rowOffsets[i];
                int neighborCol = col + colOffsets[i];

                if (neighborRow >= 0 &&
                    neighborRow < board->rows &&
                    neighborCol >= 0 &&
                    neighborCol < board->columns) {

                    neighbors += board->gameboard[neighborRow][neighborCol];
                }
            }

            int currentCell = board->gameboard[row][col];

            // Apply Conway's Game of Life rules
            if (currentCell == 1) {

                if (neighbors == 2 || neighbors == 3) {
                    board->nextgameboard[row][col] = 1;
                }
                else {
                    board->nextgameboard[row][col] = 0;
                }
            }
            else {

                if (neighbors == 3) {
                    board->nextgameboard[row][col] = 1;
                }
                else {
                    board->nextgameboard[row][col] = 0;
                }
            }
        }
    }

    // Swap the current and next gameboards
    int** temp = board->gameboard;
    board->gameboard = board->nextgameboard;
    board->nextgameboard = temp;
}


// Draws the header separately from the gameboard
void drawHeader(const char* text) {

    DrawRectangle(0, 0, SCREEN_WIDTH, HEADER_HEIGHT, BLACK);

    DrawText(text, 10, 15, 25, WHITE);
}


// Draws the gameboard underneath the header
void drawGameboard(Gameboard board) {

    float cellWidth = (float)SCREEN_WIDTH / board.columns;
    float cellHeight = (float)GRID_HEIGHT / board.rows;

    for (int row = 0; row < board.rows; row++) {
        for (int col = 0; col < board.columns; col++) {

            Color color = board.gameboard[row][col] == 1
                          ? WHITE : DARKGRAY;

            int x = (int)(col * cellWidth);
            int y = HEADER_HEIGHT + (int)(row * cellHeight);

            int width = (int)((col + 1) * cellWidth) - x;
            int height = (int)((row + 1) * cellHeight)
                         - (int)(row * cellHeight);

            DrawRectangle(x, y, width, height, color);

            // Draw the cell border
            DrawRectangleLines(x, y, width, height, BLACK);
        }
    }
}


int main(int argc, char* argv[]) {

    if (argc != 5) {
        printf("Usage: %s <rows> <columns> <seed> <generations>\n", argv[0]);
        return 1;
    }

    int rows = atoi(argv[1]);
    int columns = atoi(argv[2]);
    int seed = atoi(argv[3]);
    int runtime = atoi(argv[4]);

    if (rows <= 0 || columns <= 0 || runtime < 0) {
        printf("Invalid arguments.\n");
        return 1;
    }

    Gameboard gameboard = {0};

    generate(&gameboard, rows, columns, seed);

    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Conway's Game of Life - OpenMP");
    SetTargetFPS(60);

    // Display the initial generation
    while (!WindowShouldClose()) {

        BeginDrawing();

        ClearBackground(BLACK);

        drawHeader("Conway's Game of Life - OpenMP - Initial Generation");

        drawGameboard(gameboard);

        DrawText("Press SPACE to start simulation",
                 10, 40, 15, LIGHTGRAY);

        EndDrawing();

        if (IsKeyPressed(KEY_SPACE)) {
            break;
        }
    }

    if (WindowShouldClose()) {
        CloseWindow();
        freeGameboard(&gameboard);
        return 0;
    }

    // Measure simulation execution time
    double start = omp_get_wtime();

    for (int i = 0; i < runtime; i++) {
        step(&gameboard);
    }

    double end = omp_get_wtime();

    double elapsed = end - start;

    printf("Simulation completed.\n");
    printf("Implementation: OpenMP\n");
    printf("Threads: %d\n", omp_get_max_threads());
    printf("Generations: %d\n", runtime);
    printf("Execution time: %.6f seconds\n", elapsed);

    // Display the final generation
    while (!WindowShouldClose()) {

        BeginDrawing();

        ClearBackground(BLACK);

        drawHeader("Conway's Game of Life - OpenMP - Final Generation");

        drawGameboard(gameboard);

        EndDrawing();
    }

    CloseWindow();
    freeGameboard(&gameboard);

    return 0;
}
