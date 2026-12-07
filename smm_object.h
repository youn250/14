#ifndef smm_object_h
#define smm_object_h

typedef enum {lecture, restaurant, laboratory, home, experiment, foodChance, festival, foodCard, festCard, gradeRecord} smmNode_e;
typedef enum {Aplus, Azero, Aminus, Bplus, Bzero, Bminus, Cplus, Czero, Cminus} smmGrade_e;
void *smmObj_genObject(char *name, int type, int credit, int energy, int grade);
char *smmObj_getObjectName(void *obj);
int smmObj_getObjectType(void *obj);
int smmObj_getObjectCredit(void *obj);
int smmObj_getObjectEnergy(void *obj);
int smmObj_getObjectGrade(void *obj);
char *smmObj_getNodeName(int type);
char *smmObj_getGradeName(int grade);
#endif
