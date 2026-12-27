// ============================================================
//  Rush Hour  (1 player taxi game)
//  Made By:
//  1. MUHAMMAD MUAZZAM SHARIF_260201051 
//  2. RAO AWAIS MUBEEN_260201034
//
//  Department of Computing
//
//  HOW TO COMPILE AND RUN:
//    1. g++ -std=c++17 -g -Wall RushHour.cpp util.cpp -o RushHour.exe -lfreeglut -lglew32 -lopengl32 -lglu32 -lgdi32 -lwinmm > buildlog.txt 2>&1 (For Compiling)
//    2. ./RushHour.exe
//
//  Only these concepts are used (as required by the project):
//    conditional statements, loops, functions, arrays, pointers,
//    dynamic memory allocation (new / delete) and file handling.
//    There are NO structs, classes, vectors or STL containers.
//
//  CONTROLS
//    Menus   : Up/Down + Enter, or press the number shown
//    Driving : Arrow keys
//    Space   : pick up a passenger (when next to one) / drop off
//    A       : toggle AUTO mode (taxi drives itself, BFS shortest path)
//    P       : pause          
//    Esc : back to menu
// ============================================================

// DAY 1 | Muazzam | 
// Header, includes, constants and colour palette
// =======================================================
#include "util.h"
#include <iostream>
#include <fstream>
#include <iomanip>
#include <cstdio>
#include <cstdlib>
using namespace std;
// Function prototypes
void resetOvertakeFlags();
int cellX(int c);
int cellY(int r);
void drawVehicle(float x, float y, float* body, int isTaxi, float k);
void drawPerson(int x, int y);
void drawTree(int x, int y);
void drawBox(int x, int y);
void drawBoard();
void text(float x, float y, const string& s, float* col);
// ==========================
//  CONSTANTS
// ===========================
const int BOARD    = 20;        // board is BOARD x BOARD cells
const int CELL     = 40;        // size of one cell in pixels
const int WIN_W    = 1020;
const int WIN_H    = 840;
const int PANEL_X  = BOARD * CELL;   // side panel starts here (x = 800)
int MAXCARS  = 14;        // max number of other cars on the board
const int MAXPAS   = 5;         // max waiting passengers
const int NUMOBS   = 8;         // trees + boxes
const int GAME_MS  = 180000;    // 3 minutes
const int WIN_SCORE = 100;
const int NAMELEN  = 15;        // max characters in a player name
// game states
const int ST_MENU   = 0;
const int ST_COLOR  = 1;
const int ST_NAME   = 2;
const int ST_PLAY   = 3;
const int ST_OVER   = 4;
const int ST_SCORES = 5;
// directions: 0 = up, 1 = right, 2 = down, 3 = left
const int dR[4] = { -1, 0, 1, 0 };
const int dC[4] = {  0, 1, 0, -1 };
//  GLOBAL GAME DATA
int state   = ST_MENU;
int menuSel = 0;
// the board: grid[row][col], 0 = road, 1 = building (dynamic) ---
int** grid = 0;
// other cars (parallel dynamic arrays) ---
int* carR = 0;   int* carC = 0;   int* carDir = 0;
int* carCol = 0; int* carFlag = 0;
int  carCount = 0;
// obstacles: trees and boxes (parallel dynamic arrays) ---
int* obsR = 0;   int* obsC = 0;   int* obsType = 0;   // 0 tree, 1 box
int  obsCount = 0;
// waiting passengers (parallel dynamic arrays) ---
int* pasR = 0;   int* pasC = 0;   // where the passenger stands
int* pasDR = 0;  int* pasDC = 0;  // where the passenger wants to go
int  pasCount = 0;
// the player's taxi ---
int taxiR = 0, taxiC = 0;
int taxiType = 0;          // 0 = yellow (fast), 1 = red (slow)
int carrying = 0;          // 1 when a passenger is on board
int destR = 0, destC = 0;  // destination of the passenger on board
int score = 0;
int delivered = 0;
//  player name 
char playerName[NAMELEN + 1] = "";
int  nameLen = 0;
// leaderboard (arrays of size 5, loaded from highscores.txt) 
int  hsScore[5];
char hsName[5][20];
int  hsCount = 0;
// input / timing 
int heldDir = -1;          // arrow key currently held (-1 = none)
int tapDir  = -1;          // arrow key pressed since last move
int autoMode = 0;
int paused = 0;
int gameMs = 0;            // game clock in milliseconds
int lastRealMs = 0;
int lastTaxiMs = 0, lastCarMs = 0;
int carDelay = 450;        // ms between car moves (smaller = faster)
int resultWin = 0;
//  short message shown in the side panel 
char msg[64] = "";
int  msgEnd = 0;

//  SMALL HELPERS (pointer based string functions)
int strLen(const char* s) 
{
    int n = 0;
    while (*s) { n++; s++; }
    return n;
}

void copyStr(char* dst, const char* src) 
{
    while (*src) 
    { 
        *dst = *src; dst++; src++; 
    }
    *dst = 0;
}
// random integer in [0, n-1]
int rnd(int n) 
{
    if (n <= 1) 
    return 0;
    return (int)
    GetRandInRange(0, n);
}
void setMsg(const char* s) 
{
    copyStr(msg, s);
    msgEnd = gameMs + 2200;
}

void setMsgNum(const char* s, int pts) 
{
    snprintf(msg, sizeof(msg), "%s %d", s, pts);
    msgEnd = gameMs + 2200;
}

//  CELL QUERIES
int inside(int r, int c) 
{
    return (r >= 0 && r < BOARD && c >= 0 && c < BOARD);
}

int isRoad(int r, int c) 
{
    return (inside(r, c) && grid[r][c] == 0);
}

int manhattan(int r1, int c1, int r2, int c2) 
{
    int a = r1 - r2, b = c1 - c2;
    if (a < 0)
    { 
        a = -a;
    }
    if (b < 0)
    { 
        b = -b;
    }    
    return a + b;
}

int carAt(int r, int c) 
{
    for (int i = 0; i < carCount; i++)
    {
        if (carR[i] == r && carC[i] == c) 
        {
            return i;
        }
    }    
    return -1;
}

