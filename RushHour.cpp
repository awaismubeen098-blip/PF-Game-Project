// ============================================================
//  game.cpp  -  Rush Hour  (1 player taxi game)
//  Department of Computing
//
//  HOW TO BUILD AND RUN:
//    1. bash install-libraries.sh   (only needed once)
//    2. make
//    3. ./game
//
//  Only these concepts are used (as required by the project):
//    conditional statements, loops, functions, arrays, pointers,
//    dynamic memory allocation (new / delete) and file handling.
//  There are NO structs, classes, vectors or STL containers.
//
//  CONTROLS
//    Menus   : Up/Down + Enter, or press the number shown
//    Driving : Arrow keys
//    Space   : pick up a passenger (when next to one) / drop off
//    A       : toggle AUTO mode (taxi drives itself, BFS shortest path)
//    P       : pause          Esc : back to menu
// ============================================================
#include "util.h"
#include <iostream>
#include <fstream>
#include <iomanip>
#include <cstdio>
#include <cstdlib>
using namespace std;
// ============================================================
//  CONSTANTS
// ============================================================
const int BOARD    = 20;        // board is BOARD x BOARD cells
const int CELL     = 40;        // size of one cell in pixels
const int WIN_W    = 1020;
const int WIN_H    = 840;
const int PANEL_X  = BOARD * CELL;   // side panel starts here (x = 800)

const int MAXCARS  = 14;        // max number of other cars on the board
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
const int CAR_PALETTE[6] = { K_BLUE, K_LIMECAR, K_PURPLE,
                             K_TEAL, K_SLATE, K_DKGREEN };
