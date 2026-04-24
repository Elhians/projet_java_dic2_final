/**
 * Polynomes.java  —  Manipulation de polynomes a une variable
 * Regroupe en un seul fichier les questions Q1 a Q8 du mini-projet :
 *   Q1  : analyseur syntaxique
 *   Q2  : codage en memoire (liste chainee, ordre d'apparition)
 *   Q3  : affichage
 *   Q4  : codage par degre decroissant  (analyserPolynome utilise inserer())
 *   Q5  : evaluation
 *   Q6  : plus, moins, fois, quotient
 *   Q8  : versions recursives de plus et moins
 *
 * Note : Java dispose deja d'un ramasse-miettes natif (JVM GC).
 *        Le mecanisme Mark & Sweep manuel de Q7 n'est pas reproduit ici.
 *
 * Compilation :  javac Polynomes.java
 * Execution   :  java  Polynomes
 */
public class Polynomes {

    /* 
       STRUCTURE DE DONNEES
       Un noeud represente un monome : coefficient * X^exposant.
       Le polynome nul est represente par null.
        */
    static class Noeud {
        double coefficient;
        int    exposant;
        Noeud  suivant;

        Noeud(double coefficient, int exposant) {
            this.coefficient = coefficient;
            this.exposant    = exposant;
            this.suivant     = null;
        }
    }


    /* 
       VARIABLES GLOBALES DU PARSEUR
        */

    /* Chaine en cours d'analyse et position du curseur */
    static String input = "";
    static int    pos   = 0;


    /* 
       UTILITAIRES DU PARSEUR  (Q1)
        */

    /* Retourne le caractere courant sans avancer ('\0' en fin de chaine) */
    static char courant() {
        if (pos >= input.length()) return '\0';
        return input.charAt(pos);
    }

    /* Avance d'un caractere (s'arrete sur la fin de chaine) */
    static void avancer() {
        if (pos < input.length()) pos++;
    }

    /* Passe les espaces et tabulations */
    static void ignorerEspaces() {
        while (courant() == ' ' || courant() == '\t') avancer();
    }

    /* Affiche un message d'erreur syntaxique et arrete le programme */
    static void erreur(String msg) {
        System.out.println("ERREUR DE SYNTAXE : " + msg);
        System.exit(1);
    }

    /* Retourne true si c est un chiffre decimal */
    static boolean estChiffre(char c) {
        return c >= '0' && c <= '9';
    }


    /* 
       EXTRACTEURS  (Q2 / Q4)
        */

    /* lireNaturel : lit un entier naturel depuis input[pos...] et le retourne */
    static int lireNaturel() {
        if (!estChiffre(courant())) erreur("Naturel attendu");
        int val = 0;
        while (estChiffre(courant())) {
            val = val * 10 + (courant() - '0');
            avancer();
        }
        return val;
    }