int obsAt(int r, int c) 
{
    for (int i = 0; i < obsCount; i++)
    {
        if (obsR[i] == r && obsC[i] == c) 
        {
        return i;
        }
    }
    return -1;
}

int pasAt(int r, int c) 
{
    for (int i = 0; i < pasCount; i++)
    {
        if (pasR[i] == r && pasC[i] == c) 
        {
            return i;
        }
    }
    return -1;
}
// a road cell with nothing on it
int cellFree(int r, int c) 
{
    if (!isRoad(r, c)) 
    {
        return 0;
    }
    if (carAt(r, c) >= 0 || obsAt(r, c) >= 0 || pasAt(r, c) >= 0) 
    {
        return 0;
    }
    if (r == taxiR && c == taxiC) 
    {
        return 0;
    }
    return 1;
}

//  MEMORY MANAGEMENT
void freeGame() 
{
    if (grid) 
    {
        for (int r = 0; r < BOARD; r++) 
        {
            delete[] grid[r];
        }
        delete[] grid;
        grid = 0;
    }
    delete[] carR;
    delete[] carC;  
    delete[] carDir;
    delete[] carCol; 
    delete[] carFlag;
    delete[] obsR;  
    delete[] obsC;  
    delete[] obsType;
    delete[] pasR; 
    delete[] pasC; 
    delete[] pasDR; 
    delete[] pasDC;
    carR = carC = carDir = carCol = carFlag = 0;
    obsR = obsC = obsType = 0;
    pasR = pasC = pasDR = pasDC = 0;
    carCount = obsCount = pasCount = 0;
}

// ============================================================
//  OUR OWN COLOUR PALETTE  (RGB values between 0 and 1)
//  pal[K_RED] etc.  (used instead of colors[] from util.h)
// ============================================================
const int K_WHITE = 0, K_BLACK = 1, K_RED = 2, K_YELLOW = 3, K_GOLD = 4,
          K_GREEN = 5, K_LIME = 6, K_DKGREEN = 7, K_FOREST = 8, K_SKY = 9,
          K_STEEL = 10, K_NAVY = 11, K_DIM = 12, K_GRAY = 13, K_LTGRAY = 14,
          K_GAINS = 15, K_ORANGE = 16, K_TOMATO = 17, K_BROWN = 18, K_PERU = 19,
          K_DKRED = 20, K_BLUE = 21, K_LIMECAR = 22, K_PURPLE = 23,
          K_TEAL = 24, K_SLATE = 25;

float pal[26][3] = {
    { 1.00f, 1.00f, 1.00f },   // K_WHITE
    { 0.00f, 0.00f, 0.00f },   // K_BLACK
    { 0.90f, 0.05f, 0.05f },   // K_RED
    { 1.00f, 0.85f, 0.00f },   // K_YELLOW
    { 1.00f, 0.80f, 0.20f },   // K_GOLD
    { 0.05f, 0.65f, 0.15f },   // K_GREEN
    { 0.45f, 1.00f, 0.35f },   // K_LIME
    { 0.00f, 0.40f, 0.10f },   // K_DKGREEN
    { 0.10f, 0.50f, 0.10f },   // K_FOREST
    { 0.55f, 0.80f, 1.00f },   // K_SKY
    { 0.25f, 0.45f, 0.70f },   // K_STEEL
    { 0.04f, 0.08f, 0.25f },   // K_NAVY
    { 0.30f, 0.30f, 0.30f },   // K_DIM
    { 0.50f, 0.50f, 0.50f },   // K_GRAY
    { 0.80f, 0.80f, 0.80f },   // K_LTGRAY
    { 0.82f, 0.82f, 0.82f },   // K_GAINS
    { 1.00f, 0.55f, 0.00f },   // K_ORANGE
    { 1.00f, 0.40f, 0.30f },   // K_TOMATO
    { 0.50f, 0.27f, 0.08f },   // K_BROWN
    { 0.85f, 0.55f, 0.25f },   // K_PERU
    { 0.55f, 0.00f, 0.00f },   // K_DKRED
    { 0.15f, 0.35f, 0.90f },   // K_BLUE
    { 0.55f, 0.80f, 0.15f },   // K_LIMECAR
    { 0.55f, 0.20f, 0.80f },   // K_PURPLE
    { 0.00f, 0.65f, 0.65f },   // K_TEAL
    { 0.40f, 0.40f, 0.85f }    // K_SLATE
};

// colours that other cars may use (never red or yellow)
const int CAR_PALETTE[6] = { K_BLUE, K_LIMECAR, K_PURPLE, K_TEAL, K_SLATE, K_DKGREEN };

// DAY 2: BOARD GENERATION | Muazzam |
// ============================================================
// Flood fill from the taxi over roads that have no obstacle and
// no waiting passenger on them. Returns how many cells were reached.
int countReachable() 
{
    int total = BOARD * BOARD;
    int* seen = new int[total];
    int* queue = new int[total];
    for (int i = 0; i < total; i++) seen[i] = 0;

    int head = 0, tail = 0, reached = 0;
    int start = taxiR * BOARD + taxiC;
    seen[start] = 1;
    queue[tail++] = start;
    while (head < tail) 
    {
        int cur = queue[head++];
        reached++;
        int r = cur / BOARD, c = cur % BOARD;
        for (int d = 0; d < 4; d++) 
        {
            int nr = r + dR[d], nc = c + dC[d];
            if (isRoad(nr, nc) && obsAt(nr, nc) < 0 && pasAt(nr, nc) < 0 && !seen[nr * BOARD + nc]) 
            {
                seen[nr * BOARD + nc] = 1;
                queue[tail++] = nr * BOARD + nc;
            }
        }
    }
    delete[] seen;
    delete[] queue;
    return reached;
}

int countRoads() 
{
    int n = 0;
    for (int r = 0; r < BOARD; r++)
    {
        for (int c = 0; c < BOARD; c++)
        {
            if (grid[r][c] == 0) n++;
        }
    }
    return n;
}

