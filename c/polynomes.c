/**
 * polynomes.c  —  Manipulation de polynomes a une variable
 * Regroupe en un seul fichier les questions Q1 a Q8 du mini-projet :
 *   Q1  : analyseur syntaxique
 *   Q2  : codage en memoire (liste chainee, ordre d'apparition)
 *   Q3  : affichage
 *   Q4  : codage par degre decroissant  (analyserPolynome utilise inserer())
 *   Q5  : evaluation
 *   Q6  : plus, moins, fois, quotient
 *   Q7  : garbage collector mark & sweep
 *   Q8  : versions recursives de plus et moins
 *
 * Compilation :  gcc -Wall -o polynomes polynomes.c -lm
 * Execution   :  ./polynomes
 */

#include "polynome.h"
#include <math.h>
#include <ctype.h>

//VARIABLES GLOBALES

/* Buffer de lecture et position du curseur pour l'analyseur */
char input[1000];
int  pos = 0;

/* --- Garbage collector (Q7) --- */

/* tete de la liste generale : chaque nouveau maillon y est enfile au moment
   de son allocation via nouveauMaillon(). */
POINTEUR tousLesMaillons = NULL;

/* Tableau des polynomes a proteger lors du prochain cycle GC.
   Un polynome non enregistre ici sera considere comme inutile. */
#define MAX_POLY_UTILES 100
POINTEUR polyUtile[MAX_POLY_UTILES];
int      nbPolyUtiles = 0;


/* 
   UTILITAIRES DU PARSEUR  (Q1)
    */

/* Retourne le caractere courant sans avancer */
char courant(void) {
    return input[pos];
}

/* Avance d'un caractere (s'arrete sur '\0') */
void avancer(void) {
    if (input[pos] != '\0') pos++;
}

/* Passe les espaces et tabulations */
void ignorer_espaces(void) {
    while (courant() == ' ' || courant() == '\t') avancer();
}

/* Affiche un message d'erreur syntaxique et arrete le programme */
void erreur(const char *msg) {
    printf("ERREUR DE SYNTAXE : %s\n", msg);
    exit(1);
}

/* Retourne 1 si c est un chiffre decimal, 0 sinon */
int estChiffre(char c) {
    return (c >= '0' && c <= '9');
}


/* 
   EXTRACTEURS — lisent et retournent une valeur (Q2 / Q4)
    */

/* lireNaturel : lit un entier naturel depuis input[pos...] et le retourne.
   Precondition : courant() est un chiffre. */
unsigned int lireNaturel(void) {
    if (!estChiffre(courant())) erreur("Naturel attendu");
    unsigned int val = 0;
    while (estChiffre(courant())) {
        val = val * 10 + (courant() - '0');
        avancer();
    }
    return val;
}

/* lireNombre : lit un nombre reel (partie entiere + partie decimale optionnelle).
   Exemple : "3.14" retourne 3.14 */
double lireNombre(void) {
    double val = (double) lireNaturel();
    if (courant() == '.') {
        avancer();
        double frac = 0.0, div = 10.0;
        while (estChiffre(courant())) {
            frac += (courant() - '0') / div;
            div  *= 10.0;
            avancer();
        }
        val += frac;
    }
    return val;
}

/* lireXpuissance : lit 'X' puis '^' naturel (optionnel).
   Retourne l'exposant : 1 si juste 'X', sinon la valeur lue. */
unsigned int lireXpuissance(void) {
    if (courant() != 'X') erreur("'X' attendu");
    avancer();
    if (courant() == '^') {
        avancer();
        return lireNaturel();
    }
    return 1;
}

/* analyserMonome : analyse un monome et remplit *coeff et *exp.
   signe : +1 ou -1 applique au coefficient.
   Retourne 1 si un monome a ete reconnu, 0 sinon.
   
   monome → nombre '*' xpuissance | xpuissance | nombre */
