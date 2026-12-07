#include <time.h>
#include <string.h>
#include "smm_object.h"
#include "smm_database.h"
#include "smm_common.h"

#define BOARDFILEPATH "marbleBoardConfig.txt"
#define FOODFILEPATH "marbleFoodConfig.txt"
#define FESTFILEPATH "marbleFestivalConfig.txt"

static int board_nr, food_nr, festival_nr;
static int player_nr;
static int winner = -1;
static int lab = -1;

typedef struct {
    char name[MAX_CHARNAME];
    int position;
    int energy;
    int credit;
    int experimenting;
    int target;
} Player;
static Player *players;

/* Read one input line and remove the newline. */
static void readLine(char *s, int size)
{
    int i, c;
    if (fgets(s, size, stdin) == NULL) exit(0);
    i = strlen(s);
    if (i > 0 && s[i-1] == '\n') s[i-1] = '\0';
    else while ((c = getchar()) != '\n' && c != EOF) { }
}

static void addObject(int list, char *name, int type, int credit, int energy, int grade)
{
    void *obj = smmObj_genObject(name, type, credit, energy, grade);
    if (obj == NULL || smmdb_addTail(list, obj) != 0) {
        free(obj);
        printf("Memory allocation failed.\n");
        exit(1);
    }
}

void generatePlayers(int n, int initEnergy)
{
    int i;
    players = (Player *)malloc(n * sizeof(Player));
    if (players == NULL) exit(1);
    for (i = 0; i < n; i++) {
        do {
            printf("Player %d name: ", i+1);
            readLine(players[i].name, MAX_CHARNAME);
        } while (players[i].name[0] == '\0');
        players[i].position = 0;
        players[i].energy = initEnergy;
        players[i].credit = 0;
        players[i].experimenting = 0;
        players[i].target = 0;
    }
}

void printGrades(int player)
{
    int i, list = LISTNO_OFFSET_GRADE + player;
    void *obj;
    printf("\n%s - Grade history\n", players[player].name);
    if (smmdb_len(list) == 0) printf("No lectures yet.\n");
    for (i = 0; i < smmdb_len(list); i++) {
        obj = smmdb_getData(list, i);
        printf("%s : %d credits, %s\n", smmObj_getObjectName(obj),
            smmObj_getObjectCredit(obj), smmObj_getGradeName(smmObj_getObjectGrade(obj)));
    }
}

void *findGrade(int player, char *lectureName)
{
    int i, list = LISTNO_OFFSET_GRADE + player;
    void *obj;
    for (i = 0; i < smmdb_len(list); i++) {
        obj = smmdb_getData(list, i);
        if (strcmp(smmObj_getObjectName(obj), lectureName) == 0) return obj;
    }
    return NULL;
}

smmGrade_e takeLecture(int player, char *lectureName, int credit)
{
    int grade = rand() % 9;
    addObject(LISTNO_OFFSET_GRADE + player, lectureName, gradeRecord, credit, 0, grade);
    players[player].credit += credit;
    return (smmGrade_e)grade;
}

void printPlayerStatus(void)
{
    int i;
    void *obj;
    printf("\n========== Player status ==========\n");
    for (i = 0; i < player_nr; i++) {
        obj = smmdb_getData(LISTNO_NODE, players[i].position);
        printf("%s | %s | Experiment: %s | Credit: %d | Energy: %d\n",
            players[i].name, smmObj_getObjectName(obj),
            players[i].experimenting ? "Yes" : "No", players[i].credit, players[i].energy);
    }
}

int rolldie(int player)
{
    char input[200];
    int die;
    do {
        printf("Press Enter to roll a die (g: grade history): ");
        readLine(input, sizeof(input));
        if (strcmp(input, "g") == 0) printGrades(player);
    } while (strcmp(input, "g") == 0);
    die = rand() % MAX_DIE + 1;
    printf("Dice: %d\n", die);
    return die;
}

void goForward(int player, int step)
{
    int i;
    void *obj;
    for (i = 0; i < step; i++) {
        players[player].position = (players[player].position + 1) % board_nr;
        obj = smmdb_getData(LISTNO_NODE, players[player].position);
        printf(" -> %s\n", smmObj_getObjectName(obj));
        if (smmObj_getObjectType(obj) == home) {
            players[player].energy += smmObj_getObjectEnergy(obj);
            printf("Home: energy +%d\n", smmObj_getObjectEnergy(obj));
            if (players[player].credit >= GRADUATE_CREDIT) {
                winner = player;
                return;
            }
        }
    }
}

