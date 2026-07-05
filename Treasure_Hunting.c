#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>

/* Dimensions */
#define ROWS          15
#define COLS          15

#define MAX_PLAYERS    3

/* Tile counts */
#define NUM_WALLS     30
#define NUM_TREASURES 12
#define NUM_HEALTH     5
#define NUM_KEYS       3
#define NUM_DOORS      3
#define NUM_TRAPS     10

/* Stats */
#define MAX_HP          100
#define TREASURE_SCORE   10
#define HEALTH_RESTORE   20
#define TRAP_DAMAGE      20

/* Turn input */
#define MAX_MOVES        4

/* Event log */
#define LOG_SIZE       100
#define LOG_DISPLAY      5
#define LOG_ENTRY_LEN  120

/* Files */
#define SAVE_FILE  "savegame.dat"
#define LOG_FILE   "gamelog.txt"

 
typedef struct {
    char  name[50];
    int   x, y;              /* Rows and Columns */
    int   score;
    int   health;
    int   keys;              /* keys inventory*/
    char  symbol;            


    int   movesMade;
    int   treasuresFound;
    int   trapsTriggered;
    int   damageTaken;
    int   healthPacksUsed;
    int   keysCollected;
    int   doorsUnlocked;
} Player;


char map[ROWS][COLS];


int hiddenTrap[ROWS][COLS];


Player players[MAX_PLAYERS];

/* Number of players at start*/
int playerCount = 0;


int roundCounter = 0;


char eventLog[LOG_SIZE][LOG_ENTRY_LEN];
int  logHead  = 0; 
int  logCount = 0;   /* total entries */


/* SECTION 4 – EVENT LOG  (Part B) */

void addLog(int round, const char *message)
{
    int idx = (logHead + logCount) % LOG_SIZE;
    snprintf(eventLog[idx], LOG_ENTRY_LEN, "[R%d] %s", round, message);

    if (logCount < LOG_SIZE) {
        logCount++;
    } else {
        
        logHead = (logHead + 1) % LOG_SIZE;
    }
}

void printRecentLog(void)
{
    printf("Recent Events \n");
    if (logCount == 0) {
        printf("  (no events yet)\n");
        return;
    }
    int start = (logCount < LOG_DISPLAY) ? 0 : logCount - LOG_DISPLAY;
    for (int i = start; i < logCount; i++) {
        int idx = (logHead + i) % LOG_SIZE;
        printf("  %s\n", eventLog[idx]);
    }
}


void saveLog(void)
{
    FILE *f = fopen(LOG_FILE, "w");
    if (!f) {
        printf("Warning: could not write event log to %s.\n", LOG_FILE);
        return;
    }
    for (int i = 0; i < logCount; i++) {
        int idx = (logHead + i) % LOG_SIZE;
        fprintf(f, "%s\n", eventLog[idx]);
    }
    fclose(f);
    printf("Event log saved to %s\n", LOG_FILE);
}


/* SECTION 5 – MAP INITIALISATION */


static int isEmpty(int r, int c)
{
    return map[r][c] == ' ' && hiddenTrap[r][c] == 0;
}


static void randomEmptyCell(int *r, int *c)
{
    int row, col;
    do {
        row = 1 + rand() % (ROWS - 2);
        col = 1 + rand() % (COLS - 2);
    } while (!isEmpty(row, col));
    *r = row;
    *c = col;
}

/* placeWalls */
void placeWalls(void)
{
    int placed = 0;
    while (placed < NUM_WALLS) {
        int r, c;
        randomEmptyCell(&r, &c);
        map[r][c] = '#';
        placed++;
    }
}

/* placeTreasures */
void placeTreasures(void)
{
    int placed = 0;
    while (placed < NUM_TREASURES) {
        int r, c;
        randomEmptyCell(&r, &c);
        map[r][c] = 'T';
        placed++;
    }
}


void placeTraps(void)
{
    int placed = 0;
    while (placed < NUM_TRAPS) {
        int r = 1 + rand() % (ROWS - 2);
        int c = 1 + rand() % (COLS - 2);
        /* Place only on truly empty tiles */
        if (map[r][c] == ' ' && hiddenTrap[r][c] == 0) {
            hiddenTrap[r][c] = 1;
            placed++;
        }
    }
}

/* placeHealthPacks */
void placeHealthPacks(void)
{
    int placed = 0;
    while (placed < NUM_HEALTH) {
        int r, c;
        randomEmptyCell(&r, &c);
        map[r][c] = 'H';
        placed++;
    }
}