int analyserMonome(int signe, double *coeff, unsigned int *exp) {
    ignorer_espaces();

    if (estChiffre(courant())) {
        /* Cas : nombre seul ou nombre * X^n */
        *coeff = lireNombre();
        if (courant() == '*') {
            avancer();
            *exp = lireXpuissance();
        } else {
            *exp = 0;  /* monome constant */
        }
    } else if (courant() == 'X') {
        /* Cas : X ou X^n (coefficient implicite = 1) */
        *coeff = 1.0;
        *exp   = lireXpuissance();
    } else {
        return 0;
    }

    *coeff *= signe;
    return 1;
}


/* 
   ALLOCATION TRACEE PAR LE GC  (Q7)
    */

/* nouveauMaillon : alloue un maillon et l'insere en tete de tousLesMaillons.
   Toute creation de maillon doit passer par cette fonction pour que
   le garbage collector puisse retrouver et liberer la memoire inutile. */
POINTEUR nouveauMaillon(double coeff, unsigned int expo) {
    POINTEUR m = (POINTEUR) malloc(sizeof(polynome));
    if (m == NULL) { fprintf(stderr, "Erreur malloc\n"); exit(1); }
    m->m.coefficient = coeff;
    m->m.exposant    = expo;
    m->suivant       = NULL;
    m->utile         = 0;
    m->general       = tousLesMaillons;  /* enfile dans la liste generale */
    tousLesMaillons  = m;
    return m;
}


/* 
   INSERTION TRIEE PAR DEGRE DECROISSANT  (Q4)
    */

/* inserer : insere le monome (coeff * X^expo) dans le polynome poly
   en maintenant l'ordre decroissant des exposants.
   Si un monome de meme exposant existe deja, les coefficients sont
   additionnes (et le noeud est retire si la somme vaut zero).
   Retourne la nouvelle tete de liste. */
POINTEUR inserer(POINTEUR poly, double coeff, unsigned int expo) {
    if (coeff == 0.0) return poly;

    /* Insertion en tete : liste vide ou exposant plus grand que la tete */
    POINTEUR m = nouveauMaillon(coeff, expo);
    if (poly == NULL || expo > poly->m.exposant) {
        m->suivant = poly;
        return m;
    }

    /* Parcourir jusqu'a trouver la bonne position */
    POINTEUR cur = poly;
    while (cur->suivant != NULL && cur->suivant->m.exposant > expo)
        cur = cur->suivant;

    /* Meme exposant : fusionner */
    if (cur->suivant != NULL && cur->suivant->m.exposant == expo) {
        cur->suivant->m.coefficient += coeff;
        if (cur->suivant->m.coefficient == 0.0)
            cur->suivant = cur->suivant->suivant;  /* supprimer le noeud nul */
        return poly;
    }

    /* Insertion a la bonne position */
    m->suivant   = cur->suivant;
    cur->suivant = m;
    return poly;
}


/* 
   ANALYSEUR PRINCIPAL  (Q4 — retourne la liste triee)
    */

/* analyserPolynome : analyse la chaine input[pos...] selon la grammaire :
   polynome → [ '-' ] monome { ( '+' | '-' ) monome }
   Construit et retourne la liste chainee triee par exposant decroissant.
   Arrete le programme sur toute erreur syntaxique. */
POINTEUR analyserPolynome(void) {
    POINTEUR liste = NULL;
    int signe = 1;
    double coeff;
    unsigned int exp;

    ignorer_espaces();

    /* Signe optionnel devant le premier monome */
    if (courant() == '-') { signe = -1; avancer(); }
    ignorer_espaces();

    /* Premier monome obligatoire */
    if (!analyserMonome(signe, &coeff, &exp)) erreur("Monome invalide");
    liste = inserer(liste, coeff, exp);
    ignorer_espaces();

    /* Monomes suivants separes par '+' ou '-' */
    while (courant() == '+' || courant() == '-') {
        signe = (courant() == '+') ? 1 : -1;
        avancer();
        ignorer_espaces();
        if (!analyserMonome(signe, &coeff, &exp)) erreur("Monome invalide");
        liste = inserer(liste, coeff, exp);
        ignorer_espaces();
    }

    /* Verification qu'on a consomme toute la chaine */
    if (courant() != '\0') erreur("Caractere inattendu en fin de chaine");
    return liste;
}


