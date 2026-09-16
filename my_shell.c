#include <stdlib.h>
#include "include/shell.h"
#include "include/command.h"

// Global variables for history tracking
int history_count;
char *history[MAX_RECORD_NUM];

int main(int argc, char *argv[])
{
    // 1. Initialize history buffer
    history_count = 0;
    for (int i = 0; i < MAX_RECORD_NUM; ++i) {
        history[i] = (char *)malloc(BUF_SIZE * sizeof(char));
        if (history[i] == NULL) {
            // Optional: Handle allocation failure
            exit(EXIT_FAILURE);
        }
    }

    // 2. Start the shell loop (this function blocks until exit)
    shell();

    // 3. Cleanup: Free allocated memory before exiting
    for (int i = 0; i < MAX_RECORD_NUM; ++i) {
        free(history[i]);
    }

    return 0;
}