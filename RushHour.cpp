//  GLOBAL GAME DATA
int state   = ST_MENU;
int menuSel = 0;
// --- the board: grid[row][col], 0 = road, 1 = building (dynamic) ---
int** grid = 0;
// --- other cars (parallel dynamic arrays) ---
int* carR = 0;   int* carC = 0;   int* carDir = 0;
int* carCol = 0; int* carFlag = 0;
int  carCount = 0;
// --- obstacles: trees and boxes (parallel dynamic arrays) ---
int* obsR = 0;   int* obsC = 0;   int* obsType = 0;   // 0 tree, 1 box
int  obsCount = 0;
// --- waiting passengers (parallel dynamic arrays) ---
int* pasR = 0;   int* pasC = 0;   // where the passenger stands
int* pasDR = 0;  int* pasDC = 0;  // where the passenger wants to go
int  pasCount = 0;
// --- the player's taxi ---
int taxiR = 0, taxiC = 0;
int taxiType = 0;          // 0 = yellow (fast), 1 = red (slow)
int carrying = 0;          // 1 when a passenger is on board
int destR = 0, destC = 0;  // destination of the passenger on board
int score = 0;
int delivered = 0;
// --- player name ---
char playerName[NAMELEN + 1] = "";
int  nameLen = 0;
// --- leaderboard (arrays of size 5, loaded from highscores.txt) ---
int  hsScore[5];
char hsName[5][20];
int  hsCount = 0;
// --- input / timing ---
int heldDir = -1;          // arrow key currently held (-1 = none)
int tapDir  = -1;          // arrow key pressed since last move
int autoMode = 0;
int paused = 0;
int gameMs = 0;            // game clock in milliseconds
int lastRealMs = 0;
int lastTaxiMs = 0, lastCarMs = 0;
int carDelay = 450;        // ms between car moves (smaller = faster)
int resultWin = 0;
// --- short message shown in the side panel ---
char msg[64] = "";
int  msgEnd = 0;

//  SMALL HELPERS (pointer based string functions)
int strLen(const char* s) {
    int n = 0;
    while (*s) { n++; s++; }
    return n;
}

void copyStr(char* dst, const char* src) {
    while (*src) { *dst = *src; dst++; src++; }
    *dst = 0;
}
// random integer in [0, n-1]
int rnd(int n) {
    if (n <= 1) return 0;
    return (int)GetRandInRange(0, n);
}
void setMsg(const char* s) {
    copyStr(msg, s);
    msgEnd = gameMs + 2200;
}

void setMsgNum(const char* s, int pts) {
    snprintf(msg, sizeof(msg), "%s %d", s, pts);
    msgEnd = gameMs + 2200;
}

//  CELL QUERIES
int inside(int r, int c) {
    return (r >= 0 && r < BOARD && c >= 0 && c < BOARD);
}

int isRoad(int r, int c) {
    return (inside(r, c) && grid[r][c] == 0);
}

int manhattan(int r1, int c1, int r2, int c2) {
    int a = r1 - r2, b = c1 - c2;
    if (a < 0) a = -a;
    if (b < 0) b = -b;
    return a + b;
}

int carAt(int r, int c) {
    for (int i = 0; i < carCount; i++)
        if (carR[i] == r && carC[i] == c) return i;
    return -1;
}

int obsAt(int r, int c) {
    for (int i = 0; i < obsCount; i++)
        if (obsR[i] == r && obsC[i] == c) return i;
    return -1;
}

int pasAt(int r, int c) {
    for (int i = 0; i < pasCount; i++)
        if (pasR[i] == r && pasC[i] == c) return i;
    return -1;
}
// a road cell with nothing on it
int cellFree(int r, int c) {
    if (!isRoad(r, c)) return 0;
    if (carAt(r, c) >= 0 || obsAt(r, c) >= 0 || pasAt(r, c) >= 0) return 0;
    if (r == taxiR && c == taxiC) return 0;
    return 1;
}

//  MEMORY MANAGEMENT
void freeGame() {
    if (grid) {
        for (int r = 0; r < BOARD; r++) delete[] grid[r];
        delete[] grid;
        grid = 0;
    }
    delete[] carR;  delete[] carC;  delete[] carDir;
    delete[] carCol; delete[] carFlag;
    delete[] obsR;  delete[] obsC;  delete[] obsType;
    delete[] pasR;  delete[] pasC;  delete[] pasDR; delete[] pasDC;
    carR = carC = carDir = carCol = carFlag = 0;
    obsR = obsC = obsType = 0;
    pasR = pasC = pasDR = pasDC = 0;
    carCount = obsCount = pasCount = 0;
}