/* 
   AFFICHAGE  (Q3)
    */

/* afficher_monome : affiche un seul monome sous forme lisible */
static void afficher_monome(double c, unsigned int e) {
    if (e == 0) {
        printf("%g", c);              /* constante */
    } else if (e == 1) {
        if      (c ==  1.0) printf("X");
        else if (c == -1.0) printf("-X");
        else                printf("%g*X", c);
    } else {
        if      (c ==  1.0) printf("X^%u", e);
        else if (c == -1.0) printf("-X^%u", e);
        else                printf("%g*X^%u", c, e);
    }
}

/* afficher_signe : affiche le signe de separation entre deux monomes */
static void afficher_signe(double c) {
    if (c >= 0.0) printf(" + ");
    else          printf(" - ");
}

/* afficher : parcourt la liste et affiche le polynome complet.
   Le polynome nul est affiche "0". */
void afficher(POINTEUR p) {
    if (p == NULL) { printf("0\n"); return; }

    afficher_monome(p->m.coefficient, p->m.exposant);
    p = p->suivant;

    while (p != NULL) {
        double       c = p->m.coefficient;
        unsigned int e = p->m.exposant;
        afficher_signe(c);
        /* afficher_monome prend la valeur absolue du coefficient :
           le signe est deja gere par afficher_signe */
        afficher_monome((c < 0.0) ? -c : c, e);
        p = p->suivant;
    }
    printf("\n");
}


/* 
   EVALUATION  (Q5)
    */

/* eval : calcule et retourne la valeur du polynome p en x.
   Utilise la formule directe : somme des coeff * x^exposant */
double eval(POINTEUR p, double x) {
    double somme = 0.0;
    while (p != NULL) {
        somme += p->m.coefficient * pow(x, p->m.exposant);
        p = p->suivant;
    }
    return somme;
}


/* 
   OPERATIONS ARITHMETIQUES  (Q6)
   Les polynomes en entree sont supposes tries par degre decroissant.
   Ces fonctions allouent librement avec malloc et ne liberent pas
   les maillons inutiles (conformement a Q6 : "ne pas s'occuper
   de la restitution"). Le GC de Q7 s'en chargera.
    */

/* plus : retourne un nouveau polynome egal a a + b */
POINTEUR plus(POINTEUR a, POINTEUR b) {
    POINTEUR res   = NULL;
    POINTEUR queue = NULL;

    while (a != NULL && b != NULL) {
        POINTEUR n = (POINTEUR) malloc(sizeof(polynome));
        n->suivant = NULL;

        if (a->m.exposant > b->m.exposant) {
            /* le monome de a a le plus grand degre */
            n->m = a->m;
            a = a->suivant;

        } else if (a->m.exposant < b->m.exposant) {
            /* le monome de b a le plus grand degre */
            n->m = b->m;
            b = b->suivant;

        } else {
            /* meme exposant : additionner les coefficients */
            double somme = a->m.coefficient + b->m.coefficient;
            if (somme == 0.0) {
                /* les termes s'annulent, on jette le noeud */
                free(n);
                a = a->suivant;
                b = b->suivant;
                continue;
            }
            // la somme des coef des monomes de meme degre va etre stocke au niveau du polynome n
            n->m.coefficient = somme;
            // l'exposant du polynome n sera le meme que les exposants des monomes qui ont permis de faire la somme
            n->m.exposant    = a->m.exposant;
            a = a->suivant;
            b = b->suivant;
        }

        if (res == NULL) res = n;
        else queue->suivant = n; /* va relier le nouveau noeud a la liste */
        queue = n;               /* se place sur le dernier noeud */
    }

// 4*X^3 + 2*X^2 + 3*X + 1 +
//5*X^4 + 6*X^3 + 7*X^2 =>B
//5*X^4 + 10 * X^3  +9 * X^2

    /* recopier les monomes restants (une des deux listes est epuisee) */
    POINTEUR reste = (a != NULL) ? a : b;
    while (reste != NULL) {
        POINTEUR n = (POINTEUR) malloc(sizeof(polynome));
        n->m       = reste->m;   /* copier coefficient + exposant */
        n->suivant = NULL;
        if (res == NULL) res            = n;
        else             queue->suivant = n;
        queue = n;
        reste = reste->suivant;
    }

    return res;
}

