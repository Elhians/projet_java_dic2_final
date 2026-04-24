#ifndef POLYNOME_H
#define POLYNOME_H

#include <stdio.h>
#include <stdlib.h>

typedef struct monome   monome;
typedef struct polynome polynome;

struct monome {
    double       coefficient;
    unsigned int exposant;
};

/* 
   Les deux champs general et utile sont reserves au garbage collector :
     - general chaine tous les noeuds alloues depuis le debut du programme.
     - utile sert de marqueur pendant le ramasse-miettes (1 = vivant, 0 = mort). */
struct polynome {
    monome    m;
    polynome *suivant;
    polynome *general;
    int       utile;
};

typedef polynome *POINTEUR;

/*
   PROTOTYPES  —  toutes les fonctions definies dans polynomes.c
 */

/* --- Parseur (Q1 / Q2 / Q4) --- */
char         courant(void);
void         avancer(void);
void         ignorer_espaces(void);
void         erreur(const char *msg);
int          estChiffre(char c);
unsigned int lireNaturel(void);
double       lireNombre(void);
unsigned int lireXpuissance(void);
int          analyserMonome(int signe, double *coeff, unsigned int *exp);
POINTEUR     analyserPolynome(void);   /* retourne la tete de la liste triee */

/* --- Allocation tracee par le GC (Q7) --- */
POINTEUR nouveauMaillon(double coeff, unsigned int expo);

/* --- Insertion triee par exposant decroissant (Q4) --- */
POINTEUR inserer(POINTEUR poly, double coeff, unsigned int expo);

/* --- Affichage (Q3) --- */
void afficher(POINTEUR p);

/* --- Evaluation (Q5) --- */
double eval(POINTEUR p, double x);

/* --- Operations arithmetiques (Q6) --- */
POINTEUR plus(POINTEUR a, POINTEUR b);
POINTEUR moins(POINTEUR a, POINTEUR b);
POINTEUR fois(POINTEUR a, POINTEUR b);
POINTEUR quotient(POINTEUR a, POINTEUR b, POINTEUR *reste);

/* --- Garbage collector (Q7) --- */
void enregistrerPoly(POINTEUR p);
void desenregistrerPoly(POINTEUR p);
void garbageCollect(void);

/* --- Versions recursives de + et - (Q8) --- */
POINTEUR copier(POINTEUR p);
POINTEUR plus_recursif(POINTEUR a, POINTEUR b);
POINTEUR moins_recursif(POINTEUR a, POINTEUR b);

/* extern pour definir Variables globales partagees entre polynomes.c et main.c */
extern char input[1000];  /* buffer de la chaine a analyser */
extern int  pos;          /* position courante du curseur dans input */

#endif /* POLYNOME_H */