// Cells that must always stay road.
int isProtected(int r, int c) 
{
    if ((r == 0 || r == BOARD - 1) && (c == 0 || c == BOARD - 1)) 
    {
        return 1;
    }
    if (r <= 1 && c <= 1) 
    {
        return 1;
    }
    return 0;
}

void generateBoard() 
{
    grid = new int*[BOARD];
    for (int r = 0; r < BOARD; r++) 
    {
        grid[r] = new int[BOARD];
        for (int c = 0; c < BOARD; c++) 
        {
            grid[r][c] = 0;
        }
    }
    obsCount = 0;
    int target = BOARD * BOARD * 35 / 100;
    int built = 0;
    int attempts = 0;

    while (built < target && attempts < 8000) 
    {
        attempts++;
        int strict = (attempts < 3500);
        int len = 2 + rnd(4);
        if (built + len > target) 
        {
            len = target - built;
        }
        int horizontal = rnd(2);
        int r0 = rnd(BOARD), c0 = rnd(BOARD);
        int br[5], bc[5];
        int ok = 1;
        for (int k = 0; k < len && ok; k++) 
        {
            br[k] = r0 + (horizontal ? 0 : k);
            bc[k] = c0 + (horizontal ? k : 0);
            if (!inside(br[k], bc[k]) || grid[br[k]][bc[k]] == 1 || isProtected(br[k], bc[k])) 
            {
                ok = 0;
                break;
            }
            if (strict) 
            {
                for (int dr = -1; dr <= 1 && ok; dr++)
                    for (int dc = -1; dc <= 1; dc++)
                        if (inside(br[k] + dr, bc[k] + dc) && grid[br[k] + dr][bc[k] + dc] == 1) 
                        {
                            ok = 0;
                            break;
                        }
            }
        }
        if (!ok) continue;
        for (int k = 0; k < len; k++) 
        {
            grid[br[k]][bc[k]] = 1;
        }
        if (countReachable() == countRoads()) 
        {
            built += len;
        } 
        else 
        {
            for (int k = 0; k < len; k++) 
            {
                grid[br[k]][bc[k]] = 0;
            }
        }
    }
}

// DAY 2: OBSTACLE, CAR AND PASSENGER PLACEMENT
void placeObstacles() 
{
    obsCount = 0;
    int tries = 0;
    while (obsCount < NUMOBS && tries < 3000) 
    {
        tries++;
        int r = rnd(BOARD), c = rnd(BOARD);
        if (!cellFree(r, c) || manhattan(r, c, taxiR, taxiC) < 3) 
        {
            continue;
        }

        obsR[obsCount] = r;
        obsC[obsCount] = c;
        obsType[obsCount] = obsCount % 2;
        obsCount++;
        if (countReachable() != countRoads() - obsCount - pasCount) 
        {
            obsCount--;
        }
    }
}

int addCar() 
{
    if (carCount >= MAXCARS) 
    {
        return 0;
    }
    for (int tries = 0; tries < 1000; tries++) 
    {
        int r = rnd(BOARD), c = rnd(BOARD);
        if (!cellFree(r, c) || manhattan(r, c, taxiR, taxiC) < 5) 
        {
            continue;
        }
        carR[carCount] = r;
        carC[carCount] = c;
        carDir[carCount] = rnd(4);
        carCol[carCount] = CAR_PALETTE[rnd(6)];
        carFlag[carCount] = 0;
        carCount++;
        return 1;
    }
    return 0;
}

int isSomeonesDestination(int r, int c) 
{
    for (int i = 0; i < pasCount; i++)
    {
        if (pasDR[i] == r && pasDC[i] == c) return 1;
    }
    return (carrying && destR == r && destC == c);
}

int spawnPassenger() 
{
    if (pasCount >= MAXPAS) 
    {
        return 0;
    }
    for (int tries = 0; tries < 1000; tries++) 
    {
        int r = rnd(BOARD), c = rnd(BOARD);
        if (!cellFree(r, c) || manhattan(r, c, taxiR, taxiC) < 3) 
        {
            continue;
        }
        if (isSomeonesDestination(r, c)) 
        {
            continue;
        }

        int dr = r, dc = c;
        for (int t = 0; t < 600; t++) 
        {
            int rr = rnd(BOARD), cc = rnd(BOARD);
            int minDist = (t < 400) ? 6 : 1;
            if (isRoad(rr, cc) && obsAt(rr, cc) < 0 && pasAt(rr, cc) < 0 && manhattan(rr, cc, r, c) >= minDist) 
            {
                dr = rr; dc = cc;
                break;
            }
        }
        if (dr == r && dc == c) 
        {
            continue;
        }

        pasR[pasCount] = r;   
        pasC[pasCount] = c;
        pasDR[pasCount] = dr; 
        pasDC[pasCount] = dc;
        pasCount++;

        if (countReachable() != countRoads() - obsCount - pasCount) 
        {
            pasCount--;
            continue;
        }
        return 1;
    }
    return 0;
}

void removePassenger(int idx) 
{
    for (int i = idx; i < pasCount - 1; i++) 
    {
        pasR[i] = pasR[i + 1];  
        pasC[i] = pasC[i + 1];
        pasDR[i] = pasDR[i + 1];
        pasDC[i] = pasDC[i + 1];
    }
    pasCount--;
}

void refillPassengers() 
{
    int want = 3 + rnd(3);
    while (pasCount < want)
    {
        if (!spawnPassenger()) 
        {
            break;
        }
    }
}

// NEW GAME
void newGame() 
{
    freeGame();
    taxiR = 0;
    taxiC = 0;
    pasCount = 0; 
    obsCount = 0;
    generateBoard();

    carR = new int[MAXCARS];  
    carC = new int[MAXCARS];
    carDir = new int[MAXCARS]; 
    carCol = new int[MAXCARS];
    carFlag = new int[MAXCARS];
    obsR = new int[NUMOBS];   
    obsC = new int[NUMOBS];
    obsType = new int[NUMOBS];
    pasR = new int[MAXPAS];   
    pasC = new int[MAXPAS];
    pasDR = new int[MAXPAS];  
    pasDC = new int[MAXPAS];

    carrying = 0;
    score = 0; 
    delivered = 0;
    heldDir = tapDir = -1;
    autoMode = 0; 
    paused = 0;
    gameMs = 0; 
    lastTaxiMs = 0; 
    lastCarMs = 0;
    carDelay = 450;
    resultWin = 0;
    msg[0] = 0; 
    msgEnd = 0;

    placeObstacles();
    for (int i = 0; i < 4; i++) 
    {
        addCar();
    }
    refillPassengers();

    lastRealMs = glutGet(GLUT_ELAPSED_TIME);
    state = ST_PLAY;
}

