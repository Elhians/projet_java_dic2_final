/**
 * main.c — Programme de test interactif pour les polynomes
 *
 * Compilation :  gcc -Wall -o polynomes polynomes.c main.c -lm
 * Execution   :  ./polynomes
 */

#include "polynome.h"
#include <string.h>

/* lireLigne : affiche un prompt, lit une ligne de stdin dans input[],
   supprime le '\n' final et reinitialise pos a 0. */
static void lireLigne(const char *prompt) {
    printf("%s", prompt);
    fflush(stdout);
    if (fgets(input, sizeof(input), stdin) == NULL) {
        input[0] = '\0';
        return;
    }
    int len = (int) strlen(input);
    if (len > 0 && input[len - 1] == '\n') input[len - 1] = '\0';
    pos = 0;
}

int main(void) {
    POINTEUR a   = NULL;  /* polynome A saisi par l'utilisateur */
    POINTEUR b   = NULL;  /* polynome B saisi par l'utilisateur */
    POINTEUR res = NULL;  /* resultat de la derniere operation */
    POINTEUR r   = NULL;  /* reste de la division */
    char buf[16];
    int  choix;

    printf("=== Calculatrice de polynomes ===\n");
    printf("Format accepte : 3*X^2 - X + 5.0   (X en majuscule)\n\n");
    printf("Remarque : une erreur de syntaxe arrete le programme.\n\n");

    for (;;) {
        printf("----------- Menu -----------\n");
        printf(" 1.  Saisir le polynome A\n");
        printf(" 2.  Saisir le polynome B\n");
        printf(" 3.  Afficher A et B\n");
        printf(" 4.  Evaluer A en x\n");
        printf(" 5.  A + B\n");
        printf(" 6.  A - B\n");
        printf(" 7.  A * B\n");
        printf(" 8.  A / B  (quotient et reste)\n");
        printf(" 9.  A + B  (recursif)\n");
        printf(" 10. A - B  (recursif)\n");
        printf(" 11. Lancer le garbage collector\n");
        printf(" 0.  Quitter\n");
        printf("Choix : ");
        fflush(stdout);

        if (fgets(buf, sizeof(buf), stdin) == NULL) break;
        choix = atoi(buf);

        printf("\n");

        switch (choix) {

            case 0:
                printf("Au revoir.\n");
                return 0;

            case 1:
                /* parse A et enregistre dans polyUtile pour le GC */
                lireLigne("Entrez A : ");
                if (a != NULL) desenregistrerPoly(a);
                a = analyserPolynome();
                enregistrerPoly(a);
                printf("A = "); afficher(a);
                break;

            case 2:
                /* parse B et enregistre dans polyUtile pour le GC */
                lireLigne("Entrez B : ");
                if (b != NULL) desenregistrerPoly(b);
                b = analyserPolynome();
                enregistrerPoly(b);
                printf("B = "); afficher(b);
                break;

            case 3:
                printf("A = "); afficher(a);
                printf("B = "); afficher(b);
                break;

            case 4: {
                double x;
                printf("Valeur de x : ");
                fflush(stdout);
                if (scanf("%lf", &x) == 1) {
                    /* consommer le '\n' restant dans le buffer */
                    int ch;
                    while ((ch = getchar()) != '\n' && ch != EOF);
                    printf("A(%g) = %g\n", x, eval(a, x));
                } else {
                    printf("Valeur invalide.\n");
                    int ch;
                    while ((ch = getchar()) != '\n' && ch != EOF);
                }
                break;
            }

            case 5:
                res = plus(a, b);
                printf("A + B = "); afficher(res);
                break;

            case 6:
                res = moins(a, b);
                printf("A - B = "); afficher(res);
                break;

            case 7:
                res = fois(a, b);
                printf("A * B = "); afficher(res);
                break;

            case 8:
                if (b == NULL) {
                    printf("Saisissez d'abord B (diviseur).\n");
                    break;
                }
                res = quotient(a, b, &r);
                printf("Quotient = "); afficher(res);
                printf("Reste    = "); afficher(r);
                break;

            case 9:
                res = plus_recursif(a, b);
                printf("A + B (rec) = "); afficher(res);
                break;

            case 10:
                res = moins_recursif(a, b);
                printf("A - B (rec) = "); afficher(res);
                break;

            case 11:
                garbageCollect();
                break;

            default:
                printf("Choix invalide.\n");
                break;
        }

        printf("\n");
    }

    return 0;
}
