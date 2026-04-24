import java.util.Scanner;

/**
 * Main.java — Programme de test interactif pour les polynomes
 *
 * Compilation :  javac Polynomes.java Main.java
 * Execution   :  java Main
 */
public class Main {

    public static void main(String[] args) {
        Scanner sc = new Scanner(System.in);
        Polynomes.Noeud a   = null;   /* polynome A saisi par l'utilisateur */
        Polynomes.Noeud b   = null;   /* polynome B saisi par l'utilisateur */
        Polynomes.Noeud res = null;   /* resultat de la derniere operation */
        Polynomes.Noeud[] reste = new Polynomes.Noeud[1];  /* reste de la division */

        System.out.println("=== Calculatrice de polynomes ===");
        System.out.println("Format accepte : 3*X^2 - X + 5.0   (X en majuscule)");
        System.out.println("Remarque : une erreur de syntaxe arrete le programme.");
        System.out.println();

        for (;;) {
            System.out.println("----------- Menu -----------");
            System.out.println(" 1.  Saisir le polynome A");
            System.out.println(" 2.  Saisir le polynome B");
            System.out.println(" 3.  Afficher A et B");
            System.out.println(" 4.  Evaluer A en x");
            System.out.println(" 5.  A + B");
            System.out.println(" 6.  A - B");
            System.out.println(" 7.  A * B");
            System.out.println(" 8.  A / B  (quotient et reste)");
            System.out.println(" 9.  A + B  (recursif)");
            System.out.println(" 10. A - B  (recursif)");
            System.out.println(" 0.  Quitter");
            System.out.print("Choix : ");

            String ligne = sc.nextLine().trim();
            int choix;
            try {
                choix = Integer.parseInt(ligne);
            } catch (NumberFormatException e) {
                System.out.println("Choix invalide.\n");
                continue;
            }

            System.out.println();

            switch (choix) {

                case 0:
                    System.out.println("Au revoir.");
                    return;

                case 1:
                    System.out.print("Entrez A : ");
                    Polynomes.input = sc.nextLine();
                    Polynomes.pos   = 0;
                    a = Polynomes.analyserPolynome();
                    System.out.print("A = "); Polynomes.afficher(a); System.out.println();
                    break;

                case 2:
                    System.out.print("Entrez B : ");
                    Polynomes.input = sc.nextLine();
                    Polynomes.pos   = 0;
                    b = Polynomes.analyserPolynome();
                    System.out.print("B = "); Polynomes.afficher(b); System.out.println();
                    break;

                case 3:
                    System.out.print("A = "); Polynomes.afficher(a); System.out.println();
                    System.out.print("B = "); Polynomes.afficher(b); System.out.println();
                    break;

                case 4: {
                    System.out.print("Valeur de x : ");
                    try {
                        double x = Double.parseDouble(sc.nextLine().trim());
                        System.out.printf("A(%s) = %s%n",
                                Polynomes.formatCoeff(x),
                                Polynomes.formatCoeff(Polynomes.eval(a, x)));
                    } catch (NumberFormatException e) {
                        System.out.println("Valeur invalide.");
                    }
                    break;
                }

                case 5:
                    res = Polynomes.plus(a, b);
                    System.out.print("A + B = "); Polynomes.afficher(res); System.out.println();
                    break;

                case 6:
                    res = Polynomes.moins(a, b);
                    System.out.print("A - B = "); Polynomes.afficher(res); System.out.println();
                    break;

                case 7:
                    res = Polynomes.fois(a, b);
                    System.out.print("A * B = "); Polynomes.afficher(res); System.out.println();
                    break;

                case 8:
                    if (b == null) {
                        System.out.println("Saisissez d'abord B (diviseur).");
                        break;
                    }
                    res = Polynomes.quotient(a, b, reste);
                    System.out.print("Quotient = "); Polynomes.afficher(res);      System.out.println();
                    System.out.print("Reste    = "); Polynomes.afficher(reste[0]); System.out.println();
                    break;

                case 9:
                    res = Polynomes.plusRecursif(a, b);
                    System.out.print("A + B (rec) = "); Polynomes.afficher(res); System.out.println();
                    break;

                case 10:
                    res = Polynomes.moinsRecursif(a, b);
                    System.out.print("A - B (rec) = "); Polynomes.afficher(res); System.out.println();
                    break;

                default:
                    System.out.println("Choix invalide.");
                    break;
            }

            System.out.println();
        }
    }
}