//  THE TAXI: moving, scoring, picking up and dropping off
// ============================================================
void applyPenalty(int pts, const char* what) 
{
    score -= pts;
    snprintf(msg, sizeof(msg), "%s -%d", what, pts);
    msgEnd = gameMs + 2200;
}

// +1 point for every car the taxi passes (ends up side by side)
void checkOvertake(int dr) 
{
    for (int i = 0; i < carCount; i++) 
    {
        int side;
        if (dr == 0)
            side = (carC[i] == taxiC && ABS(carR[i] - taxiR) == 1);
        else
            side = (carR[i] == taxiR && ABS(carC[i] - taxiC) == 1);
        if (side && !carFlag[i]) 
        {
            carFlag[i] = 1;
            score += 1;
            setMsg("Overtake +1");
        }
    }
}

void tryMoveTaxi(int d) 
{
    int nr = taxiR + dR[d], nc = taxiC + dC[d];

    if (!isRoad(nr, nc)) 
    {
        return;
    }

    if (obsAt(nr, nc) >= 0) 
    {
        if (taxiType == 1) 
        {
            applyPenalty(2, "Hit tree/box");
        }
        else 
        {
            applyPenalty(4, "Hit tree/box");
        }
        heldDir = tapDir = -1;
        return;
    }

    if (carAt(nr, nc) >= 0) 
    {
        if (taxiType == 1) 
        {
            applyPenalty(3, "Hit a car");
        }
        else 
        {
            applyPenalty(2, "Hit a car");
        }
        heldDir = tapDir = -1;
        return;
    }

    int p = pasAt(nr, nc);
    if (p >= 0) 
    {
        removePassenger(p);
        refillPassengers();
        applyPenalty(5, "Hit a person");
    }

    taxiR = nr;
    taxiC = nc;
    checkOvertake(dR[d]);
    resetOvertakeFlags();
}

// Spacebar: pick up the passenger next to the taxi, or drop off
void doSpace() 
{
    if (!carrying) 
    {
        for (int i = 0; i < pasCount; i++) 
        {
            if (manhattan(pasR[i], pasC[i], taxiR, taxiC) == 1) 
            {
                carrying = 1;
                destR = pasDR[i];
                destC = pasDC[i];
                removePassenger(i);
                refillPassengers();
                setMsg("Picked up!");
                return;
            }
        }
        setMsg("No one nearby");
    }
    else if (taxiR == destR && taxiC == destC) 
    {
        score += 10;
        delivered++;
        carrying = 0;
        setMsg("Dropped! +10");

        if (delivered % 2 == 0) 
        {
            addCar();
            carDelay -= 50;
            if (carDelay < 120) 
            {
                carDelay = 120;
            }
            setMsg("More traffic!");
        }
    }
    else 
    {
        setMsg("Wrong place!");
    }
}

// DAY 3 | Muazzam |
// Leaderboard and other-car movement
// ===========================================

// LEADERBOARD
void loadHighScores() 
{
    hsCount = 0;
    ifstream fin("highscores.txt");
    if (!fin) 
    {
        return;
    }

    while (hsCount < 5 && (fin >> hsScore[hsCount] >> setw(20) >> hsName[hsCount]))
        hsCount++;

    fin.close();
}

void saveHighScores() 
{
    ofstream fout("highscores.txt");
    for (int i = 0; i < hsCount; i++)
    {
        fout << hsScore[i] << " " << hsName[i] << "\n";
    }
    fout.close();
}

void addHighScore(int s, const char* name) 
{
    loadHighScores();
    if (s <= 0) 
    {
        return;
    }
    if (hsCount == 5 && s <= hsScore[4]) 
    {
        return;    // not good enough
    }

    // the new score takes the empty slot, or replaces the lowest one
    int pos = (hsCount < 5) ? hsCount : 4;
    hsScore[pos] = s;
    copyStr(hsName[pos], name);
    if (hsCount < 5) 
    {
        hsCount++;
    }

    // bubble it up to its sorted position
    while (pos > 0 && hsScore[pos] > hsScore[pos - 1]) 
    {
        int ts = hsScore[pos];
        hsScore[pos] = hsScore[pos - 1];
        hsScore[pos - 1] = ts;
        char tn[20];
        copyStr(tn, hsName[pos]);
        copyStr(hsName[pos], hsName[pos - 1]);
        copyStr(hsName[pos - 1], tn);
        pos--;
    }
    saveHighScores();
}

void endGame() 
{
    state = ST_OVER;
    resultWin = (score >= WIN_SCORE);
    heldDir = tapDir = -1;
    addHighScore(score, playerName);
}
//  OTHER CARS: movement
// =========================================
int carCanGo(int i, int d) 
{
    int nr = carR[i] + dR[d], nc = carC[i] + dC[d];
    if (!isRoad(nr, nc)) 
    {
        return 0;
    }
    if (obsAt(nr, nc) >= 0 || carAt(nr, nc) >= 0 || pasAt(nr, nc) >= 0) 
    {
        return 0;
    }
    if (nr == taxiR && nc == taxiC) 
    {
        return 0;
    }
    return 1;
}

void resetOvertakeFlags() 
{
    for (int i = 0; i < carCount; i++)
    {
        if (manhattan(carR[i], carC[i], taxiR, taxiC) >= 3) 
        {
            carFlag[i] = 0;
        }
    }
}

