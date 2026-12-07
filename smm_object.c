#include "smm_common.h"
#include <string.h>

/* Object structure is used only in this file. */
typedef struct {
    char name[MAX_CHARNAME];
    int type;
    int credit;
    int energy;
    int grade;
} smmObject_t;

static char smmNodeName[7][20] = {
    "Lecture", "Restaurant", "Laboratory", "Home", "Experiment", "Food chance", "Festival"
};
static char smmGradeName[9][3] = {
    "A+", "A0", "A-", "B+", "B0", "B-", "C+", "C0", "C-"
};

void *smmObj_genObject(char *name, int type, int credit, int energy, int grade)
{
    smmObject_t *p = (smmObject_t *)malloc(sizeof(smmObject_t));
    if (p == NULL) return NULL;
    strcpy(p->name, name);
    p->type = type;
    p->credit = credit;
    p->energy = energy;
    p->grade = grade;
    return (void *)p;
}
char *smmObj_getObjectName(void *obj) { return ((smmObject_t *)obj)->name; }
int smmObj_getObjectType(void *obj) { return ((smmObject_t *)obj)->type; }
int smmObj_getObjectCredit(void *obj) { return ((smmObject_t *)obj)->credit; }
int smmObj_getObjectEnergy(void *obj) { return ((smmObject_t *)obj)->energy; }
int smmObj_getObjectGrade(void *obj) { return ((smmObject_t *)obj)->grade; }
char *smmObj_getNodeName(int type) { return smmNodeName[type]; }
char *smmObj_getGradeName(int grade) { return smmGradeName[grade]; }