/* placeKeys */
void placeKeys(void)
{
    int placed = 0;
    while (placed < NUM_KEYS) {
        int r, c;
        randomEmptyCell(&r, &c);
        map[r][c] = 'K';
        placed++;
    }
}

/* placeDoors */
void placeDoors(void)
{
    int placed = 0;
    while (placed < NUM_DOORS) {
        int r, c;
        randomEmptyCell(&r, &c);
        map[r][c] = 'D';
        placed++;
    }
}

/* placePlayers */
void placePlayers(void)
{
    for (int i = 0; i < playerCount; i++) {
        int r, c;
        randomEmptyCell(&r, &c);
        players[i].x    = r;
        players[i].y    = c;
        map[r][c]       = players[i].symbol;
    }
}


void initializeMap(void)
{
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            map[r][c]        = ' ';
            hiddenTrap[r][c] = 0;
        }
    }

    /* Border walls */
    for (int r = 0; r < ROWS; r++) {
        map[r][0]        = '#';
        map[r][COLS - 1] = '#';
    }
    for (int c = 0; c < COLS; c++) {
        map[0][c]        = '#';
        map[ROWS - 1][c] = '#';
    }

    placeWalls();
    placeTreasures();
    placeTraps();       /* traps AFTER treasures so they never overlap */
    placeHealthPacks();
    placeKeys();
    placeDoors();
    placePlayers();
}


/* SECTION 6 – MAP DISPLAY */


void printMap(void)
{
    printf("\n");
    printf("=======================================================\n");
    printf("        Quest for the Lost Treasure  |  Round %d\n", roundCounter);
    printf("=======================================================\n\n");

    /* Grid */
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            printf("%c ", map[r][c]);
        }
        printf("\n");
    }

    /* Player HUD */
    printf("\n Player Status \n");
    for (int i = 0; i < playerCount; i++) {
        if (players[i].health > 0) {
            printf("  Player %c [%-15s]  HP: %3d  Score: %4d  Keys: %d  Pos:(%2d,%2d)\n",
                   players[i].symbol, players[i].name,
                   players[i].health, players[i].score,
                   players[i].keys,   players[i].x, players[i].y);
        } else {
            printf("  Player %c [%-15s]   ELIMINATED \n",
                   players[i].symbol, players[i].name);
        }
    }
    printf("\n");

    printRecentLog();
    printf("\n");
}


/* SECTION 7 – MOVEMENT & TILE INTERACTION */

int isValidMove(int x, int y)
{
    if (x < 0 || x >= ROWS || y < 0 || y >= COLS) return 0;
    if (map[x][y] == '#')                          return 0;
    return 1;
}


void processTile(int index)
{
    int   x = players[index].x;
    int   y = players[index].y;
    char  logMsg[100];

    /* Hidden Trap */
    if (hiddenTrap[x][y]) {
        players[index].health      -= TRAP_DAMAGE;
        players[index].damageTaken += TRAP_DAMAGE;
        players[index].trapsTriggered++;
        hiddenTrap[x][y] = 0; /* trap removed */

        if (players[index].health < 0) players[index].health = 0;

        printf("  >> Player %c triggered a TRAP!  -%d HP  (HP now: %d)\n",
               players[index].symbol, TRAP_DAMAGE, players[index].health);

        snprintf(logMsg, sizeof(logMsg),
                 "Player %c hit a trap at (%d,%d). HP: %d.",
                 players[index].symbol, x, y, players[index].health);
        addLog(roundCounter, logMsg);
    }

    /*Treasure */
    if (map[x][y] == 'T') {
        players[index].score += TREASURE_SCORE;
        players[index].treasuresFound++;
        map[x][y] = ' ';                            

        printf("  >> Player %c collected TREASURE!  +%d score  (Score: %d)\n",
               players[index].symbol, TREASURE_SCORE, players[index].score);

        snprintf(logMsg, sizeof(logMsg),
                 "Player %c collected treasure at (%d,%d). Score: %d.",
                 players[index].symbol, x, y, players[index].score);
        addLog(roundCounter, logMsg);
    }

    /* Health Pack */
    if (map[x][y] == 'H') {
        players[index].health += HEALTH_RESTORE;
        players[index].healthPacksUsed++;
        if (players[index].health > MAX_HP) players[index].health = MAX_HP;
        map[x][y] = ' ';                           

        printf("  >> Player %c used a HEALTH PACK!  +%d HP  (HP now: %d)\n",
               players[index].symbol, HEALTH_RESTORE, players[index].health);

        snprintf(logMsg, sizeof(logMsg),
                 "Player %c used health pack at (%d,%d). HP: %d.",
                 players[index].symbol, x, y, players[index].health);
        addLog(roundCounter, logMsg);
    }

    /* Key */
    if (map[x][y] == 'K') {
        players[index].keys++;
        players[index].keysCollected++;
        map[x][y] = ' ';                      

        printf("  >> Player %c picked up a KEY!  (Keys held: %d)\n",
               players[index].symbol, players[index].keys);

        snprintf(logMsg, sizeof(logMsg),
                 "Player %c picked up key at (%d,%d). Keys: %d.",
                 players[index].symbol, x, y, players[index].keys);
        addLog(roundCounter, logMsg);
    }
}