// Every car keeps moving (never stops) and sometimes turns.
void moveCars() 
{
    for (int i = 0; i < carCount; i++) 
    {
        int d = carDir[i];
        int chosen = -1;

        if (rnd(100) < 15) 
        {                      // random turn
            int t = rnd(4);
            if (t != (d + 2) % 4 && carCanGo(i, t)) 
            {
                chosen = t;
            }
        }
        if (chosen < 0 && carCanGo(i, d)) 
        {
            chosen = d;
        }

        if (chosen < 0) 
        {                         // blocked: pick another way
            int valid[4], vn = 0;
            for (int t = 0; t < 4; t++)
            {
                if (t != (d + 2) % 4 && carCanGo(i, t)) 
                {
                    valid[vn++] = t;
                }
            }
            if (vn > 0) 
            {
                chosen = valid[rnd(vn)];
            }
            else if (carCanGo(i, (d + 2) % 4)) 
            {
                chosen = (d + 2) % 4;
            }
        }
        if (chosen >= 0) 
        {
            carDir[i] = chosen;
            carR[i] += dR[chosen];
            carC[i] += dC[chosen];
        }
    }
    resetOvertakeFlags();
}

string timeString() 
{
    int secs = (GAME_MS - gameMs + 999) / 1000;
    if (secs < 0) 
    {
        secs = 0;
    }
    int m = secs / 60, s = secs % 60;
    return Num2Str(m) + ":" + (s < 10 ? "0" : "") + Num2Str(s);
}

void drawSidePanel() 
{
    DrawRectangle(PANEL_X, 0, WIN_W - PANEL_X, WIN_H, pal[K_NAVY]);
    DrawRectangle(0, BOARD * CELL, PANEL_X, WIN_H - BOARD * CELL, pal[K_NAVY]);
    text(330, 808, "R U S H   H O U R", pal[K_GOLD]);

    int x = PANEL_X + 15;
    text(x, 780, "SCORE", pal[K_SKY]);
    text(x, 748, Num2Str(score), score >= WIN_SCORE ? pal[K_LIME] : pal[K_WHITE]);
    text(x, 700, "TIME LEFT", pal[K_SKY]);
    text(x, 668, timeString(), pal[K_WHITE]);

    text(x, 620, taxiType == 0 ? "Taxi: Yellow" : "Taxi: Red", pal[K_WHITE]);
    text(x, 590, "Drops: " + Num2Str(delivered), pal[K_WHITE]);
    text(x, 560, autoMode ? "Auto: ON" : "Auto: OFF", autoMode ? pal[K_LIME] : pal[K_LTGRAY]);

    // progress bar towards the 100 point goal
    text(x, 520, "Goal: " + Num2Str(WIN_SCORE), pal[K_SKY]);
    DrawRectangle(x, 490, 190, 16, pal[K_DIM]);
    int fill = score;
    if (fill > WIN_SCORE) 
    {
        fill = WIN_SCORE;
    }
    if (fill > 0) 
    {
        DrawRectangle(x, 490, fill * 190 / WIN_SCORE, 16, pal[K_LIME]);
    }

    text(x, 440, "Status:", pal[K_SKY]);
    if (carrying) 
    {
        text(x, 410, "Go to GREEN", pal[K_LIME]);
    }
    else 
    {
        text(x, 410, "Find a person", pal[K_WHITE]);
    }

    if (gameMs < msgEnd) 
    {
        text(x, 350, msg, pal[K_ORANGE]);
    }

    text(x, 230, "Arrows: Drive", pal[K_LTGRAY]);
    text(x, 202, "Space: Pick/Drop", pal[K_LTGRAY]);
    text(x, 174, "A: Auto mode", pal[K_LTGRAY]);
    text(x, 146, "P: Pause", pal[K_LTGRAY]);
    text(x, 118, "Esc: Menu", pal[K_LTGRAY]);
}

void drawPlay() 
{
    drawBoard();

    // destination square, highlighted in green once passenger is on board
    if (carrying) 
    {
        int x = cellX(destC), y = cellY(destR);
        DrawSquare(x, y, CELL, pal[K_GREEN]);
        DrawSquare(x + 5, y + 5, CELL - 10, pal[K_LIME]);
        text(x + 14, y + 12, "D", pal[K_DKGREEN]);
    }

    for (int i = 0; i < obsCount; i++) 
    {
        if (obsType[i] == 0) 
        {
            drawTree(cellX(obsC[i]), cellY(obsR[i]));
        }
        else 
        {
            drawBox(cellX(obsC[i]), cellY(obsR[i]));
        }
    }
    for (int i = 0; i < pasCount; i++)
    {
        drawPerson(cellX(pasC[i]), cellY(pasR[i]));
    }
    for (int i = 0; i < carCount; i++)
    {
        drawVehicle(cellX(carC[i]), cellY(carR[i]), pal[carCol[i]], 0, 1.0f);
    }

    drawVehicle(cellX(taxiC), cellY(taxiR), taxiType == 0 ? pal[K_YELLOW] : pal[K_RED], 1, 1.0f);

    drawSidePanel();

    if (paused) 
    {
        DrawRectangle(250, 360, 300, 80, pal[K_BLACK]);
        text(340, 392, "PAUSED", pal[K_GOLD]);
    }
}


// ---------------- menu screens ----------------

// title, big taxi and decorative road used by all menu screens
void drawMenuBackground() 
{
    DrawRectangle(0, 0, WIN_W, 150, pal[K_DIM]);
    for (int x = 20; x < WIN_W; x += 90)
    {
        DrawRectangle(x, 72, 50, 6, pal[K_WHITE]);                 // lane marks
    }
    drawVehicle(120, 90, pal[K_YELLOW], 1, 1.6f);
    drawVehicle(700, 90, pal[K_RED], 1, 1.6f);
    drawVehicle(420, 90, pal[K_BLUE], 0, 1.6f);
    text(405, 760, "R U S H   H O U R", pal[K_GOLD]);
    DrawRectangle(300, 740, 420, 4, pal[K_GOLD]);
}

void drawMenuItems(const char* items[], int count) 
{
    for (int i = 0; i < count; i++) 
    {
        int y = 600 - i * 65;
        if (i == menuSel) 
        {
            DrawRectangle(330, y - 14, 360, 48, pal[K_STEEL]);
            text(350, y, string("> ") + items[i], pal[K_GOLD]);
        } 
        else 
        {
            text(350, y, string("  ") + items[i], pal[K_WHITE]);
        }
    }
}