/* moins : retourne un nouveau polynome egal a a - b */
POINTEUR moins(POINTEUR a, POINTEUR b) {
    POINTEUR res   = NULL;
    POINTEUR queue = NULL;

    while (a != NULL && b != NULL) {
        POINTEUR n = (POINTEUR) malloc(sizeof(polynome));
        n->suivant = NULL;

        if (a->m.exposant > b->m.exposant) {
            /* le monome de a a le plus grand degre, on le prend tel quel */
            n->m = a->m;
            a = a->suivant;

        } else if (a->m.exposant < b->m.exposant) {
            /* le monome de b a le plus grand degre :
               on inverse son coefficient car on soustrait b */
            n->m.coefficient = -(b->m.coefficient);
            n->m.exposant    = b->m.exposant;
            b = b->suivant;

        } else {
            /* meme exposant : on soustrait les coefficients */
            double diff = a->m.coefficient - b->m.coefficient;
            if (diff == 0.0) {
                /* les termes s'annulent, on jette le noeud */
                free(n);
                a = a->suivant;
                b = b->suivant;
                continue;
            }
            n->m.coefficient = diff;
            n->m.exposant    = a->m.exposant;
            a = a->suivant;
            b = b->suivant;
        }

        if (res == NULL) res = n;
        else queue->suivant = n;
        queue = n;
    }

    /* recopier les monomes restants de a tels quels */
    while (a != NULL) {
        POINTEUR n = (POINTEUR) malloc(sizeof(polynome));
        n->m       = a->m;
        n->suivant = NULL;
        if (res == NULL) res            = n;
        else             queue->suivant = n;
        queue = n;
        a = a->suivant;
    }

/*
a= x^2 + 2*x
b=3*x^3 + 4*x + 7
a - b = -3*x^3  + 4*x^2 - 2*x -7
*/
    /* recopier les monomes restants de b en inversant leur coefficient */
    while (b != NULL) {
        POINTEUR n           = (POINTEUR) malloc(sizeof(polynome));
        n->m.coefficient = -(b->m.coefficient);
        n->m.exposant    = b->m.exposant;
        n->suivant       = NULL;
        if (res == NULL) res            = n;
        else             queue->suivant = n;
        queue = n;
        b = b->suivant;
    }

    return res;
}

/* fois : retourne un nouveau polynome egal a a * b.
   
   Pour chaque monome de a :
     1. on multiplie tous les monomes de b par ce monome
        -> on obtient une petite liste intermediaire
     2. on additionne cette liste au resultat avec plus()

   Ex : (2*X^2 + 3) * (X + 1)
     tour 1 : 2*X^2 * (X + 1) = 2*X^3 + 2*X^2   -> res = 2*X^3 + 2*X^2
     tour 2 : 3     * (X + 1) = 3*X   + 3        -> res = 2*X^3 + 2*X^2 + 3*X + 3 */
POINTEUR fois(POINTEUR a, POINTEUR b) {
    POINTEUR res = NULL;

    for (POINTEUR i = a; i != NULL; i = i->suivant) {

        /* construire la liste intermediaire : monome i * chaque monome de b */
        POINTEUR inter = NULL;
        POINTEUR queue = NULL;

        for (POINTEUR j = b; j != NULL; j = j->suivant) {
            POINTEUR n           = (POINTEUR) malloc(sizeof(polynome));
            n->m.coefficient = i->m.coefficient * j->m.coefficient; /* produit des coefficients */
            n->m.exposant    = i->m.exposant + j->m.exposant;        /* somme des exposants */
            n->suivant       = NULL;
            if (inter == NULL) inter = n;
            else queue->suivant = n;
            queue = n;
        }

        /* additionner la liste intermediaire au resultat */
        POINTEUR nouveau_res = plus(res, inter);
        free(res);   /* l'ancien resultat n'est plus utile */
        res = nouveau_res;
    }

    return res;
}