void movePlayer(int index)
{
    if (players[index].health <= 0) return;

    char moveStr[16];  
    char logMsg[100];

    printf("Player %c [%s] – enter moves (up to %d, W/A/S/D): ",
           players[index].symbol, players[index].name, MAX_MOVES);
    fflush(stdout);

    if (scanf("%15s", moveStr) != 1) {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF);
        return;
    }
    
    {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF);
    }

    int len = (int)strlen(moveStr);

    if (len > MAX_MOVES) {
        printf("  >> Input too long (%d chars)! Turn cancelled.\n", len);
        snprintf(logMsg, sizeof(logMsg),
                 "Player %c entered too many chars. Turn cancelled.",
                 players[index].symbol);
        addLog(roundCounter, logMsg);
        return;
    }

    /* Remove player symbol from current map cell */
    map[players[index].x][players[index].y] = ' ';

    /* Process each sub-move */
    for (int i = 0; i < len; i++) {
        char move = (char)toupper((unsigned char)moveStr[i]);
        int  newX = players[index].x;
        int  newY = players[index].y;

       
        if      (move == 'W') newX--;
        else if (move == 'S') newX++;
        else if (move == 'A') newY--;
        else if (move == 'D') newY++;
        else {
            printf("  >> Invalid character '%c' – skipped.\n", moveStr[i]);
            continue;
        }

        /* Out-of-bounds or wall */
        if (!isValidMove(newX, newY)) {
            printf("  >> Move '%c' blocked (wall or boundary).\n", move);
            continue;
        }

        /* Locked Door */
        if (map[newX][newY] == 'D') {
            if (players[index].keys < 1) {
                printf("  >> Move '%c' blocked (locked door – no key).\n", move);
                continue;
            }
            players[index].keys--;
            players[index].doorsUnlocked++;
            map[newX][newY] = ' ';            
            printf("  >> Player %c unlocked a DOOR!  (Keys remaining: %d)\n",
                   players[index].symbol, players[index].keys);
            snprintf(logMsg, sizeof(logMsg),
                     "Player %c unlocked door at (%d,%d). Keys left: %d.",
                     players[index].symbol, newX, newY, players[index].keys);
            addLog(roundCounter, logMsg);
        }

        
        int occupied = 0;
        for (int j = 0; j < playerCount; j++) {
            if (j != index && players[j].health > 0 &&
                players[j].x == newX && players[j].y == newY) {
                occupied = 1;
                break;
            }
        }
        if (occupied) {
            printf("  >> Move '%c' blocked (another player is there).\n", move);
            continue;
        }

        /* Commit the step */
        players[index].x = newX;
        players[index].y = newY;
        players[index].movesMade++;

        /* Tile effects */
        processTile(index);

        /* Check elimination after a trap */
        if (players[index].health <= 0) {
            printf("  >> Player %c has been ELIMINATED!\n", players[index].symbol);
            snprintf(logMsg, sizeof(logMsg),
                     "Player %c was eliminated at (%d,%d).",
                     players[index].symbol, newX, newY);
            addLog(roundCounter, logMsg);
            break;  
        }
    }

    
    if (players[index].health > 0) {
        map[players[index].x][players[index].y] = players[index].symbol;
    }
}


/* SECTION 8 – GAME-STATE QUERIES */

/* remainingTreasures */
int remainingTreasures(void)
{
    int count = 0;
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++)
            if (map[r][c] == 'T') count++;
    return count;
}