void drawMainMenu() 
{
    drawMenuBackground();
    const char* items[3] = { "1. Play Game", "2. Leader-board", "3. Exit" };
    drawMenuItems(items, 3);
    text(310, 330, "Up/Down + Enter, or press 1-3", pal[K_LTGRAY]);
    text(310, 290, "3 minutes - score 100 to win!", pal[K_LTGRAY]);
}

void drawColorMenu() 
{
    drawMenuBackground();
    text(380, 690, "Choose your taxi", pal[K_SKY]);
    const char* items[3] = { "1. Yellow taxi (fast)", "2. Red taxi (slow)", "3. Random" };
    drawMenuItems(items, 3);
    text(310, 330, "Esc = back", pal[K_LTGRAY]);
}

void drawNameScreen() 
{
    drawMenuBackground();
    text(390, 650, "Enter your name:", pal[K_SKY]);
    DrawRectangle(330, 560, 360, 50, pal[K_WHITE]);
    text(345, 574, string(playerName) + "_", pal[K_BLACK]);
    text(350, 500, taxiType == 0 ? "Taxi: Yellow" : "Taxi: Red", pal[K_WHITE]);
    text(320, 440, "Type a name, then press Enter", pal[K_LTGRAY]);
}

void drawScoresScreen() 
{
    drawMenuBackground();
    text(400, 680, "TOP 5 SCORES", pal[K_SKY]);
    for (int i = 0; i < 5; i++) 
    {
        int y = 600 - i * 55;
        string line = Num2Str(i + 1) + ".  ";
        if (i < hsCount) 
        {
            line += string(hsName[i]) + "  -  " + Num2Str(hsScore[i]);
            text(340, y, line, pal[K_WHITE]);
        } 
        else 
        {
            line += "---";
            text(340, y, line, pal[K_DIM]);
        }
    }
    if (hsCount == 0) 
    {
        text(340, 300, "No scores yet - go play!", pal[K_LTGRAY]);
    }
    text(340, 250, "Press any key to go back", pal[K_LTGRAY]);
}

void drawGameOver() 
{
    drawMenuBackground();
    text(420, 650, "TIME'S UP!", pal[K_WHITE]);
    if (resultWin) 
    {
        text(420, 590, "YOU WIN!", pal[K_LIME]);
    }
    else 
    {
        text(400, 590, "YOU LOSE - TRY AGAIN", pal[K_TOMATO]);
    }
    text(380, 520, string(playerName) + " scored " + Num2Str(score), pal[K_GOLD]);
    text(370, 470, "Deliveries: " + Num2Str(delivered), pal[K_WHITE]);
    text(350, 380, "Press Enter for the main menu", pal[K_LTGRAY]);
}

void GameDisplay() 
{
    if (state == ST_PLAY) 
    {
        glClearColor(0.45, 0.45, 0.45, 1.0);
    }
    else     
    {
        glClearColor(0.05, 0.08, 0.18, 1.0);
    }
    glClear(GL_COLOR_BUFFER_BIT);

    if (state == ST_MENU)
    {        
        drawMainMenu();
    }
    else if (state == ST_COLOR)
    {
          drawColorMenu();
    }
    else if (state == ST_NAME)
    {   
        drawNameScreen();
    }
    else if (state == ST_PLAY)
    {   
        drawPlay();
    }
    else if (state == ST_SCORES)
    { 
        drawScoresScreen();
    }
    else if (state == ST_OVER)
    {   
        drawGameOver();
    }

    glutSwapBuffers();
}


//Day 4 | Muazzam |
//Automatic driving (BFS) and first drawing functions
//====================================================

int passable(int r, int c, int mode) 
{
    if (!isRoad(r, c)) 
    {
        return 0;
    }
    if (obsAt(r, c) >= 0 || pasAt(r, c) >= 0) 
    {
        return 0;
    }
    if (mode == 1 && carAt(r, c) >= 0) 
    {
        return 0;
    }
    return 1;
}

// Returns the direction of the first step of the shortest path to
// the current goal, or -1 if there is none.
int autoDir(int mode) 
{
    int total = BOARD * BOARD;
    int* dist  = new int[total];
    int* par   = new int[total];
    int* queue = new int[total];
    for (int i = 0; i < total; i++) 
    {
        dist[i] = -1; par[i] = -1;
    }

    int start = taxiR * BOARD + taxiC;
    int head = 0, tail = 0;
    dist[start] = 0;
    queue[tail++] = start;
    while (head < tail) 
    {
        int cur = queue[head++];
        int r = cur / BOARD, c = cur % BOARD;
        for (int d = 0; d < 4; d++) 
        {
            int nr = r + dR[d], nc = c + dC[d];
            if (passable(nr, nc, mode) && dist[nr * BOARD + nc] < 0) 
            {
                dist[nr * BOARD + nc] = dist[cur] + 1;
                par[nr * BOARD + nc] = cur;
                queue[tail++] = nr * BOARD + nc;
            }
        }
    }

    // choose the goal cell
    int best = -1;
    if (carrying) 
    {
        if (dist[destR * BOARD + destC] >= 0) best = destR * BOARD + destC;
    } 
    else 
    {
        int bestDist = 1000000;
        for (int i = 0; i < pasCount; i++)
        {
            for (int d = 0; d < 4; d++) 
            {
                int nr = pasR[i] + dR[d], nc = pasC[i] + dC[d];
                if (inside(nr, nc) && dist[nr * BOARD + nc] >= 0 && dist[nr * BOARD + nc] < bestDist) 
                {
                    bestDist = dist[nr * BOARD + nc];
                    best = nr * BOARD + nc;
                }
            }
        }    
    }

    int dir = -1;
    if (best >= 0 && best != start) 
    {
        int cur = best;
        while (par[cur] != start) cur = par[cur];   // walk back to first step
        int r = cur / BOARD, c = cur % BOARD;
        for (int d = 0; d < 4; d++)
        {
            if (taxiR + dR[d] == r && taxiC + dC[d] == c) 
            {
                dir = d;
            }
        }
    }

    delete[] dist;
    delete[] par;
    delete[] queue;
    return dir;
}