    /* lireNombre : lit un reel (partie entiere + partie decimale optionnelle) */
    static double lireNombre() {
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
    static int lireXpuissance() {
        if (courant() != 'X') erreur("'X' attendu");
        avancer();
        if (courant() == '^') {
            avancer();
            return lireNaturel();
        }
        return 1;
    }

    /* analyserMonome : analyse un monome et remplit coeff[0] et exp[0].
       signe : +1 ou -1 applique au coefficient.
       Retourne true si un monome a ete reconnu, false sinon.
       
       monome -> nombre '*' xpuissance | xpuissance | nombre */
    static boolean analyserMonome(int signe, double[] coeff, int[] exp) {
        ignorerEspaces();

        if (estChiffre(courant())) {
            /* Cas : nombre seul ou nombre * X^n */
            coeff[0] = lireNombre();
            if (courant() == '*') {
                avancer();
                exp[0] = lireXpuissance();
            } else {
                exp[0] = 0;  /* monome constant */
            }
        } else if (courant() == 'X') {
            /* Cas : X ou X^n (coefficient implicite = 1) */
            coeff[0] = 1.0;
            exp[0]   = lireXpuissance();
        } else {
            return false;
        }

        coeff[0] *= signe;
        return true;
    }


    /* 
       INSERTION TRIEE PAR DEGRE DECROISSANT  (Q4)
        */

    /* inserer : insere le monome (coeff * X^exp) dans le polynome poly
       en maintenant l'ordre decroissant des exposants.
       Si un monome de meme exposant existe deja, les coefficients sont
       additionnes (et le noeud est retire si la somme vaut zero).
       Retourne la nouvelle tete de liste. */
    static Noeud inserer(Noeud poly, double coeff, int exp) {
        if (coeff == 0.0) return poly;

        Noeud n = new Noeud(coeff, exp);

        /* Insertion en tete : liste vide ou exposant plus grand que la tete */
        if (poly == null || exp > poly.exposant) {
            n.suivant = poly;
            return n;
        }

        /* Parcourir jusqu'a trouver la bonne position */
        Noeud cur = poly;
        while (cur.suivant != null && cur.suivant.exposant > exp)
            cur = cur.suivant;

        /* Meme exposant : fusionner */
        if (cur.suivant != null && cur.suivant.exposant == exp) {
            cur.suivant.coefficient += coeff;
            if (cur.suivant.coefficient == 0.0)
                cur.suivant = cur.suivant.suivant;  /* supprimer le noeud nul */
            return poly;
        }

        /* Insertion a la bonne position */
        n.suivant   = cur.suivant;
        cur.suivant = n;
        return poly;
    }


    /* 
       ANALYSEUR PRINCIPAL  (Q4 — retourne la liste triee)
        */

    /* analyserPolynome : analyse input selon la grammaire :
       polynome -> [ '-' ] monome { ( '+' | '-' ) monome }
       Construit et retourne la liste triee par exposant decroissant.
       Arrete le programme sur toute erreur syntaxique. */
    static Noeud analyserPolynome() {
        Noeud liste = null;
        int signe = 1;
        double[] coeff = {0.0};
        int[]    exp   = {0};

        ignorerEspaces();

        /* Signe optionnel devant le premier monome */
        if (courant() == '-') { signe = -1; avancer(); }
        ignorerEspaces();

        /* Premier monome obligatoire */
        if (!analyserMonome(signe, coeff, exp)) erreur("Monome invalide");
        liste = inserer(liste, coeff[0], exp[0]);
        ignorerEspaces();

        /* Monomes suivants separes par '+' ou '-' */
        while (courant() == '+' || courant() == '-') {
            signe = (courant() == '+') ? 1 : -1;
            avancer();
            ignorerEspaces();
            coeff[0] = 0.0; exp[0] = 0;
            if (!analyserMonome(signe, coeff, exp)) erreur("Monome invalide");
            liste = inserer(liste, coeff[0], exp[0]);
            ignorerEspaces();
        }

        /* Verification qu'on a consomme toute la chaine */
        if (courant() != '\0') erreur("Caractere inattendu en fin de chaine");
        return liste;
    }


    /* 
       AFFICHAGE  (Q3)
        */

    /* helper : formater un double sans .0 inutile (ex: 3.0 -> "3", 3.5 -> "3.5") */
    static String formatCoeff(double c) {
        if (c == (long) c) return String.valueOf((long) c);
        return String.valueOf(c);
    }

    /* afficherMonome : affiche un seul monome sous forme lisible */
    static void afficherMonome(double c, int e) {
        if (e == 0) {
            System.out.printf("%s", formatCoeff(c));       /* constante */
        } else if (e == 1) {
            if      (c ==  1.0) System.out.print("X");
            else if (c == -1.0) System.out.print("-X");
            else                System.out.printf("%s*X", formatCoeff(c));
        } else {
            if      (c ==  1.0) System.out.printf("X^%d", e);
            else if (c == -1.0) System.out.printf("-X^%d", e);
            else                System.out.printf("%s*X^%d", formatCoeff(c), e);
        }
    }

    /* afficherSigne : affiche le signe de separation entre deux monomes */
    static void afficherSigne(double c) {
        if (c >= 0.0) System.out.print(" + ");
        else          System.out.print(" - ");
    }

    /* afficher : parcourt la liste et affiche le polynome complet.
       Le polynome nul est affiche "0". */
    static void afficher(Noeud p) {
        if (p == null) { System.out.print("0"); return; }

        afficherMonome(p.coefficient, p.exposant);
        p = p.suivant;

        while (p != null) {
            double c = p.coefficient;
            int    e = p.exposant;
            afficherSigne(c);
            /* afficherMonome prend la valeur absolue : le signe est
               deja gere par afficherSigne */
            afficherMonome((c < 0.0) ? -c : c, e);
            p = p.suivant;
        }
    }


    /* 
       EVALUATION  (Q5)
        */

    /* eval : calcule et retourne la valeur du polynome p en x */
    static double eval(Noeud p, double x) {
        double somme = 0.0;
        while (p != null) {
            somme += p.coefficient * Math.pow(x, p.exposant);
            p = p.suivant;
        }
        return somme;
    }


    /* 
       OPERATIONS ARITHMETIQUES  (Q6)
       Les polynomes en entree sont supposes tries par degre decroissant.
        */

    /* plus : retourne un nouveau polynome egal a a + b */
    static Noeud plus(Noeud a, Noeud b) {
        Noeud res   = null;
        Noeud queue = null;

        while (a != null && b != null) {

            Noeud n;

            if (a.exposant > b.exposant) {
                /* le nouveau noeud prend les valeurs du premier noeud du polynome a */
                n = new Noeud(a.coefficient, a.exposant);
                a = a.suivant;

            } else if (a.exposant < b.exposant) {
                /* le nouveau noeud prend les valeurs du premier noeud du polynome b */
                n = new Noeud(b.coefficient, b.exposant);
                b = b.suivant;

            } else {
                /* meme exposant : additionner les coefficients */
                double somme = a.coefficient + b.coefficient;
                if (somme == 0.0) {
                    /* les termes s'annulent, on jette le noeud */
                    a = a.suivant;
                    b = b.suivant;
                    continue;
                }
                // la somme des coef des monomes de meme degre va etre stockee dans n
                n = new Noeud(somme, a.exposant);
                // l'exposant de n sera le meme que les exposants des monomes qui ont permis de faire la somme
                a = a.suivant;
                b = b.suivant;
            }

            if (res == null) res = n;
            else queue.suivant = n; /* relier le nouveau noeud a la liste */
            queue = n;              /* se placer sur le dernier noeud */
        }

// 4*X^3 + 2*X^2 + 3*X + 1 +
//5*X^4 + 6*X^3 + 7*X^2 =>B
//5*X^4 + 10 * X^3  +9 * X^2

        /* recopier les monomes restants (une des deux listes est epuisee) */
        Noeud reste = (a != null) ? a : b; /* on choisit la liste non vide */
        while (reste != null) {
            Noeud n = new Noeud(reste.coefficient, reste.exposant);
            if (res == null) res           = n;
            else             queue.suivant = n;
            queue = n;
            reste = reste.suivant;
        }

        return res;
    }

    /* moins : retourne un nouveau polynome egal a a - b */
    static Noeud moins(Noeud a, Noeud b) {
        Noeud res   = null;
        Noeud queue = null;

        while (a != null && b != null) {

            Noeud n;

            if (a.exposant > b.exposant) {
                /* le monome de a a le plus grand degre, on le prend tel quel */
                n = new Noeud(a.coefficient, a.exposant);
                a = a.suivant;

            } else if (a.exposant < b.exposant) {
                /* le monome de b a le plus grand degre :
                   on inverse son coefficient car on soustrait b */
                n = new Noeud(-b.coefficient, b.exposant);
                b = b.suivant;

            } else {
                /* meme exposant : on soustrait les coefficients */
                double diff = a.coefficient - b.coefficient;
                if (diff == 0.0) {
                    /* les termes s'annulent, on jette le noeud */
                    a = a.suivant;
                    b = b.suivant;
                    continue;
                }
                n = new Noeud(diff, a.exposant);
                a = a.suivant;
                b = b.suivant;
            }

            if (res == null) res = n;
            else queue.suivant = n;
            queue = n;
        }

        /* recopier les monomes restants de a tels quels */
        while (a != null) {
            Noeud n = new Noeud(a.coefficient, a.exposant);
            if (res == null) res           = n;
            else             queue.suivant = n;
            queue = n;
            a = a.suivant;
        }

/*
a= x^2 + 2*x
b=3*x^3 + 4*x + 7
a - b = -3*x^3  + 4*x^2 - 2*x -7
*/
        /* recopier les monomes restants de b en inversant leur coefficient */
        while (b != null) {
            Noeud n = new Noeud(-b.coefficient, b.exposant);
            if (res == null) res           = n;
            else             queue.suivant = n;
            queue = n;
            b = b.suivant;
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
    static Noeud fois(Noeud a, Noeud b) {
        Noeud res = null;

        for (Noeud i = a; i != null; i = i.suivant) { /* parcourir chaque monome de a */

            /* construire la liste intermediaire : monome i * chaque monome de b */
            Noeud inter = null;
            Noeud queue = null;

            for (Noeud j = b; j != null; j = j.suivant) {
                /* coefficient = produit des deux coefficients */
                /* exposant    = somme des deux exposants */
                Noeud n = new Noeud(i.coefficient * j.coefficient, i.exposant + j.exposant);
                if (inter == null) inter = n;
                else queue.suivant = n;
                queue = n;
            }

            /* additionner la liste intermediaire au resultat */
            res = plus(res, inter); /* l'ancien resultat est remplace par le nouveau */
        }

        return res;
    }

    /* quotient : division euclidienne de a par b.
       Remplit reste[0] avec le reste et retourne le quotient.
       
       Algorithme :
       tant que deg(rem) >= deg(b) :
         1. prendre le terme dominant de rem
         2. le diviser par le terme dominant de b -> prochain terme du quotient
         3. soustraire (ce terme * b) de rem */
    static Noeud quotient(Noeud a, Noeud b, Noeud[] reste) {
        Noeud q     = null;
        Noeud queue = null;

        /* copie de a dans rem pour ne pas modifier a */
        Noeud rem  = null;
        Noeud qrem = null;
        for (Noeud t = a; t != null; t = t.suivant) {
            Noeud n = new Noeud(t.coefficient, t.exposant);
            if (rem == null) rem = n;
            else qrem.suivant = n;
            qrem = n;
        }

        while (rem != null && rem.exposant >= b.exposant) {

            /* etape 1 : prochain terme du quotient */
            double c = rem.coefficient / b.coefficient;
            int    e = rem.exposant    - b.exposant;

            /* etape 2 : ajouter ce terme au quotient */
            Noeud terme = new Noeud(c, e);
            if (q == null) q = terme;
            else queue.suivant = terme;
            queue = terme;

            /* etape 3 : rem = rem - (terme * b) */
            Noeud mono    = new Noeud(c, e);   /* monome temporaire */
            Noeud produit = fois(mono, b);
            rem           = moins(rem, produit);
        }

        /* rem est maintenant le reste final, on le renvoie via le tableau */
        reste[0] = rem;
        return q;
    }


    /* 
       VERSIONS RECURSIVES DE PLUS ET MOINS  (Q8)
       Les polynomes doivent etre tries par exposant decroissant.
        */

    /* copier : retourne une copie independante du polynome p */
    static Noeud copier(Noeud p) {
        if (p == null) return null;
        Noeud n   = new Noeud(p.coefficient, p.exposant);
        n.suivant = copier(p.suivant);
        return n;
    }

    /* plusRecursif : retourne a + b (version recursive).
       
       Cas de base :
         a == null  ->  il ne reste que b, on le copie et on s'arrete
         b == null  ->  il ne reste que a, on le copie et on s'arrete
       
       Cas recursifs (on compare les tetes) :
         expo(a) > expo(b)  ->  monome de a en tete, on recurse sur a.suivant et b
         expo(b) > expo(a)  ->  monome de b en tete, on recurse sur a et b.suivant
         expo egaux         ->  on additionne les coefficients, on recurse sur les deux suivants */
    static Noeud plusRecursif(Noeud a, Noeud b) {
        if (a == null) return copier(b);
        if (b == null) return copier(a);

        Noeud res;

        if (a.exposant > b.exposant) {
            res         = new Noeud(a.coefficient, a.exposant);
            res.suivant = plusRecursif(a.suivant, b);

        } else if (b.exposant > a.exposant) {
            res         = new Noeud(b.coefficient, b.exposant);
            res.suivant = plusRecursif(a, b.suivant);

        } else {
            double somme = a.coefficient + b.coefficient;
            if (somme == 0.0) {
                /* les termes s'annulent : pas de noeud cree pour ce degre */
                res = plusRecursif(a.suivant, b.suivant);
            } else {
                res         = new Noeud(somme, a.exposant);
                res.suivant = plusRecursif(a.suivant, b.suivant);
            }
        }
        return res;
    }

    /* moinsRecursif : retourne a - b (version recursive).
       Meme logique que plusRecursif, avec deux differences :
         - un monome de b qui apparait seul a son coefficient inverse
         - quand les exposants sont egaux, on soustrait au lieu d'additionner */
    static Noeud moinsRecursif(Noeud a, Noeud b) {
        if (a == null) {
            if (b == null) return null;
            /* il ne reste que des monomes de b : les inverser */
            Noeud res   = new Noeud(-b.coefficient, b.exposant);
            res.suivant = moinsRecursif(null, b.suivant);
            return res;
        }
        if (b == null) return copier(a);

        Noeud res;

        if (a.exposant > b.exposant) {
            res         = new Noeud(a.coefficient, a.exposant);
            res.suivant = moinsRecursif(a.suivant, b);

        } else if (b.exposant > a.exposant) {
            res         = new Noeud(-b.coefficient, b.exposant);
            res.suivant = moinsRecursif(a, b.suivant);

        } else {
            double diff = a.coefficient - b.coefficient;
            if (diff == 0.0) {
                res = moinsRecursif(a.suivant, b.suivant);
            } else {
                res         = new Noeud(diff, a.exposant);
                res.suivant = moinsRecursif(a.suivant, b.suivant);
            }
        }
        return res;
    }


    /* FIN — voir Main.java pour le programme de test interactif. */
}
