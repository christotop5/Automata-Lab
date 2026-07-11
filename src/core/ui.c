#include "ui.h"
#include <stdio.h>
#include <stdlib.h>

void ui_clear_screen(void) {
    system("clear");
    fflush(stdout);
}

void ui_pause(const char *message) {
    if (message && message[0])
        printf("\n%s", message);
    else
        printf("\nAppuyez sur Entree pour continuer...");
    fflush(stdout);
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {}
}