/* quotient : division euclidienne de a par b.
   Remplit *reste avec le reste et retourne le quotient.
   Algorithme : tant que deg(rem) >= deg(b),
     1. prendre le terme dominant de rem
     2. le diviser par le terme dominant de b -> prochain terme du quotient
     3. soustraire (ce terme * b) de rem */
POINTEUR quotient(POINTEUR a, POINTEUR b, POINTEUR *reste) {
    POINTEUR q     = NULL;
    POINTEUR queue = NULL;

    /* copie de a dans rem pour ne pas modifier a */
    POINTEUR rem  = NULL;
    POINTEUR qrem = NULL;
    for (POINTEUR t = a; t != NULL; t = t->suivant) {
        POINTEUR n = (POINTEUR) malloc(sizeof(polynome));
        n->m       = t->m;
        n->suivant = NULL;
        if (rem == NULL) rem = n;
        else qrem->suivant = n;
        qrem = n;
    }

    while (rem != NULL && rem->m.exposant >= b->m.exposant) {

        /* etape 1 : prochain terme du quotient */
        double       c = rem->m.coefficient / b->m.coefficient;
        unsigned int e = rem->m.exposant    - b->m.exposant;

        /* etape 2 : ajouter ce terme au quotient */
        POINTEUR terme       = (POINTEUR) malloc(sizeof(polynome));
        terme->m.coefficient = c;
        terme->m.exposant    = e;
        terme->suivant       = NULL;
        if (q == NULL) q = terme;
        else queue->suivant = terme;
        queue = terme;

        /* etape 3 : rem = rem - (terme * b) */
        polynome  mono    = {{c, e}, NULL, NULL, 0};  /* monome temporaire sur la pile */
        POINTEUR  produit = fois(&mono, b);
        POINTEUR  nouveau = moins(rem, produit);
        free(rem);
        rem = nouveau;
    }

    /* rem est maintenant le reste final */
    *reste = rem;
    return q;
}


/* 
   GARBAGE COLLECTOR  (Q7)  —  algorithme Mark & Sweep
    */

/* enregistrerPoly : signale au GC que ce polynome est encore utile.
   Un polynome non enregistre sera libere lors du prochain garbageCollect(). */
void enregistrerPoly(POINTEUR p) {
    if (nbPolyUtiles < MAX_POLY_UTILES)
        polyUtile[nbPolyUtiles++] = p;
}

/* desenregistrerPoly : retire le polynome de la liste de protection.
   A partir de ce moment, ses maillons peuvent etre liberes par le GC. */
void desenregistrerPoly(POINTEUR p) {
    for (int i = 0; i < nbPolyUtiles; i++) {
        if (polyUtile[i] == p) {
            polyUtile[i] = polyUtile[--nbPolyUtiles];  /* compactage */
            return;
        }
    }
}

/* marquer : passe 1 du GC — met utile=1 sur tous les maillons
   accessibles depuis le polynome p (via suivant). */
static void marquer(POINTEUR p) {
    while (p != NULL) {
        p->utile = 1;
        p = p->suivant;
    }
}

/* balayer : passe 2 du GC — parcourt tousLesMaillons (via general).
   Libere les maillons non marques et remet utile=0 sur les autres. */
static void balayer(void) {
    POINTEUR *lien = &tousLesMaillons;
    int liberes = 0;
    while (*lien != NULL) {
        POINTEUR m = *lien;
        if (m->utile == 0) {
            /* non marque : personne ne l'utilise, on le libere */
            *lien = m->general;
            free(m);
            liberes++;
        } else {
            /* marque : on efface la marque pour le prochain cycle */
            m->utile = 0;
            lien = &(m->general);
        }
    }
    printf("[GC] %d maillon(s) libere(s)\n", liberes);
}