void actionNode(int player)
{
    void *obj = smmdb_getData(LISTNO_NODE, players[player].position);
    char *name = smmObj_getObjectName(obj);
    int type = smmObj_getObjectType(obj);
    int credit = smmObj_getObjectCredit(obj);
    int energy = smmObj_getObjectEnergy(obj);
    char input[200];
    smmGrade_e grade;
    printf("Arrival: %s (%s)\n", name, smmObj_getNodeName(type));
    switch (type) {
    case lecture:
        if (findGrade(player, name) != NULL) printf("Already taken.\n");
        else if (players[player].energy < energy) printf("Not enough energy.\n");
        else {
            do {
                printf("Take lecture? (y/n): ");
                readLine(input, sizeof(input));
            } while (strcmp(input, "y") != 0 && strcmp(input, "n") != 0);
            if (strcmp(input, "y") == 0) {
                players[player].energy -= energy;
                grade = takeLecture(player, name, credit);
                printf("Credit +%d, energy -%d, grade %s\n", credit, energy, smmObj_getGradeName(grade));
            } else printf("Lecture dropped.\n");
        }
        break;
    case restaurant:
        players[player].energy += energy;
        printf("Energy change: %d\n", energy);
        break;
    case experiment:
        players[player].experimenting = 1;
        players[player].target = rand() % MAX_DIE + 1;
        players[player].position = lab;
        obj = smmdb_getData(LISTNO_NODE, lab);
        printf("Move to %s. Experiment target: %d\n", smmObj_getObjectName(obj), players[player].target);
        break;
    case foodChance:
        obj = smmdb_getData(LISTNO_FOODCARD, rand() % food_nr);
        energy = smmObj_getObjectEnergy(obj);
        players[player].energy += energy;
        printf("Food: %s, energy change: %d\n", smmObj_getObjectName(obj), energy);
        break;
    case festival:
        obj = smmdb_getData(LISTNO_FESTCARD, rand() % festival_nr);
        printf("Mission: %s\n", smmObj_getObjectName(obj));
        printf("Complete the mission and press Enter: ");
        readLine(input, sizeof(input));
        break;
    default:
        break;
    }
}

int main(void)
{
    FILE *fp;
    char name[MAX_CHARNAME], input[200], extra;
    int type, credit, energy, i, player = 0, die, result;
    void *obj;
    srand(time(NULL));

    fp = fopen(BOARDFILEPATH, "r");
    if (fp == NULL) { printf("Cannot open %s\n", BOARDFILEPATH); return 1; }
    while ((result = fscanf(fp, "%199s %d %d %d", name, &type, &credit, &energy)) == 4) {
        if (type < 0 || type > 6 || (board_nr == 0 && type != home)) {
            printf("Invalid board configuration.\n"); fclose(fp); return 1;
        }
        if (type == laboratory && lab == -1) lab = board_nr;
        addObject(LISTNO_NODE, name, type, credit, energy, 0);
        board_nr++;
    }
    fclose(fp);
    if (result != EOF || board_nr == 0) { printf("Invalid board file.\n"); return 1; }
    for (i = 0; i < board_nr; i++) {
        obj = smmdb_getData(LISTNO_NODE, i);
        if (smmObj_getObjectType(obj) == experiment && lab == -1) {
            printf("Laboratory is missing.\n"); return 1;
        }
    }
    printf("Total number of board nodes: %d\n", board_nr);

    fp = fopen(FOODFILEPATH, "r");
    if (fp == NULL) { printf("Cannot open %s\n", FOODFILEPATH); return 1; }
    while ((result = fscanf(fp, "%199s %d", name, &energy)) == 2) {
        addObject(LISTNO_FOODCARD, name, foodCard, 0, energy, 0);
        food_nr++;
    }
    fclose(fp);
    if (result != EOF || food_nr == 0) { printf("Invalid food file.\n"); return 1; }
    printf("Total number of food cards: %d\n", food_nr);

    fp = fopen(FESTFILEPATH, "r");
    if (fp == NULL) fp = fopen("marbleFestConfig.txt", "r");
    if (fp == NULL) { printf("Cannot open festival file.\n"); return 1; }
    while (fscanf(fp, "%199s", name) == 1) {
        addObject(LISTNO_FESTCARD, name, festCard, 0, 0, 0);
        festival_nr++;
    }
    fclose(fp);
    if (festival_nr == 0) { printf("Invalid festival file.\n"); return 1; }
    printf("Total number of festival cards: %d\n", festival_nr);

    do {
        printf("Number of players (1-%d): ", MAX_PLAYER);
        readLine(input, sizeof(input));
        if (sscanf(input, "%d %c", &player_nr, &extra) != 1) player_nr = 0;
    } while (player_nr < 1 || player_nr > MAX_PLAYER);
    obj = smmdb_getData(LISTNO_NODE, 0);
    generatePlayers(player_nr, smmObj_getObjectEnergy(obj));

    while (winner == -1) {
        printPlayerStatus();
        printf("\n%s's turn\n", players[player].name);
        die = rolldie(player);
        if (players[player].experimenting) {
            obj = smmdb_getData(LISTNO_NODE, players[player].position);
            energy = smmObj_getObjectEnergy(obj);
            players[player].energy -= energy;
            printf("Experiment target: %d, energy -%d\n", players[player].target, energy);
            if (die >= players[player].target) {
                players[player].experimenting = 0;
                printf("Experiment succeeded.\n");
            } else printf("Experiment failed. Stay in laboratory.\n");
        } else {
            goForward(player, die);
            if (winner == -1) actionNode(player);
        }
        player = (player + 1) % player_nr;
    }
    printf("\nCongratulations! %s graduated with %d credits.\n", players[winner].name, players[winner].credit);
    printGrades(winner);
    free(players);
    return 0;
}