void autoStep() 
{
    // pick up / drop off automatically when in position
    if (carrying) 
    {
        if (taxiR == destR && taxiC == destC) 
        { 
            doSpace(); 
            return; 
        }
    } 
    else 
    {
        for (int i = 0; i < pasCount; i++)
        {
            if (manhattan(pasR[i], pasC[i], taxiR, taxiC) == 1) 
            {
                doSpace();
                return;
            }
        }
    }
    int d = autoDir(1);
    if (d < 0) 
    {
        d = autoDir(2);
    }
    if (d >= 0 && carAt(taxiR + dR[d], taxiC + dC[d]) < 0)
    {
        tryMoveTaxi(d);
    }
}


// ================================
//  DRAWING
// ================================
void SetCanvasSize(int width, int height) 
{
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, width, 0, height, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

// pixel position of a board cell (row 0 is at the top)
int cellX(int c) 
{ 
    return c * CELL; 
}
int cellY(int r) 
{ 
    return (BOARD - 1 - r) * CELL; 
}

// Car drawn from a rectangle and two circles. k is a scale factor
// (1.0 = one board cell).
void drawVehicle(float x, float y, float* body, int isTaxi, float k) 
{
    DrawRectangle((int)(x + 3 * k), (int)(y + 7 * k), (int)(34 * k), (int)(14 * k), body);
    DrawRectangle((int)(x + 9 * k), (int)(y + 21 * k), (int)(22 * k), (int)(9 * k), body);
    DrawRectangle((int)(x + 11 * k), (int)(y + 22 * k), (int)(8 * k), (int)(6 * k), pal[K_SKY]);
    DrawRectangle((int)(x + 21 * k), (int)(y + 22 * k), (int)(8 * k), (int)(6 * k), pal[K_SKY]);
    DrawRectangle((int)(x + 34 * k), (int)(y + 13 * k), (int)(4 * k), (int)(4 * k), pal[K_WHITE]);
    DrawRectangle((int)(x + 3 * k), (int)(y + 13 * k), (int)(3 * k), (int)(4 * k), pal[K_DKRED]);
    DrawCircle(x + 11 * k, y + 7 * k, 5 * k, pal[K_BLACK]);
    DrawCircle(x + 29 * k, y + 7 * k, 5 * k, pal[K_BLACK]);
    DrawCircle(x + 11 * k, y + 7 * k, 2 * k, pal[K_GRAY]);
    DrawCircle(x + 29 * k, y + 7 * k, 2 * k, pal[K_GRAY]);
    if (isTaxi) 
    {
        DrawRectangle((int)(x + 14 * k), (int)(y + 30 * k), (int)(12 * k), (int)(5 * k), pal[K_WHITE]);
        DrawRectangle((int)(x + 3 * k), (int)(y + 17 * k), (int)(34 * k), (int)(2 * k), pal[K_BLACK]);
    }
}

void drawPerson(int x, int y) 
{
    DrawCircle(x + 20, y + 31, 4, pal[K_BLACK]);
    DrawLine(x + 20, y + 27, x + 20, y + 15, 3, pal[K_BLACK]);     // body
    DrawLine(x + 12, y + 22, x + 28, y + 22, 3, pal[K_BLACK]);     // arms
    DrawLine(x + 20, y + 15, x + 14, y + 6, 3, pal[K_BLACK]);      // legs
    DrawLine(x + 20, y + 15, x + 26, y + 6, 3, pal[K_BLACK]);
}

void drawTree(int x, int y) 
{
    DrawRectangle(x + 17, y + 4, 6, 14, pal[K_BROWN]);
    DrawCircle(x + 20, y + 24, 12, pal[K_FOREST]);
    DrawCircle(x + 14, y + 20, 7, pal[K_GREEN]);
    DrawCircle(x + 26, y + 21, 7, pal[K_GREEN]);
}

void drawBox(int x, int y) 
{
    DrawRectangle(x + 6, y + 6, 28, 26, pal[K_PERU]);
    DrawRectangle(x + 18, y + 6, 4, 26, pal[K_BROWN]);
    DrawRectangle(x + 6, y + 6, 28, 3, pal[K_BROWN]);
}

void drawBuilding(int x, int y, int r, int c) 
{
    DrawSquare(x, y, CELL, pal[K_BLACK]);
    for (int k = 0; k < 4; k++) 
    {
        int wx = x + 7 + (k % 2) * 17;
        int wy = y + 7 + (k / 2) * 17;
        int lit = ((r * 5 + c * 3 + k * 2) % 3 == 0);
        DrawSquare(wx, wy, 7, lit ? pal[K_GOLD] : pal[K_DIM]);
    }
}

void drawBoard() 
{
    for (int r = 0; r < BOARD; r++)
    {
        for (int c = 0; c < BOARD; c++) 
        {
            int x = cellX(c), y = cellY(r);
            if (grid[r][c] == 1) 
            {
                drawBuilding(x, y, r, c);
            } 
            else 
            {
                DrawSquare(x, y, CELL, pal[K_WHITE]);
                DrawSquare(x + 18, y + 18, 4, pal[K_GAINS]);   // road dot
            }
        }
    }    
}

// draws a line of text
void text(float x, float y, const string& s, float* col) 
{
    DrawString(x, y, s, col);
}

//day 5 | Muazzam |
//Input handling
//========================================
//  INPUT

// perform the menu item with number sel (0, 1, 2)
void menuActivate(int sel) 
{
    if (state == ST_MENU) 
    {
        if (sel == 0)      
        { 
            state = ST_COLOR; menuSel = 0; 
        }
        else if (sel == 1) 
        { 
            loadHighScores(); 
            state = ST_SCORES; 
        }
        else if (sel == 2) 
        { 
            freeGame(); 
            exit(0); 
        }
    }
    else if (state == ST_COLOR) 
    {
        if (sel == 0)      
        { 
            taxiType = 0; 
        }
        else if (sel == 1) 
        { 
            taxiType = 1; 
        }
        else               
        { 
            taxiType = rnd(2);        
        }
        nameLen = 0;
        playerName[0] = 0;
        state = ST_NAME;
    }
}

void NonPrintableKeys(int key, int x, int y) 
{
    if (state == ST_MENU || state == ST_COLOR) 
    {
        if (key == GLUT_KEY_UP)   
        {
            menuSel = (menuSel + 2) % 3;
        }
        if (key == GLUT_KEY_DOWN) 
        {
            menuSel = (menuSel + 1) % 3;
        }
    }
    else if (state == ST_PLAY) 
    {
        int d = -1;
        if (key == GLUT_KEY_UP)
        {         
            d = 0;
        }
        else if (key == GLUT_KEY_RIGHT)
        { 
            d = 1;
        }
        else if (key == GLUT_KEY_DOWN)
        {  
            d = 2;
        }
        else if (key == GLUT_KEY_LEFT)
        {  
            d = 3;
        }
        if (d >= 0) 
        { 
            heldDir = d; 
            tapDir = d; 
        }
    }
    else if (state == ST_SCORES)
    {
        state = ST_MENU;
    }
    glutPostRedisplay();
}

void NonPrintableKeysUp(int key, int x, int y) 
{
    int d = -1;
    if (key == GLUT_KEY_UP)
    {         
        d = 0;
    }
    else if (key == GLUT_KEY_RIGHT)
    { 
        d = 1;
    }
    else if (key == GLUT_KEY_DOWN)
    {  
        d = 2;
    }
    else if (key == GLUT_KEY_LEFT)
    {  
        d = 3;
    }
    if (d >= 0 && heldDir == d) 
    { 
        heldDir = -1;
    }
}

void PrintableKeys(unsigned char key, int x, int y) 
{

    if (state == ST_MENU || state == ST_COLOR) 
    {
        if (key == '1')
        {
            menuActivate(0);
        }
        else if (key == '2')
        { 
            menuActivate(1);
        }
        else if (key == '3')
        { 
            menuActivate(2);
        }
        else if (key == 13)
        { 
            menuActivate(menuSel);
        }
        else if (key == KEY_ESC) 
        {
            if (state == ST_MENU) 
            { 
                freeGame(); 
                exit(0); 
            }
            state = ST_MENU;
            menuSel = 0;
        }
    }
    else if (state == ST_NAME) 
    {
        if (key == KEY_ESC) 
        {
            state = ST_COLOR;
            menuSel = 0;
        }
        else if (key == 13) // Enter: Start Game
        {                        
            if (nameLen == 0) 
            {
                copyStr(playerName, "Player");
            }
            newGame();
        }
        else if (key == 8 || key == 127) //backspace
        {            
            if (nameLen > 0) 
            { 
                nameLen--; 
                playerName[nameLen] = 0; 
            }
        }
        else if (key >= 32 && key < 127 && nameLen < NAMELEN) 
        {
            playerName[nameLen] = (key == ' ') ? '_' : (char)key;
            nameLen++;
            playerName[nameLen] = 0;
        }
    }
    else if (state == ST_PLAY) 
    {
        if (key == KEY_ESC) 
        {
            state = ST_MENU;
            menuSel = 0;
        }
        else if (key == ' ' && !paused) 
        {
            doSpace();
        }
        else if (key == 'a' || key == 'A') 
        {
            autoMode = !autoMode;
            heldDir = tapDir = -1;
            setMsg(autoMode ? "Auto ON" : "Auto OFF");
        }
        else if (key == 'p' || key == 'P') 
        {
            paused = !paused;
        }
    }
    else if (state == ST_SCORES) 
    {
        state = ST_MENU;
        menuSel = 0;
    }
    else if (state == ST_OVER) 
    {
        if (key == 13 || key == KEY_ESC) 
        {
            state = ST_MENU;
            menuSel = 0;
        }
    }
    glutPostRedisplay();
}

// DAY 5 | Awais | 
// Timer and main function

void Timer(int unused) 
{
    int now = glutGet(GLUT_ELAPSED_TIME);
    int dt = now - lastRealMs;
    lastRealMs = now;
    if (dt < 0) 
    {
        dt = 0;
    }
    if (dt > 100) 
    {
        dt = 100;
    }

    if (state == ST_PLAY && !paused) 
    {
        gameMs += dt;
        if (gameMs >= GAME_MS) 
        {
            gameMs = GAME_MS;
            endGame();
        } 
        else 
        {
            // yellow taxi is faster than red taxi
            int taxiDelay = (taxiType == 0) ? 110 : 190;
            if (gameMs - lastTaxiMs >= taxiDelay) 
            {
                if (autoMode) 
                {
                    autoStep();
                    lastTaxiMs = gameMs;
                } 
                else 
                {
                    int d = (tapDir >= 0) ? tapDir : heldDir;
                    if (d >= 0) 
                    {
                        tapDir = -1;
                        tryMoveTaxi(d);
                        lastTaxiMs = gameMs;
                    }
                }
            }
            if (gameMs - lastCarMs >= carDelay) 
            {
                moveCars();
                lastCarMs = gameMs;
            }
        }
    }
    glutTimerFunc(20, Timer, 0);
    glutPostRedisplay();
}

// ============================================================
//  main
// ============================================================
int main(int argc, char* argv[]) 
{

    InitRandomizer();
    loadHighScores();

    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA);
    glutInitWindowPosition(50, 50);
    glutInitWindowSize(WIN_W, WIN_H);
    glutCreateWindow("Rush Hour - Department of Computing");
    SetCanvasSize(WIN_W, WIN_H);
    glutIgnoreKeyRepeat(1);                 // we track held keys ourselves

    glutDisplayFunc(GameDisplay);
    glutSpecialFunc(NonPrintableKeys);
    glutSpecialUpFunc(NonPrintableKeysUp);
    glutKeyboardFunc(PrintableKeys);
    lastRealMs = glutGet(GLUT_ELAPSED_TIME);
    glutTimerFunc(20, Timer, 0);

    glutMainLoop();

    freeGame();
    return 0;
}