/* garbageCollect : declenche un cycle complet mark & sweep. */
void garbageCollect(void) {
    printf("[GC] Demarrage...\n");
    for (int i = 0; i < nbPolyUtiles; i++)
        marquer(polyUtile[i]);
    balayer();
    printf("[GC] Termine.\n");
}


/* 
   VERSIONS RECURSIVES DE PLUS ET MOINS  (Q8)
   Les polynomes doivent etre tries par exposant decroissant.
   Ces fonctions utilisent nouveauMaillon() : les noeuds crees
   sont donc traces par le GC.
    */

/* copier : retourne une copie independante du polynome p */
POINTEUR copier(POINTEUR p) {
    if (p == NULL) return NULL;
    POINTEUR m    = nouveauMaillon(p->m.coefficient, p->m.exposant);
    m->suivant    = copier(p->suivant);
    return m;
}

/* plus_recursif : retourne a + b (version recursive).
   
   Cas de base :
     a == NULL  ->  il ne reste que b, on le copie et on s'arrete
     b == NULL  ->  il ne reste que a, on le copie et on s'arrete

   Cas recursifs (on compare les tetes) :
     expo(a) > expo(b)  ->  monome de a en tete, on recurse sur a->suivant et b
     expo(b) > expo(a)  ->  monome de b en tete, on recurse sur a et b->suivant
     expo egaux         ->  on additionne les coefficients, on recurse sur les deux suivants */
POINTEUR plus_recursif(POINTEUR a, POINTEUR b) {
    if (a == NULL) return copier(b);
    if (b == NULL) return copier(a);

    POINTEUR res;

    if (a->m.exposant > b->m.exposant) {
        res          = nouveauMaillon(a->m.coefficient, a->m.exposant);
        res->suivant = plus_recursif(a->suivant, b);

    } else if (b->m.exposant > a->m.exposant) {
        res          = nouveauMaillon(b->m.coefficient, b->m.exposant);
        res->suivant = plus_recursif(a, b->suivant);

    } else {
        double somme = a->m.coefficient + b->m.coefficient;
        if (somme == 0.0) {
            /* les termes s'annulent : pas de noeud cree pour ce degre */
            res = plus_recursif(a->suivant, b->suivant);
        } else {
            res          = nouveauMaillon(somme, a->m.exposant);
            res->suivant = plus_recursif(a->suivant, b->suivant);
        }
    }
    return res;
}

/* moins_recursif : retourne a - b (version recursive).
   Meme logique que plus_recursif, avec deux differences :
     - un monome de b qui apparait seul a son coefficient inverse
     - quand les exposants sont egaux, on soustrait au lieu d'additionner */
POINTEUR moins_recursif(POINTEUR a, POINTEUR b) {
    if (a == NULL) {
        if (b == NULL) return NULL;
        /* il ne reste que des monomes de b : les inverser */
        POINTEUR res  = nouveauMaillon(-(b->m.coefficient), b->m.exposant);
        res->suivant  = moins_recursif(NULL, b->suivant);
        return res;
    }
    if (b == NULL) return copier(a);

    POINTEUR res;

    if (a->m.exposant > b->m.exposant) {
        res          = nouveauMaillon(a->m.coefficient, a->m.exposant);
        res->suivant = moins_recursif(a->suivant, b);

    } else if (b->m.exposant > a->m.exposant) {
        res          = nouveauMaillon(-(b->m.coefficient), b->m.exposant);
        res->suivant = moins_recursif(a, b->suivant);

    } else {
        double diff = a->m.coefficient - b->m.coefficient;
        if (diff == 0.0) {
            res = moins_recursif(a->suivant, b->suivant);
        } else {
            res          = nouveauMaillon(diff, a->m.exposant);
            res->suivant = moins_recursif(a->suivant, b->suivant);
        }
    }
    return res;
}


/* FIN — voir main.c pour le programme de test interactif. */