int allEliminated(void)
{
    for (int i = 0; i < playerCount; i++)
        if (players[i].health > 0) return 0;
    return 1;
}


/* SECTION 9 – SAVE & LOAD */

void saveGame(void)
{
    FILE *f = fopen(SAVE_FILE, "wb");
    if (!f) {
        printf("Error: could not open %s for writing.\n", SAVE_FILE);
        return;
    }

    fwrite(&playerCount,  sizeof(int),    1,           f);
    fwrite(&roundCounter, sizeof(int),    1,           f);
    fwrite(players,       sizeof(Player), MAX_PLAYERS, f);
    fwrite(map,           sizeof(map),    1,           f);
    fwrite(hiddenTrap,    sizeof(hiddenTrap), 1,       f);
    fwrite(&logHead,      sizeof(int),    1,           f);
    fwrite(&logCount,     sizeof(int),    1,           f);
    fwrite(eventLog,      sizeof(eventLog), 1,         f);

    fclose(f);
    printf("Game saved to %s\n", SAVE_FILE);
}

int loadGame(void)
{
    FILE *f = fopen(SAVE_FILE, "rb");
    if (!f) {
        printf("No save file found. Starting a new game.\n");
        return 0;
    }

    int ok = 1;
    ok &= (fread(&playerCount,  sizeof(int),    1,           f) == 1);
    ok &= (fread(&roundCounter, sizeof(int),    1,           f) == 1);
    ok &= (fread(players,       sizeof(Player), MAX_PLAYERS, f) == MAX_PLAYERS);
    ok &= (fread(map,           sizeof(map),    1,           f) == 1);
    ok &= (fread(hiddenTrap,    sizeof(hiddenTrap), 1,       f) == 1);
    ok &= (fread(&logHead,      sizeof(int),    1,           f) == 1);
    ok &= (fread(&logCount,     sizeof(int),    1,           f) == 1);
    ok &= (fread(eventLog,      sizeof(eventLog), 1,         f) == 1);

    fclose(f);

    if (!ok || playerCount < 1 || playerCount > MAX_PLAYERS) {
        printf("Save file is corrupt or invalid. Starting a new game.\n");
        return 0;
    }

    printf("Game loaded from %s  (resuming at round %d)\n",
           SAVE_FILE, roundCounter);
    return 1;
}


/* SECTION 10 – END-OF-GAME: SCORES, LEADERBOARD & STATISTICS */


void showStats(void)
{
    printf("\n Player Statistics \n");
    printf("%-18s %6s %7s %5s %6s %6s %4s %5s\n",
           "Player", "Moves", "Treasr", "Traps", "Dmg", "HPack", "Keys", "Doors");
    printf("%-18s %6s %7s %5s %6s %6s %4s %5s\n",
           "──────────────────", "──────", "───────",
           "─────", "──────", "──────", "────", "─────");

    for (int i = 0; i < playerCount; i++) {
        printf("%-18s %6d %7d %5d %6d %6d %4d %5d\n",
               players[i].name,
               players[i].movesMade,
               players[i].treasuresFound,
               players[i].trapsTriggered,
               players[i].damageTaken,
               players[i].healthPacksUsed,
               players[i].keysCollected,
               players[i].doorsUnlocked);
    }
}

void showScores(void)
{
    printf("\n GAME OVER \n\n");

   
    for (int i = 0; i < playerCount; i++) {
        if (players[i].health > 0) {
            int bonus = players[i].health / 2;
            players[i].score += bonus;
            printf("Player %c [%s] receives HP bonus: +%d  (Final score: %d)\n",
                   players[i].symbol, players[i].name, bonus, players[i].score);
        }
    }

    
    for (int i = 0; i < playerCount - 1; i++) {
        for (int j = 0; j < playerCount - 1 - i; j++) {
            if (players[j].score < players[j + 1].score) {
                Player tmp      = players[j];
                players[j]      = players[j + 1];
                players[j + 1]  = tmp;
            }
        }
    }

    /* Leaderboard */
    printf("\n LEADERBOARD \n");
    for (int i = 0; i < playerCount; i++) {
        printf("  %d.  Player %c  [%-15s]  Score: %4d%s\n",
               i + 1,
               players[i].symbol,
               players[i].name,
               players[i].score,
               players[i].health <= 0 ? "  (eliminated)" : "");
    }

    /* Winner / tie detection */
    if (playerCount == 1) {
        printf("\nSolo run complete!  Final score: %d\n", players[0].score);
    } else if (players[0].score == players[1].score) {
        printf("\n*** TIE! ***  Players share the top score of %d.\n",
               players[0].score);
    } else {
        printf("\n*** WINNER:  Player %c  [%s]  with %d points! ***\n",
               players[0].symbol, players[0].name, players[0].score);
    }

    showStats();
}


/* SECTION 11 – PLAYER SETUP */


void setupPlayers(void)
{
    /* Player count */
    printf("Enter number of players (1-3): ");
    while (scanf("%d", &playerCount) != 1 ||
           playerCount < 1 || playerCount > MAX_PLAYERS)
    {
        printf("Invalid input. Please enter 1, 2, or 3: ");
        
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF);
    }
    {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF);
    }

    /* Initialise each player */
    for (int i = 0; i < playerCount; i++) {
        printf("Enter name for Player %d: ", i + 1);
        fgets(players[i].name, 50, stdin);

        /* Strip trailing newline */
        int len = (int)strlen(players[i].name);
        if (len > 0 && players[i].name[len - 1] == '\n')
            players[i].name[len - 1] = '\0';

        /* Starting statistics */
        players[i].score   = 0;
        players[i].health  = MAX_HP;
        players[i].keys    = 0;
        players[i].symbol  = (char)('1' + i);
        players[i].x       = 0;
        players[i].y       = 0;

        players[i].movesMade       = 0;
        players[i].treasuresFound  = 0;
        players[i].trapsTriggered  = 0;
        players[i].damageTaken     = 0;
        players[i].healthPacksUsed = 0;
        players[i].keysCollected   = 0;
        players[i].doorsUnlocked   = 0;
    }
}


/* SECTION 12 – GAME LOOP */

void gameLoop(void)
{
    while (1) {
        roundCounter++;
        printf("\n ROUND %d \n",
               roundCounter);
        printMap();

        for (int i = 0; i < playerCount; i++) {
            if (players[i].health <= 0) {
                printf("Player %c [%s] is eliminated – skipping.\n",
                       players[i].symbol, players[i].name);
                continue;
            }

            movePlayer(i);

         
            if (remainingTreasures() == 0) {
                printf("\n*** All %d treasures have been collected! "
                       "Game over! ***\n", NUM_TREASURES);
                showScores();
                saveLog();
                return;
            }
            if (allEliminated()) {
                printf("\n*** All players have been eliminated! "
                       "Game over! ***\n");
                showScores();
                saveLog();
                return;
            }
        }

        /* Final after the first round */
        if (remainingTreasures() == 0) {
            printf("\n All %d treasures have been collected! "
                   "Game over! \n", NUM_TREASURES);
            showScores();
            saveLog();
            return;
        }
        if (allEliminated()) {
            printf("\n All players have been eliminated! Game over! \n");
            showScores();
            saveLog();
            return;
        }

       
        printf("Save game? (y/n): ");
        fflush(stdout);
        char ch;
        if (scanf(" %c", &ch) == 1 && tolower((unsigned char)ch) == 'y') {
            saveGame();
        }
        {
            int c2;
            while ((c2 = getchar()) != '\n' && c2 != EOF);
        }
    }
}


/* SECTION 13 – MAIN MENU & ENTRY POINT */

static void printBanner(void)
{
    printf("*************************************************************\n");
    printf("*                                                           *\n");
    printf("*         QUEST FOR THE LOST TREASURE                      *\n");
    printf("*         SE1012 Programming Methodology  |  2026          *\n");
    printf("*                                                           *\n");
    printf("*  Symbols:  T=Treasure  H=Health  K=Key  D=Door  #=Wall  *\n");
    printf("*            (traps are invisible!)                         *\n");
    printf("*                                                           *\n");
    printf("*************************************************************\n\n");
}

int main(void)
{
    srand((unsigned int)time(NULL));
    printBanner();

    /* Main menu */
    printf("1. New Game\n");
    printf("2. Load Game\n");
    printf("Choice: ");
    fflush(stdout);

    int choice = 1;
    if (scanf("%d", &choice) != 1) choice = 1;
    {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF);
    }

    if (choice == 2) {
        if (!loadGame()) {
            /* Load failed */
            setupPlayers();
            initializeMap();
        }
       
    } else {
        setupPlayers();
        initializeMap();
    }

    gameLoop();
    return 0;
}

