#include <stdio.h>
#include <stdbool.h>
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <SDL2/SDL_image.h> // pour l'image de l'éclair
#include <string.h>         // pour stringcpy
#include <math.h>           // pour le cercle

#include <stdlib.h>
#include <stdint.h> // Pour utiliser uint64_t dans la détection de cycles

#include <string.h> // pour la fonction random
#include <time.h>

#ifndef _WIN32

#include <SDL2/SDL.h>
#include <SDL2/SDL_mixer.h>

// definition de la palette
#define ICE_AND_FIRE 0
#define LOLIPOP 1
#define SULFUR 2
#define PASTEL 3
#define ATLANTIS 4
#define INVADER 5
#define INVISIBLE 6

#ifdef __linux__
#define FONT_PATH_ARIAL "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"
#elif __APPLE__
#define FONT_PATH_ARIAL "/System/Library/Fonts/Supplemental/Arial.ttf"
#endif

void reset_grille(int grille[7][10])
{

    // reset de la grille
    for (int i = 0; i < 7; i++)
    {
        for (int j = 0; j < 10; j++)
        {
            grille[i][j] = 0;
        }
    }
}

#endif

/**
 * @brief Programme principal pour démontrer l'utilisation de la bibliothèque SDL.
 */

const int FPS = 60;
const int frameDelay = 1000 / FPS;
int frameTime;
Uint32 frameStart;

typedef struct structure_pour_rectangle
{
    SDL_Renderer *dessinateur;
    SDL_Color couleur;
    int position_x;
    int position_y;
    int longueur;
    int largeur;
} structure_pour_rectangle;

typedef struct structure_pour_cercle
{
    SDL_Renderer *dessinateur;
    SDL_Color couleur;
    int centre_x;
    int centre_y;
    int rayon;
} structure_pour_cercle;

typedef struct structure_pour_ecran
{
    int longueur;
    int hauteur;
    int espace_blanc;
} structure_pour_ecran;

typedef struct structure_pour_texte
{
    SDL_Renderer *renderer;
    char message[254];
    TTF_Font *police;
    SDL_Color couleur;
    int position_x;
    int position_y;

} structure_pour_texte;

typedef struct structure_pour_ligne
{
    int xd; // x départ
    int yd; // y départ
    int xa; // x arrive
    int ya; // y arrive

} structure_pour_ligne;

typedef struct structure_pour_bouton
{
    int xd; // x départ
    int yd; // y départ
    int xa; // x arrive
    int ya; // y arrive

} structure_pour_bouton;

// globalisation de couleur et rectangle pour pouvoir y toucher dans une fonction adaptée
structure_pour_texte texte;
structure_pour_rectangle rectangle;

SDL_Rect recuperer_taille_texte(structure_pour_texte texte)
{
    // Créer une surface bitmap en y chargeant le texte.
    SDL_Surface *surface = TTF_RenderUTF8_Blended(texte.police, texte.message, texte.couleur);

    // Récupérer la taille du texte dessinné
    SDL_Rect textRect = {texte.position_x, texte.position_y, surface->w, surface->h};

    // liberer l surface
    SDL_FreeSurface(surface);

    return textRect;
}

SDL_Color changer_couleur(SDL_Color couleur, int joueur, int palette, int tour_joueur)
{
    if (palette == ICE_AND_FIRE)
    {
        if (joueur == 1)
        {
            couleur = (SDL_Color){212, 16, 3, 255};
        }
        else
        {
            couleur = (SDL_Color){16, 3, 251, 255};
        }
    }
    else if (palette == LOLIPOP)
    {
        if (joueur == 1)
        {
            couleur = (SDL_Color){253, 0, 191, 255};
        }
        else
        {
            couleur = (SDL_Color){200, 200, 200, 255};
        }
    }
    else if (palette == SULFUR)
    {
        if (joueur == 1)
        {
            couleur = (SDL_Color){255, 201, 0, 255};
        }
        else
        {
            couleur = (SDL_Color){174, 255, 0, 255};
        }
    }
    else if (palette == PASTEL)
    {
        if (joueur == 1)
        {
            couleur = (SDL_Color){255, 130, 0, 255};
        }
        else
        {
            couleur = (SDL_Color){6, 214, 148, 255};
        }
    }
    else if (palette == ATLANTIS)
    {
        if (joueur == 1)
        {
            couleur = (SDL_Color){38, 198, 218, 255};
        }
        else
        {
            couleur = (SDL_Color){30, 136, 229, 255};
        }
    }
    else if (palette == INVADER)
    {
        if (joueur == 1)
        {
            couleur = (SDL_Color){0, 255, 0, 255};
        }
        else
        {
            couleur = (SDL_Color){255, 255, 0, 255};
        }
    }
    else if (palette == INVISIBLE)
    {
        if (tour_joueur == 1 || tour_joueur == 2)
        {
            couleur = (SDL_Color){255, 255, 255, 255};
        }
        else
        {
            if (joueur == 1)
            {
                couleur = (SDL_Color){200, 200, 200, 255};
            }
            else
            {
                couleur = (SDL_Color){50, 50, 50, 255};
            }
        }
    }

    return couleur;
}

int descendre_jetons(int grille[7][10], int en_animation)
{
    // on cree une grille temporaire, correspondant a l'état de la pochaine génération (frame d'animation)
    // on rempli cette grille temporaaire selon ces regles :
    //   -si un jeton non nul est au dessus d'un jeton nul, on copie le jeton non nul a la place du dessous dans la grille temp
    //   -si un jeton non nul est au dessus d'un jeton non nul, on le copie tel quel a sa position dans la grille temp
    //   -les jetons nuls sont laissés tranquilles
    //   -on commence par le scan par le bas
    //   -(NEW) si le jeton est un éclair (type 99), la case en dessous devient un éclair.
    // puis la grille de base devient la grille temporaire.

    int grille_temporaire[7][10] = {
        {0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
        {0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
        {0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
        {0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
        {0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
        {0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
        {grille[6][0], grille[6][1], grille[6][2], grille[6][3], grille[6][4], grille[6][5], grille[6][6], grille[6][7], grille[6][8], grille[6][9]}};

    for (int pos_y = 5; pos_y >= 0; pos_y--)
    {
        for (int pos_x = 9; pos_x >= 0; pos_x--)
        {
            if (grille[pos_y][pos_x] == 99)
            {
                grille_temporaire[pos_y + 1][pos_x] = 99;
            }
            else if (grille[pos_y][pos_x] != 0 && grille[pos_y + 1][pos_x] == 0)
            {
                grille_temporaire[pos_y + 1][pos_x] = grille[pos_y][pos_x];
            }
            else
            {
                grille_temporaire[pos_y][pos_x] = grille[pos_y][pos_x];
            }
        }
    }
    // si une case tout en bas est un éclair, on l'enleve dans la grille temporaire
    for (int x = 0; x < 10; x++)
    {
        if (grille[6][x] == 99)
        {
            grille_temporaire[6][x] = 0;
        }
    }

    // si les deux grilles sont les memes on est pas en phase d'animation.
    if (memcmp(grille_temporaire, grille, sizeof(grille_temporaire)) == 0)
    {
        en_animation = 0;
    }
    // sinon, c'est quon est en phase d'animation
    else
    {
        en_animation = 1;
    }

    // Copier la grille temporaire dans la grille d'origine
    memcpy(grille, grille_temporaire, sizeof(grille_temporaire));

    return en_animation;
}

void pouvoir_hades(int grille[7][10])
{
    // Detruit la ligne du bas
    for (int x = 0; x < 10; x++)
    {
        grille[6][x] = 0;
    }
}

int pouvoir_eole_gauche(int grille[7][10], int en_animation)
{
    // On fit descendre les jetons, mais vers la gauche

    // on cree une grille temporaire, correspondant a l'état de la pochaine génération (frame d'animation)
    // on rempli cette grille temporaaire selon ces regles :
    //   -si un jeton non nul est a droite d'un jeton nul, on copie le jeton non nul a la place de la droite dans la grille temp
    //   -si un jeton non nul est a droite d'un jeton non nul, on le copie tel quel a sa position dans la grille temp
    //   -les jetons nuls sont laissés tranquilles
    //   -on commence par le scan par la gauche
    // puis la grille de base devient la grille temporaire.

    int grille_temporaire[7][10] = {
        {grille[0][0], 0, 0, 0, 0, 0, 0, 0, 0, 0},
        {grille[1][0], 0, 0, 0, 0, 0, 0, 0, 0, 0},
        {grille[2][0], 0, 0, 0, 0, 0, 0, 0, 0, 0},
        {grille[3][0], 0, 0, 0, 0, 0, 0, 0, 0, 0},
        {grille[4][0], 0, 0, 0, 0, 0, 0, 0, 0, 0},
        {grille[5][0], 0, 0, 0, 0, 0, 0, 0, 0, 0},
        {grille[6][0], 0, 0, 0, 0, 0, 0, 0, 0, 0}};

    for (int pos_x = 1; pos_x < 9; pos_x++)
    {
        for (int pos_y = 6; pos_y >= 0; pos_y--)
        {
            if (grille[pos_y][pos_x] != 0 && grille[pos_y][pos_x - 1] == 0)
            {
                grille_temporaire[pos_y][pos_x - 1] = grille[pos_y][pos_x];
            }
            else
            {
                grille_temporaire[pos_y][pos_x] = grille[pos_y][pos_x];
            }
        }
    }

    /// si les deux grilles sont les memes on est pas en phase d'animation.
    if (memcmp(grille_temporaire, grille, sizeof(grille_temporaire)) == 0)
    {
        en_animation = 0;
    }
    // sinon, c'est quon est en phase d'animation
    else
    {
        en_animation = 1;
    }

    // Copier la grille temporaire dans la grille d'origine
    memcpy(grille, grille_temporaire, sizeof(grille_temporaire));

    return en_animation;
}

int pouvoir_eole_droite(int grille[7][10], int en_animation)
{
    // On fit descendre les jetons, mais vers la droite

    // on cree une grille temporaire, correspondant a l'état de la pochaine génération (frame d'animation)
    // on rempli cette grille temporaire selon ces regles :
    //   -si un jeton non nul est a gauche d'un jeton nul, on copie le jeton non nul a la place de la gauche dans la grille temp
    //   -si un jeton non nul est a gauche d'un jeton non nul, on le copie tel quel a sa position dans la grille temp
    //   -les jetons nuls sont laissés tranquilles
    //   -on commence par le scan par la droite
    // puis la grille de base devient la grille temporaire.

    int grille_temporaire[7][10] = {
        {0, 0, 0, 0, 0, 0, 0, 0, 0, grille[0][9]},
        {0, 0, 0, 0, 0, 0, 0, 0, 0, grille[1][9]},
        {0, 0, 0, 0, 0, 0, 0, 0, 0, grille[2][9]},
        {0, 0, 0, 0, 0, 0, 0, 0, 0, grille[3][9]},
        {0, 0, 0, 0, 0, 0, 0, 0, 0, grille[4][9]},
        {0, 0, 0, 0, 0, 0, 0, 0, 0, grille[5][9]},
        {0, 0, 0, 0, 0, 0, 0, 0, 0, grille[6][9]}};

    for (int pos_x = 8; pos_x >= 0; pos_x--)
    {
        for (int pos_y = 6; pos_y >= 0; pos_y--)
        {
            if (grille[pos_y][pos_x] != 0 && grille[pos_y][pos_x + 1] == 0)
            {
                grille_temporaire[pos_y][pos_x + 1] = grille[pos_y][pos_x];
            }
            else
            {
                grille_temporaire[pos_y][pos_x] = grille[pos_y][pos_x];
            }
        }
    }

    /// si les deux grilles sont les memes on est pas en phase d'animation.
    if (memcmp(grille_temporaire, grille, sizeof(grille_temporaire)) == 0)
    {
        en_animation = 0;
    }
    // sinon, c'est quon est en phase d'animation
    else
    {
        en_animation = 1;
    }

    // Copier la grille temporaire dans la grille d'origine
    memcpy(grille, grille_temporaire, sizeof(grille_temporaire));

    return en_animation;
}

void pouvoir_zeus(int tableau[7][10], int pos_x)
{
    tableau[0][pos_x] = 99;
}

int checke_alignement(int tableau[7][10], int jeton_a_verifier, int pos_y, int pos_x)
{
    // on regarde si il y a alignement verticale, mais seulement si la position y du jeton est superieur au nombre de ligne minimum + 2
    // c'est pou éviter une segmentation faut en regardant une case du tableau qui est trop haute.
    // de toute facon, si la case est trop haute, il ne peut pas y avoir un alignement de 4 jetons verticaux qui
    // commence par elle.
    if (pos_y > 2)
    {
        // On regarde l'alignement
        if (tableau[pos_y - 1][pos_x] == jeton_a_verifier && tableau[pos_y - 2][pos_x] == jeton_a_verifier && tableau[pos_y - 3][pos_x] == jeton_a_verifier)
        {
            return 1;
        }
    }

    // on regarde si il y a alignement horizontal, mais seulement si la position x du jeton est inferieur au nombre de colonne maximum - 2
    // c'est pou éviter une segmentation faut en regardant une case du tableau qui est trop a droite.
    // de toute facon, si la case est trop a droite, il ne peut pas y avoir un alignement de 4 jetons horizontaux qui
    // commence par elle.
    if (pos_x < 7)
    {
        // On regarde l'alignement
        if (tableau[pos_y][pos_x + 1] == jeton_a_verifier && tableau[pos_y][pos_x + 2] == jeton_a_verifier && tableau[pos_y][pos_x + 3] == jeton_a_verifier)
        {
            return 1;
        }
    }

    // on regarde si il y a alignement diagonale droite, mais seulement si :
    //                               1 - la position x du jeton est inferieur au nombre de colonne maximum - 2
    //                               2 - la position y du jeton est superieure au nombre de ligne minimum + 2
    // c'est pou éviter une segmentation faut en regardant une case du tableau qui est trop en haut et a droite.
    // de toute facon, si la case est trop en haut et a droite, il ne peut pas y avoir un alignement de 4 jetons diagonale droite qui
    // commence par elle.
    if (pos_x < 7 && pos_y > 2)
    {
        // On regarde l'alignement
        if (tableau[pos_y - 1][pos_x + 1] == jeton_a_verifier && tableau[pos_y - 2][pos_x + 2] == jeton_a_verifier && tableau[pos_y - 3][pos_x + 3] == jeton_a_verifier)
        {
            return 1;
        }
    }

    // on regarde si il y a alignement diagonale gauche, mais seulement si :
    //                               1 - la position x du jeton est superieur au nombre de colonne minimum + 2
    //                               2 - la position y du jeton est superieure au nombre de ligne minimum + 2
    // c'est pou éviter une segmentation faut en regardant une case du tableau qui est trop en haut et a gauche.
    // de toute facon, si la case est trop en haut et a gauche, il ne peut pas y avoir un alignement de 4 jetons diagonales gauche qui
    // commence par elle.
    if (pos_x > 2 && pos_y > 2)
    {
        // On regarde l'alignement
        if (tableau[pos_y - 1][pos_x - 1] == jeton_a_verifier && tableau[pos_y - 2][pos_x - 2] == jeton_a_verifier && tableau[pos_y - 3][pos_x - 3] == jeton_a_verifier)
        {
            return 1;
        }
    }

    // Sinon, ya pas dalignements
    return 0;
}

int nombre_aleatoire(int min, int max)
{
    // variable statique pour vérifier l'initialisation
    static int est_initialise = 0;

    // initialise une seule fois dans le programme
    if (!est_initialise)
    {
        srand(time(NULL));
        est_initialise = 1;
    }

    // Retourne valeur entre min et max compris
    return rand() % (max - min + 1) + min;
}

int checke_si_victoire(int tableau[7][10], int tour_joueur)
{

    int case_restantes = 0;
    for (int y = 0; y < 7; y++)
    {
        for (int x = 0; x < 10; x++)
        {
            if (tableau[y][x] == 0)
            {
                case_restantes += 1;
            }
        }
    }

    // on regarde d'abord toute les cases que possedent le joueur 1
    int jeton_a_verifier = 1;
    int resultat = 0;

    for (int y = 0; y < 7; y++)
    {
        for (int x = 0; x < 10; x++)
        {
            if (tableau[y][x] == jeton_a_verifier)
            {
                // on checke si il y a un alignement a partir de cette case
                resultat += checke_alignement(tableau, jeton_a_verifier, y, x);
            }
        }
    }

    if (resultat != 0)
    {
        // Alignement trouvé, on décide du vainqueur
        tour_joueur = 3;
    }

    // on regarde ensuite toute les cases que possedent le joueur 2
    jeton_a_verifier = 2;
    resultat = 0;

    for (int y = 0; y < 7; y++)
    {
        for (int x = 0; x < 10; x++)
        {
            if (tableau[y][x] == jeton_a_verifier)
            {
                // on checke si il y a un alignement a partir de cette case
                resultat += checke_alignement(tableau, jeton_a_verifier, y, x);
            }
        }
    }

    if (resultat != 0)
    {
        // Alignement trouvé, on décide du vainqueur
        tour_joueur = 4;
    }

    // aucun joueur n'a gagné. on regarde si il y a égalité
    if (case_restantes == 0)
    {
        // Plus de cases restantes, égalité
        tour_joueur = 0;
    }

    return tour_joueur;
}

// Dessin d'un rectangle
void dessin_rectangle_contour(structure_pour_rectangle rectangle)
{
    SDL_SetRenderDrawColor(rectangle.dessinateur, rectangle.couleur.r, rectangle.couleur.g, rectangle.couleur.b, rectangle.couleur.a);
    SDL_Rect rectangle_position = {rectangle.position_x, rectangle.position_y, rectangle.longueur, rectangle.largeur};
    SDL_RenderDrawRect(rectangle.dessinateur, &rectangle_position);
}

void dessin_rectangle_rempli(structure_pour_rectangle rectangle)
{
    SDL_SetRenderDrawColor(rectangle.dessinateur, rectangle.couleur.r, rectangle.couleur.g, rectangle.couleur.b, rectangle.couleur.a);
    SDL_Rect rectangle_position = {rectangle.position_x, rectangle.position_y, rectangle.longueur, rectangle.largeur};
    SDL_RenderFillRect(rectangle.dessinateur, &rectangle_position);
}

void dessine_ligne(SDL_Renderer *renderer, structure_pour_ligne ligne)
{
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderDrawLine(renderer, ligne.xd, ligne.yd, ligne.xa, ligne.ya); // Draw the line
}

void dessine_cercle(structure_pour_cercle cercle)
{

    SDL_SetRenderDrawColor(cercle.dessinateur, cercle.couleur.r, cercle.couleur.g, cercle.couleur.b, cercle.couleur.a);
    // printf("%d", cercle.rayon);
    for (int w = 0; w < cercle.rayon * 2; w++)
    {
        for (int h = 0; h < cercle.rayon * 2; h++)
        {
            int dx = cercle.rayon - w; // horizontal offset
            int dy = cercle.rayon - h; // vertical offset
            if ((dx * dx + dy * dy) <= (cercle.rayon * cercle.rayon))
            {
                SDL_RenderDrawPoint(cercle.dessinateur, cercle.centre_x + dx, cercle.centre_y + dy);
            }
        }
    }
}

void dessiner_cellule(structure_pour_cercle cercle, int tour_joueur, int mode_couleur, int appartenance_du_jeton, int est_contour)
{
#define MAX_CACHE 200 // Rayon maximal supporté par le cache

    // Cache statique des textures pour réutilisation
    static SDL_Texture *cache[4][MAX_CACHE] = {{NULL}}; // 4 états (joueur 1 ou 2)(contour joueur 1 ou contour joueur 2), jusqu'à 100 rayons

    // Initialisation de la couleur
    static int ancienne_couleur = 3;
    static int ancien_tour_joueur = 1;

    // LIbération du cache si couleur change, pour que étoile puisse changer de couleur
    // ou si on est en mode invisible et que la partie se termine ou recommence
    if (mode_couleur != ancienne_couleur || (mode_couleur == INVISIBLE &&
                                                 ((ancien_tour_joueur == 1 || ancien_tour_joueur == 2) && (tour_joueur == 0 || tour_joueur == 3 || tour_joueur == 4)) ||
                                             ((tour_joueur == 1 || tour_joueur == 2) && (ancien_tour_joueur == 0 || ancien_tour_joueur == 3 || ancien_tour_joueur == 4))))
    {
        for (int i = 0; i < MAX_CACHE; i++)
        {
            if (cache[0][i])
            {
                SDL_DestroyTexture(cache[0][i]); // Libére la texture
                cache[0][i] = NULL;              // réinitialise le cache
            }
            if (cache[1][i])
            {
                SDL_DestroyTexture(cache[1][i]); // Libére la texture
                cache[1][i] = NULL;              // réinitialise le cache
            }
            if (cache[2][i])
            {
                SDL_DestroyTexture(cache[1][i]); // Libére la texture
                cache[2][i] = NULL;              // réinitialise le cache
            }
            if (cache[3][i])
            {
                SDL_DestroyTexture(cache[1][i]); // Libére la texture
                cache[3][i] = NULL;              // réinitialise le cache
            }
        }
        ancienne_couleur = mode_couleur;
        ancien_tour_joueur = tour_joueur;
    }

    SDL_Texture *texture = NULL; // Texture pour l'étoile

    int taille_texture = cercle.rayon * 2; // Taille de la texture est le double du rayon

    // Vérifier si le rayon dépasse la taille maximale du cache
    if (cercle.rayon >= MAX_CACHE)
    {
        fprintf(stderr, "Erreur : rayon (%d) dépasse la limite du cache (%d).\n", cercle.rayon, MAX_CACHE);
    }
    else
    {
        // Déterminer l'état pour le cache (0 = joueur 1, 1 = joueur 2, 2 = contour 1, 3 = contour 2)
        int etat_cache = (appartenance_du_jeton - 1) + (2 * est_contour);

        // Si la texture existe déjà dans le cache, l'utiliser
        if (cache[etat_cache][cercle.rayon] != NULL)
        {
            texture = cache[etat_cache][cercle.rayon];
            // printf("utilisé pour %d\n", etat_cache);
        }
        else
        {
            // La texture n'est pas en cache.

            // Créer une texture SDL avec transparence
            texture = SDL_CreateTexture(cercle.dessinateur, SDL_PIXELFORMAT_RGBA8888,
                                        SDL_TEXTUREACCESS_TARGET, taille_texture, taille_texture);

            // activation du mode de fusion (blend) pour la texture
            SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_BLEND);

            // Activer la texture comme cible de rendu
            SDL_SetRenderTarget(cercle.dessinateur, texture);
            SDL_SetRenderDrawColor(cercle.dessinateur, 0, 0, 0, 0); // Fond transparent
            SDL_RenderClear(cercle.dessinateur);                    // Nettoyer la texture

            changer_couleur(cercle.couleur, appartenance_du_jeton, mode_couleur, tour_joueur);

            // Dessiner l'étoile. C'est ici que la magie de Noël opère... ;)
            for (int x = 0; x <= cercle.rayon; x++)
            {
                for (int y = 0; y <= cercle.rayon; y++)
                {
                    // Distance du point par rapport au centre
                    float distance = sqrt(x * x + y * y);

                    // Le point est dans le cercle?
                    if (distance < cercle.rayon)
                    {

                        // On applique la couleur
                        SDL_SetRenderDrawColor(cercle.dessinateur,
                                               cercle.couleur.r, cercle.couleur.g, cercle.couleur.b, 255);

                        // On dessine symétriquement par rapport au centre pour former notre étoile.
                        // Note: Les branches de l'étoile se forment d'elles mêmes du fait d'un léger
                        // chevauchement des couches par rapport au centre où les cadrans
                        // se superposent.
                        SDL_RenderDrawPoint(cercle.dessinateur, cercle.rayon + x, cercle.rayon + y); // cadran bas-droit
                        SDL_RenderDrawPoint(cercle.dessinateur, cercle.rayon - x, cercle.rayon + y); // cadran bas-gauche
                        SDL_RenderDrawPoint(cercle.dessinateur, cercle.rayon + x, cercle.rayon - y); // cadran haut-droit
                        SDL_RenderDrawPoint(cercle.dessinateur, cercle.rayon - x, cercle.rayon - y); // cadran haut-gauche
                    }
                }
            }

            // Restaurer le rendu principal
            SDL_SetRenderTarget(cercle.dessinateur, NULL);

            // Stocker la texture dans le cache
            cache[etat_cache][cercle.rayon] = texture;
        }
    }

    if (texture)
    {
        // Dessiner la texture de l'étoile
        SDL_Rect dest = {cercle.centre_x - taille_texture / 2, cercle.centre_y - taille_texture / 2, taille_texture, taille_texture};
        SDL_RenderCopy(cercle.dessinateur, texture, NULL, &dest);
    }
}

void render_text(SDL_Renderer *renderer, const char *text, TTF_Font *font,
                 SDL_Color color, int x, int y)
{

    // Créer une surface bitmap en y chargeant le texte.
    SDL_Surface *surface = TTF_RenderUTF8_Blended(font, text, color);

    // Récupérer la taille du texte dessinné
    SDL_Rect textRect = {x, y, surface->w, surface->h};

    // Convertir la surface en texture
    SDL_Texture *texture = SDL_CreateTextureFromSurface(renderer, surface);

    // Libérer la surface qui n’est plus utile.
    SDL_FreeSurface(surface);

    // Afficher la texture en la recopiant dans le moteur de rendu
    SDL_RenderCopy(renderer, texture, NULL, &textRect);

    // Libérer la texture qui n’est plus utile.
    SDL_DestroyTexture(texture);
}

void dessin_texte(structure_pour_texte texte)
{
    render_text(texte.renderer, texte.message, texte.police, texte.couleur, texte.position_x, texte.position_y);
}

void stop_musique(Mix_Music *musique)
{
    if (musique != NULL)
    {
        Mix_FreeMusic(musique);
    }
    Mix_CloseAudio();
    SDL_Quit();
}

Mix_Music *jouer_musique(const char *fichier_mp3, Mix_Music **musique)
{
    // Initialisation de SDL et SDL_mixer
    if (SDL_Init(SDL_INIT_AUDIO) < 0)
    {
        fprintf(stderr, "Erreur lors de l'initialisation de SDL : %s\n", SDL_GetError());
    }

    if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 2048) < 0)
    {
        fprintf(stderr, "Erreur lors de l'initialisation de SDL_mixer : %s\n", Mix_GetError());
        SDL_Quit();
    }

    // Arreter la usique en cours
    if (Mix_PlayingMusic())
    {
        Mix_HaltMusic();
    }

    // liberer les ressources musique
    if (*musique != NULL)
    {
        Mix_FreeMusic(*musique);
    }

    // Charger le fichier audio MP3
    *musique = Mix_LoadMUS(fichier_mp3);
    if (*musique == NULL)
    {
        fprintf(stderr, "Erreur lors du chargement de la musique : %s\n", Mix_GetError());
        Mix_CloseAudio();
        SDL_Quit();
    }

    // Jouer la musique (-1 = lecture en boucle)
    if (Mix_PlayMusic(*musique, -1) < 0)
    {
        fprintf(stderr, "Erreur lors de la lecture de la musique : %s\n", Mix_GetError());
        Mix_FreeMusic(*musique);
        Mix_CloseAudio();
        SDL_Quit();
    }

    return *musique;
}

int main(int argc, char *argv[])
{

    // Initialisation de variables et de taille d'ecran
    int const LONGUEUR = 1200;
    int const HAUTEUR = 900;

    SDL_Event evenement;

    // Initialisation de SDL
    if (SDL_Init(SDL_INIT_VIDEO) < 0)
    {
        printf("Erreur d'initialisation de SDL: %s\n", SDL_GetError());
        return 1;
    }

    // Création de la fenêtre
    SDL_Window *window = SDL_CreateWindow(
        "- [ Puissance 4 Olympus ] -",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        LONGUEUR, // Largeur
        HAUTEUR,  // Hauteur
        SDL_WINDOW_SHOWN);

    if (!window)
    {
        printf("Erreur lors de la création de la fenêtre : %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    // Création du renderer
    SDL_Renderer *renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    if (!renderer)
    {
        printf("Erreur lors de la création du renderer : %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    // Initialisation de SDL_ttf
    if (TTF_Init() < 0)
    {
        printf("Erreur d'initialisation de SDL_ttf : %s\n", TTF_GetError());
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    // Initialize SDL_image
    if (!(IMG_Init(IMG_INIT_PNG) & IMG_INIT_PNG))
    {
        printf("SDL_image could not initialize! SDL_image Error: %s\n", IMG_GetError());
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return -1;
    }

    // Charger l'image de l eclair (pour zeus)
    SDL_Surface *image_eclair = IMG_Load("zeus.png");
    if (!image_eclair)
    {
        printf("Erreur de chargement de l'image : %s\n", SDL_GetError());
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        IMG_Quit();
        SDL_Quit();
        return -1;
    }

    // Créer une texture à partir de la surface
    SDL_Texture *texture_eclair = SDL_CreateTextureFromSurface(renderer, image_eclair);
    SDL_FreeSurface(image_eclair); // Libérer la surface après avoir créé la texture
    if (!texture_eclair)
    {
        printf("Erreur de création de la texture : %s\n", SDL_GetError());
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        IMG_Quit();
        SDL_Quit();
        return -1;
    }

    // Charger l'image de l aide
    SDL_Surface *image_aide = IMG_Load("help.png");
    if (!image_aide)
    {
        printf("Erreur de chargement de l'image : %s\n", SDL_GetError());
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        IMG_Quit();
        SDL_Quit();
        return -1;
    }

    // Créer une texture à partir de la surface
    SDL_Texture *texture_aide = SDL_CreateTextureFromSurface(renderer, image_aide);
    SDL_FreeSurface(image_aide); // Libérer la surface après avoir créé la texture
    if (!texture_aide)
    {
        printf("Erreur de création de la texture : %s\n", SDL_GetError());
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        IMG_Quit();
        SDL_Quit();
        return -1;
    }

    // Charger l'image de eole_gauche
    SDL_Surface *image_eole_gauche = IMG_Load("eole_spell_left.png");
    if (!image_eole_gauche)
    {
        printf("Erreur de chargement de l'image : %s\n", SDL_GetError());
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        IMG_Quit();
        SDL_Quit();
        return -1;
    }

    // Créer une texture à partir de la surface
    SDL_Texture *texture_eole_gauche = SDL_CreateTextureFromSurface(renderer, image_eole_gauche);
    SDL_FreeSurface(image_eole_gauche); // Libérer la surface après avoir créé la texture
    if (!texture_eole_gauche)
    {
        printf("Erreur de création de la texture : %s\n", SDL_GetError());
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        IMG_Quit();
        SDL_Quit();
        return -1;
    }

    // Charger l'image de eole_droite
    SDL_Surface *image_eole_droite = IMG_Load("eole_spell_right.png");
    if (!image_eole_droite)
    {
        printf("Erreur de chargement de l'image : %s\n", SDL_GetError());
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        IMG_Quit();
        SDL_Quit();
        return -1;
    }

    // Créer une texture à partir de la surface
    SDL_Texture *texture_eole_droite = SDL_CreateTextureFromSurface(renderer, image_eole_droite);
    SDL_FreeSurface(image_eole_droite); // Libérer la surface après avoir créé la texture
    if (!texture_eole_droite)
    {
        printf("Erreur de création de la texture : %s\n", SDL_GetError());
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        IMG_Quit();
        SDL_Quit();
        return -1;
    }

    // Charger l'image de eole_droite
    SDL_Surface *image_pandore = IMG_Load("pandora_spell.png");
    if (!image_pandore)
    {
        printf("Erreur de chargement de l'image : %s\n", SDL_GetError());
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        IMG_Quit();
        SDL_Quit();
        return -1;
    }

    // Créer une texture à partir de la surface
    SDL_Texture *texture_pandore = SDL_CreateTextureFromSurface(renderer, image_pandore);
    SDL_FreeSurface(image_pandore); // Libérer la surface après avoir créé la texture
    if (!texture_pandore)
    {
        printf("Erreur de création de la texture : %s\n", SDL_GetError());
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        IMG_Quit();
        SDL_Quit();
        return -1;
    }

    // Charger l'image de eole_droite
    SDL_Surface *image_hades = IMG_Load("hades_spell.png");
    if (!image_hades)
    {
        printf("Erreur de chargement de l'image : %s\n", SDL_GetError());
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        IMG_Quit();
        SDL_Quit();
        return -1;
    }

    // Créer une texture à partir de la surface
    SDL_Texture *texture_hades = SDL_CreateTextureFromSurface(renderer, image_hades);
    SDL_FreeSurface(image_hades); // Libérer la surface après avoir créé la texture
    if (!texture_hades)
    {
        printf("Erreur de création de la texture : %s\n", SDL_GetError());
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        IMG_Quit();
        SDL_Quit();
        return -1;
    }

    // Charger l'image de eole_droite
    SDL_Surface *image_zeus_spell = IMG_Load("zeus_spell.png");
    if (!image_zeus_spell)
    {
        printf("Erreur de chargement de l'image : %s\n", SDL_GetError());
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        IMG_Quit();
        SDL_Quit();
        return -1;
    }

    // Créer une texture à partir de la surface
    SDL_Texture *texture_zeus_spell = SDL_CreateTextureFromSurface(renderer, image_zeus_spell);
    SDL_FreeSurface(image_zeus_spell); // Libérer la surface après avoir créé la texture
    if (!texture_zeus_spell)
    {
        printf("Erreur de création de la texture : %s\n", SDL_GetError());
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        IMG_Quit();
        SDL_Quit();
        return -1;
    }

    // Set the blend mode for the texture
    SDL_SetTextureBlendMode(texture_eclair, SDL_BLENDMODE_BLEND);

    // Boucle principale pour maintenir la fenêtre ouverte
    SDL_Event event;
    SDL_Event event_dans_menu_aide;
    int overdrive = 0;
    int quitter = 0;
    int tableau_etat_cellule[7][10] = {
        {0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
        {0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
        {0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
        {0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
        {0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
        {0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
        {0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    };
    int tour_joueur = 1;
    int points_ont_ete_ajoute = 0;
    int en_animation = 0;
    int mode_affichage = 0;
    int espace_blanc = 0;
    structure_pour_ecran ecran = {LONGUEUR, HAUTEUR, espace_blanc};
    structure_pour_ecran ecran_utilisable = {LONGUEUR * 0.84, HAUTEUR * 0.9, espace_blanc};
    int rectangle_largeur = (int)ecran_utilisable.hauteur / 7;
    int rectangle_longueur = (int)ecran_utilisable.longueur / 10;
    rectangle.largeur = rectangle_largeur * 0.5;
    rectangle.longueur = rectangle_longueur * 0.5;
    structure_pour_rectangle rectangle = {renderer, 0, 150, 0, 0, 0, 0, rectangle_longueur, rectangle_largeur};
    SDL_Rect rectangle_destination = {0, 0, rectangle_longueur, rectangle_largeur};
    structure_pour_cercle cercle = {renderer, {0, 0, 0, 255}, 0, 0, 0};
    structure_pour_ligne ligne = {0, 0, 0, 0};
    structure_pour_bouton bouton_help = {0, 0, 0, 0};
    structure_pour_bouton bouton_eole_gauche = {0, 0, 0, 0};
    structure_pour_bouton bouton_eole_droite = {0, 0, 0, 0};
    structure_pour_bouton bouton_pandore = {0, 0, 0, 0};
    structure_pour_bouton bouton_hades = {0, 0, 0, 0};
    structure_pour_bouton bouton_zeus = {0, 0, 0, 0};
    int utilise_zeus = 0;
    int offset_menu = 0.08 * ecran.longueur;
    int longueur_dernier_rectangle = rectangle_longueur + (ecran_utilisable.longueur - (10 * rectangle_longueur));
    int energie_joueur_1 = 0;
    int energie_joueur_2 = 0;
    int limite_des_boutons[6][4] = {{0, 0, 0, 0},
                                    {0, 0, 0, 0},
                                    {0, 0, 0, 0},
                                    {0, 0, 0, 0},
                                    {0, 0, 0, 0},
                                    {0, 0, 0, 0}};
    // Modification Gaia
    int menu_r = 255;
    int menu_g = 255;
    int menu_b = 255;
    int menu_h = 1; // active le changement de couleur pour le haut de la fenetre.

    // initialisation pour les couleurs
    int palette = 3;

    // Charger la police
    TTF_Font *font =
        TTF_OpenFont(FONT_PATH_ARIAL, 24);
    structure_pour_texte texte = {renderer, "lorem ipsum", font, {0, 0, 0, 0}, 100, 100};

    // Initialisation du tableau de musique
    Mix_Music *musique = NULL;
    const char *tableau_musique[] = {"waiting.wav",
                                     "tense.wav",
                                     "epic.wav"};
    int numero_musique = 0;

    musique = jouer_musique(tableau_musique[numero_musique], &musique);

    // Score
    int score_joueur_1 = 0;
    int score_joueur_2 = 0;
    int numero_manche = 1;

    // Manche
    const char *manche_sans_numero = "Manche";
    int tour_joueur_prochaine_manche = 2;

    while (!quitter)
    {
        frameStart = SDL_GetTicks();
        // Rafraichissement si nécessaire
        // On setup la couleur du fond
        SDL_SetRenderDrawColor(renderer, menu_r, menu_g, menu_b, 255);

        // On repeint l'entierete de la fenetre avec la couleur du fond
        SDL_RenderClear(renderer);

        // AFFICHAGE DE RECTANGLE A PARTIR DE : renderer, couelur, position et taille
        // structure_pour_rectangle rectangle = {renderer, 255, 0, 0, 20, 200, 150, 400, 300};
        // dessin_rectangle_contour(rectangle);

        // AFFICHAGE DE TEXTE A PARTIR DE : message , couleur et position
        // structure_pour_texte texte = {"Hello World !", {0, 255, 0, 0} , 100, 100};
        // render_text(renderer, texte.texte, font, texte.couleur, texte.position_x, texte.position_y);

        // Dessin
        for (int pos_y = 0; pos_y < 7; pos_y++)
        {
            for (int pos_x = 0; pos_x < 10; pos_x++)
            {

                // Dessin des cases
                // Vide = blanc

                if (pos_y != 0 || menu_h == 0)
                {
                    // taille des rectangles
                    rectangle.largeur = rectangle_largeur;
                    rectangle.longueur = rectangle_longueur;

                    // Positionnement des cases
                    rectangle.position_x = pos_x * rectangle_longueur + offset_menu;
                    rectangle.position_y = pos_y * rectangle_largeur;

                    // Correction des arrondis
                    if (pos_x == 9)
                    {
                        rectangle.longueur = longueur_dernier_rectangle;
                    }

                    rectangle.couleur.r = 255;
                    rectangle.couleur.g = 255;
                    rectangle.couleur.b = 255;
                    dessin_rectangle_rempli(rectangle);
                }

                // Joueur 1 = rouge
                if (tableau_etat_cellule[pos_y][pos_x] == 1)
                {
                    // Positionnement des cases
                    cercle.centre_x = pos_x * rectangle_longueur + 0.5 * rectangle_longueur + offset_menu;
                    cercle.centre_y = pos_y * rectangle_largeur + 0.5 * rectangle_largeur;

                    // determination du rayon pour le contour
                    if (rectangle_largeur < rectangle_longueur)
                    {
                        cercle.rayon = (rectangle_largeur / 2) * 0.95;
                    }
                    else
                    {
                        cercle.rayon = (rectangle_longueur / 2) * 0.95;
                    }

                    cercle.couleur = changer_couleur(cercle.couleur, 1, palette, tour_joueur);

                    // Contour Plus foncée
                    cercle.couleur.r = cercle.couleur.r * 0.7;
                    cercle.couleur.g = cercle.couleur.g * 0.7;
                    cercle.couleur.b = cercle.couleur.b * 0.7;

                    // Dessin du contour du jeton
                    dessiner_cellule(cercle, tour_joueur, palette, 1, 1);

                    // Interieur du jeton
                    if (rectangle_largeur < rectangle_longueur)
                    {
                        cercle.rayon = (rectangle_largeur / 2) * 0.85;
                    }
                    else
                    {
                        cercle.rayon = (rectangle_longueur / 2) * 0.85;
                    }

                    // Interieur normal
                    // détermination de la couleur
                    cercle.couleur = changer_couleur(cercle.couleur, 1, palette, tour_joueur);

                    // Dessin de l'interieur du jeton
                    dessiner_cellule(cercle, tour_joueur, palette, 1, 0);
                }
                // Joueur 2 = bleu
                else if (tableau_etat_cellule[pos_y][pos_x] == 2)
                {
                    // Positionnement des cases
                    cercle.centre_x = pos_x * rectangle_longueur + (int)(0.5 * rectangle_longueur) + offset_menu;
                    cercle.centre_y = pos_y * rectangle_largeur + 0.5 * rectangle_largeur;

                    // determination du rayon
                    if (rectangle_largeur < rectangle_longueur)
                    {
                        cercle.rayon = (rectangle_largeur / 2) * 0.95;
                    }
                    else
                    {
                        cercle.rayon = (rectangle_longueur / 2) * 0.95;
                    }

                    cercle.couleur = changer_couleur(cercle.couleur, 2, palette, tour_joueur);

                    // Contour Plus foncée
                    cercle.couleur.r = cercle.couleur.r * 0.7;
                    cercle.couleur.g = cercle.couleur.g * 0.7;
                    cercle.couleur.b = cercle.couleur.b * 0.7;

                    dessiner_cellule(cercle, tour_joueur, palette, 2, 1);

                    // Interieur du jeton
                    if (rectangle_largeur < rectangle_longueur)
                    {
                        cercle.rayon = (rectangle_largeur / 2) * 0.85;
                    }
                    else
                    {
                        cercle.rayon = (rectangle_longueur / 2) * 0.85;
                    }

                    // Interieur normal
                    // détermination de la couleur
                    cercle.couleur = changer_couleur(cercle.couleur, 2, palette, tour_joueur);

                    // Dessin de l'interieur du jeton
                    dessiner_cellule(cercle, tour_joueur, palette, 2, 0);
                }
                else if (tableau_etat_cellule[pos_y][pos_x] == 99)
                {
                    // Positionnement des éclairs
                    rectangle_destination.x = pos_x * rectangle_longueur + offset_menu;
                    rectangle_destination.y = pos_y * rectangle_largeur;

                    // taille
                    rectangle_destination.h = rectangle_largeur;
                    rectangle_destination.w = rectangle_longueur;

                    SDL_RenderCopy(renderer, texture_eclair, NULL, &rectangle_destination);
                }

                if (pos_y != 0)
                {

                    // taille des rectagles
                    rectangle.largeur = rectangle_largeur;
                    rectangle.longueur = rectangle_longueur;

                    // Positionnement des cases
                    rectangle.position_x = pos_x * rectangle_longueur + offset_menu;
                    rectangle.position_y = pos_y * rectangle_largeur;

                    // Correction des arrondis
                    if (pos_x == 9)
                    {
                        rectangle.longueur = longueur_dernier_rectangle;
                    }

                    // Dessin du contour
                    rectangle.couleur.r = 0;
                    rectangle.couleur.g = 0;
                    rectangle.couleur.b = 0;
                    dessin_rectangle_contour(rectangle);
                }

                //  Systeme de gestion de fps.

                // si l'attente entre chaque frame est trop courte pour avoir
                // le nombre de fps désiré, on fait une attente de juste assez de temps.
                // En clair : on bride la boucle et on limite le nombre de FPS pour pas que
                // le programme prenne trop de RAM.
                frameTime = SDL_GetTicks() - frameStart;
                if (frameDelay > frameTime)
                {
                    SDL_Delay(frameDelay - frameTime);
                }
            }
        }

        // Dessin du texte au milieu
        char *tableau_message_a_afficher[5] = {"Egalite", "Joueur 1", "Joueur 2", "Joueur 1 Gagne", "Joueur 2 Gagne"};
        strcpy(texte.message, tableau_message_a_afficher[tour_joueur]);
        texte.couleur.r = 0;
        texte.couleur.g = 0;
        texte.couleur.b = 0;
        // Recuperation de la taille du texte 1
        TTF_CloseFont(texte.police);
        texte.police = TTF_OpenFont(FONT_PATH_ARIAL, 24);
        SDL_Rect taille_texte = recuperer_taille_texte(texte);
        // Mise a jour de l'emplacement du texte au centre
        texte.position_x = (int)(6 * rectangle_longueur) - (taille_texte.w / 2) + offset_menu;
        texte.position_y = (rectangle_largeur / 2) - (taille_texte.h / 2);
        dessin_texte(texte);

        // dessin de Au tour de : au dessus
        if (tour_joueur == 1 || tour_joueur == 2)
        {
            strcpy(texte.message, "Au tour de :");
        }
        else
        {
            strcpy(texte.message, "Partie Terminée");
        }
        taille_texte = recuperer_taille_texte(texte);
        texte.position_x = (int)(4 * rectangle_longueur) - (taille_texte.w / 2) + offset_menu;
        texte.position_y = (rectangle_largeur / 2) - (taille_texte.h / 2);
        dessin_texte(texte);

        // MENU FIXE

        // Barre énergie 1
        rectangle.position_x = 0.02 * ecran.longueur;
        rectangle.position_y = rectangle_largeur - 1;
        rectangle.longueur = 0.04 * ecran.longueur;
        rectangle.largeur = (6 * rectangle_largeur) + 2;
        rectangle.couleur.r = 255;
        rectangle.couleur.g = 255;
        rectangle.couleur.b = 255;
        dessin_rectangle_rempli(rectangle);
        rectangle.couleur.r = 0;
        rectangle.couleur.g = 0;
        rectangle.couleur.b = 0;
        dessin_rectangle_contour(rectangle);

        rectangle.position_x += 1;
        rectangle.longueur -= 2;
        rectangle.largeur = rectangle_largeur;

        if (overdrive == 1)
        {
            rectangle.couleur.r = 255;
            rectangle.couleur.g = 0;
            rectangle.couleur.b = 0;
        }
        else
        {
            rectangle.couleur.r = 0;
            rectangle.couleur.g = 255;
            rectangle.couleur.b = 0;
        }

        for (int pos_y_energie_1 = 0; pos_y_energie_1 < energie_joueur_1; pos_y_energie_1++)
        {
            rectangle.position_y = (6 * rectangle_largeur) - (pos_y_energie_1 * rectangle_largeur);
            dessin_rectangle_rempli(rectangle);
        }

        ligne.xd = 0.02 * ecran.longueur;
        ligne.xa = (0.06 * ecran.longueur) - 1;
        for (int ligne_y = 0; ligne_y < 5; ligne_y++)
        {
            ligne.yd = (2 * rectangle_largeur) + (ligne_y * rectangle_largeur);
            ligne.ya = ligne.yd;
            dessine_ligne(renderer, ligne);
        }

        strcpy(texte.message, "J1");
        taille_texte = recuperer_taille_texte(texte);
        texte.position_y = (int)(rectangle_largeur * 0.75) - (taille_texte.h / 2);
        texte.position_x = (int)(0.04 * ecran.longueur) - (taille_texte.w / 2);
        dessin_texte(texte);

        if (overdrive == 1)
        {
            strcpy(texte.message, "Overdrive !");
            taille_texte = recuperer_taille_texte(texte);
            texte.position_x = (int)(5 * rectangle_longueur) - (taille_texte.w / 2) + offset_menu;
            texte.position_y = (taille_texte.h / 2);
            dessin_texte(texte);
        }

        // Barre énergie 2

        rectangle.position_x = 0.94 * ecran.longueur;
        rectangle.position_y = rectangle_largeur - 1;
        rectangle.longueur = 0.04 * ecran.longueur;
        rectangle.largeur = (6 * rectangle_largeur) + 2;
        rectangle.couleur.r = 255;
        rectangle.couleur.g = 255;
        rectangle.couleur.b = 255;
        dessin_rectangle_rempli(rectangle);
        rectangle.couleur.r = 0;
        rectangle.couleur.g = 0;
        rectangle.couleur.b = 0;
        dessin_rectangle_contour(rectangle);

        rectangle.position_x += 1;
        rectangle.longueur -= 2;
        rectangle.largeur = rectangle_largeur;

        if (overdrive == 1)
        {
            rectangle.couleur.r = 255;
            rectangle.couleur.g = 0;
            rectangle.couleur.b = 0;
        }
        else
        {
            rectangle.couleur.r = 0;
            rectangle.couleur.g = 255;
            rectangle.couleur.b = 0;
        }

        for (int pos_y_energie_2 = 0; pos_y_energie_2 < energie_joueur_2; pos_y_energie_2++)
        {
            rectangle.position_y = (6 * rectangle_largeur) - (pos_y_energie_2 * rectangle_largeur);
            dessin_rectangle_rempli(rectangle);
        }

        ligne.xd = 0.94 * ecran.longueur;
        ligne.xa = (0.98 * ecran.longueur) - 1;
        for (int ligne_y = 0; ligne_y < 5; ligne_y++)
        {
            ligne.yd = (2 * rectangle_largeur) + (ligne_y * rectangle_largeur);
            ligne.ya = ligne.yd;
            dessine_ligne(renderer, ligne);
        }

        strcpy(texte.message, "J2");
        taille_texte = recuperer_taille_texte(texte);
        texte.position_y = (int)(rectangle_largeur * 0.75) - (taille_texte.h / 2);
        texte.position_x = (int)(0.96 * ecran.longueur) - (taille_texte.w / 2);
        dessin_texte(texte);

        // boutons

        // Help
        rectangle.largeur = rectangle_largeur / 2;
        rectangle.longueur = rectangle_longueur / 2;
        rectangle.position_x = 0;
        rectangle.position_y = (ecran.hauteur - rectangle.largeur);
        rectangle.couleur.r = 0;
        rectangle.couleur.g = 0;
        rectangle.couleur.b = 0;

        rectangle_destination.h = rectangle.largeur;
        rectangle_destination.w = rectangle.longueur;
        rectangle_destination.x = rectangle.position_x;
        rectangle_destination.y = rectangle.position_y;
        SDL_RenderCopy(renderer, texture_aide, NULL, &rectangle_destination);

        dessin_rectangle_contour(rectangle);

        bouton_help.xd = rectangle.position_x;
        bouton_help.yd = rectangle.position_y;
        bouton_help.xa = rectangle.position_x + rectangle.longueur;
        bouton_help.ya = rectangle.position_y + rectangle.largeur;

        // eole gauche
        rectangle.largeur = rectangle_largeur / 3;
        rectangle.longueur = rectangle_longueur / 3;
        rectangle.position_x = (offset_menu) + (4.33 * rectangle_longueur);
        rectangle.position_y = (ecran.hauteur - (1.33 * rectangle.largeur));

        rectangle_destination.h = rectangle.largeur;
        rectangle_destination.w = rectangle.longueur;
        rectangle_destination.x = rectangle.position_x;
        rectangle_destination.y = rectangle.position_y;
        SDL_RenderCopy(renderer, texture_eole_gauche, NULL, &rectangle_destination);

        rectangle.couleur.r = 0;
        rectangle.couleur.g = 0;
        rectangle.couleur.b = 0;

        if (((tour_joueur == 1 && energie_joueur_1 >= 3) || (tour_joueur == 2 && energie_joueur_2 >= 3)) && utilise_zeus == 0)
        {
            dessin_rectangle_contour(rectangle);
        }
        else
        {
            dessin_rectangle_rempli(rectangle);
        }

        bouton_eole_gauche.xd = rectangle.position_x;
        bouton_eole_gauche.yd = rectangle.position_y;
        bouton_eole_gauche.xa = rectangle.position_x + rectangle.longueur;
        bouton_eole_gauche.ya = rectangle.position_y + rectangle.largeur;

        // eole droite
        rectangle.largeur = rectangle_largeur / 3;
        rectangle.longueur = rectangle_longueur / 3;
        rectangle.position_x = (offset_menu) + (5.33 * rectangle_longueur);
        rectangle.position_y = (ecran.hauteur - (1.33 * rectangle.largeur));

        rectangle_destination.h = rectangle.largeur;
        rectangle_destination.w = rectangle.longueur;
        rectangle_destination.x = rectangle.position_x;
        rectangle_destination.y = rectangle.position_y;
        SDL_RenderCopy(renderer, texture_eole_droite, NULL, &rectangle_destination);

        rectangle.couleur.r = 0;
        rectangle.couleur.g = 0;
        rectangle.couleur.b = 0;

        if (((tour_joueur == 1 && energie_joueur_1 >= 3) || (tour_joueur == 2 && energie_joueur_2 >= 3)) && utilise_zeus == 0)
        {
            dessin_rectangle_contour(rectangle);
        }
        else
        {
            dessin_rectangle_rempli(rectangle);
        }

        bouton_eole_droite.xd = rectangle.position_x;
        bouton_eole_droite.yd = rectangle.position_y;
        bouton_eole_droite.xa = rectangle.position_x + rectangle.longueur;
        bouton_eole_droite.ya = rectangle.position_y + rectangle.largeur;

        //  Pandore
        rectangle.largeur = rectangle_largeur / 3;
        rectangle.longueur = rectangle_longueur / 3;
        rectangle.position_x = (offset_menu) + (7 * rectangle_longueur) - (rectangle.longueur / 2);
        rectangle.position_y = (ecran.hauteur - (1.33 * rectangle.largeur));

        rectangle_destination.h = rectangle.largeur;
        rectangle_destination.w = rectangle.longueur;
        rectangle_destination.x = rectangle.position_x;
        rectangle_destination.y = rectangle.position_y;
        SDL_RenderCopy(renderer, texture_pandore, NULL, &rectangle_destination);

        rectangle.couleur.r = 0;
        rectangle.couleur.g = 0;
        rectangle.couleur.b = 0;

        if (((tour_joueur == 1 && energie_joueur_1 >= 4) || (tour_joueur == 2 && energie_joueur_2 >= 4)) && utilise_zeus == 0)
        {
            dessin_rectangle_contour(rectangle);
        }
        else
        {
            dessin_rectangle_rempli(rectangle);
        }

        bouton_pandore.xd = rectangle.position_x;
        bouton_pandore.yd = rectangle.position_y;
        bouton_pandore.xa = rectangle.position_x + rectangle.longueur;
        bouton_pandore.ya = rectangle.position_y + rectangle.largeur;

        // hades
        rectangle.largeur = rectangle_largeur / 3;
        rectangle.longueur = rectangle_longueur / 3;
        rectangle.position_x = (offset_menu) + (8.33 * rectangle_longueur);
        rectangle.position_y = (ecran.hauteur - (1.33 * rectangle.largeur));

        rectangle_destination.h = rectangle.largeur;
        rectangle_destination.w = rectangle.longueur;
        rectangle_destination.x = rectangle.position_x;
        rectangle_destination.y = rectangle.position_y;
        SDL_RenderCopy(renderer, texture_hades, NULL, &rectangle_destination);

        rectangle.couleur.r = 0;
        rectangle.couleur.g = 0;
        rectangle.couleur.b = 0;

        if (((tour_joueur == 1 && energie_joueur_1 >= 5) || (tour_joueur == 2 && energie_joueur_2 >= 5)) && utilise_zeus == 0)
        {
            dessin_rectangle_contour(rectangle);
        }
        else
        {
            dessin_rectangle_rempli(rectangle);
        }

        bouton_hades.xd = rectangle.position_x;
        bouton_hades.yd = rectangle.position_y;
        bouton_hades.xa = rectangle.position_x + rectangle.longueur;
        bouton_hades.ya = rectangle.position_y + rectangle.largeur;

        // zeus
        rectangle.largeur = rectangle_largeur / 3;
        rectangle.longueur = rectangle_longueur / 3;
        rectangle.position_x = (offset_menu) + (9.33 * rectangle_longueur);
        rectangle.position_y = (ecran.hauteur - (1.33 * rectangle.largeur));

        rectangle_destination.h = rectangle.largeur;
        rectangle_destination.w = rectangle.longueur;
        rectangle_destination.x = rectangle.position_x;
        rectangle_destination.y = rectangle.position_y;
        SDL_RenderCopy(renderer, texture_zeus_spell, NULL, &rectangle_destination);

        rectangle.couleur.r = 0;
        rectangle.couleur.g = 0;
        rectangle.couleur.b = 0;

        if ((tour_joueur == 1 && energie_joueur_1 >= 5) || (tour_joueur == 2 && energie_joueur_2 >= 5))
        {
            dessin_rectangle_contour(rectangle);
        }
        else
        {
            dessin_rectangle_rempli(rectangle);
        }

        bouton_zeus.xd = rectangle.position_x;
        bouton_zeus.yd = rectangle.position_y;
        bouton_zeus.xa = rectangle.position_x + rectangle.longueur;
        bouton_zeus.ya = rectangle.position_y + rectangle.largeur;

        // lignes de démarcation
        ligne.yd = 7 * rectangle_largeur;
        ligne.ya = ecran.hauteur;
        for (int pos_x_demarcation = 0; pos_x_demarcation < 3; pos_x_demarcation++)
        {
            ligne.xd = (offset_menu) + (4 * rectangle_longueur) + (pos_x_demarcation * 2 * rectangle_longueur);
            ligne.xa = ligne.xd;
            dessine_ligne(renderer, ligne);

            ligne.xd -= 1;
            ligne.xa = ligne.xd;
            dessine_ligne(renderer, ligne);
        }

        ligne.xd = (offset_menu) + (4 * rectangle_longueur) + (5 * rectangle_longueur) + (longueur_dernier_rectangle)-1;
        ligne.xa = ligne.xd;
        dessine_ligne(renderer, ligne);

        // prix des sorts (energie)
        rectangle.largeur = rectangle_largeur / 4;
        rectangle.longueur = rectangle_longueur / 4;
        rectangle.position_y = (ecran_utilisable.hauteur);
        for (int pos_x_prix = 0; pos_x_prix < 3; pos_x_prix++)
        {
            rectangle.position_x = (offset_menu) + (((5.083) + 2 * pos_x_prix) * rectangle_longueur);

            if (overdrive == 1)
            {
                rectangle.couleur.r = 255;
                rectangle.couleur.g = 0;
                rectangle.couleur.b = 0;
            }
            else
            {
                rectangle.couleur.r = 0;
                rectangle.couleur.g = 255;
                rectangle.couleur.b = 0;
            }
            
            dessin_rectangle_rempli(rectangle);
            rectangle.couleur.r = 0;
            rectangle.couleur.g = 0;
            rectangle.couleur.b = 0;
            dessin_rectangle_contour(rectangle);
        }

        // prix des sorts (texte)
        TTF_CloseFont(texte.police);
        texte.police = TTF_OpenFont(FONT_PATH_ARIAL, 15);
        texte.couleur.r = 0;
        texte.couleur.g = 0;
        texte.couleur.b = 0;

        strcpy(texte.message, "3 x");
        taille_texte = recuperer_taille_texte(texte);
        texte.position_y = (ecran_utilisable.hauteur) + (rectangle_largeur / 8) - (0.5 * taille_texte.h);
        texte.position_x = (offset_menu) + (4.9 * rectangle_longueur) - (0.5 * taille_texte.w);
        dessin_texte(texte);

        strcpy(texte.message, "4 x");
        taille_texte = recuperer_taille_texte(texte);
        texte.position_y = (ecran_utilisable.hauteur) + (rectangle_largeur / 8) - (0.5 * taille_texte.h);
        texte.position_x = (offset_menu) + (6.9 * rectangle_longueur) - (0.5 * taille_texte.w);
        dessin_texte(texte);

        strcpy(texte.message, "5 x");
        taille_texte = recuperer_taille_texte(texte);
        texte.position_y = (ecran_utilisable.hauteur) + (rectangle_largeur / 8) - (0.5 * taille_texte.h);
        texte.position_x = (offset_menu) + (8.9 * rectangle_longueur) - (0.5 * taille_texte.w);
        dessin_texte(texte);

        // texte

        TTF_CloseFont(texte.police);
        texte.police = TTF_OpenFont(FONT_PATH_ARIAL, 15);

        char manche_a_afficher[10];
        sprintf(manche_a_afficher, "%s %d", manche_sans_numero, numero_manche);
        strcpy(texte.message, manche_a_afficher);
        taille_texte = recuperer_taille_texte(texte);
        texte.position_y = (int)(((0.933 * ecran.hauteur)) - (taille_texte.h / 2));
        texte.position_x = (int)(((2 * rectangle_longueur) - (taille_texte.w / 2))) + offset_menu;
        dessin_texte(texte);

        TTF_CloseFont(texte.police);
        texte.police = TTF_OpenFont(FONT_PATH_ARIAL, 30);

        strcpy(texte.message, "|");
        taille_texte = recuperer_taille_texte(texte);
        texte.position_y = (int)(((0.966 * ecran.hauteur)) - (taille_texte.h / 2));
        texte.position_x = (int)(((2 * rectangle_longueur) - (taille_texte.w / 2))) + offset_menu;
        dessin_texte(texte);

        char score_a_afficher[3]; // Assurez-vous que le tableau est assez grand
        texte.couleur = changer_couleur(texte.couleur, 2, palette, tour_joueur);
        sprintf(score_a_afficher, "%d", score_joueur_2); // Convertit l'entier en chaîne
        strcpy(texte.message, score_a_afficher);         // Copie la chaîne dans le message
        taille_texte = recuperer_taille_texte(texte);
        texte.position_y = (int)(((0.966 * ecran.hauteur)) - (taille_texte.h / 2));
        texte.position_x = (int)(((2.5 * rectangle_longueur) - (taille_texte.w / 2))) + offset_menu;
        dessin_texte(texte);

        texte.couleur = changer_couleur(texte.couleur, 1, palette, tour_joueur);
        sprintf(score_a_afficher, "%d", score_joueur_1); // Convertit l'entier en chaîne
        strcpy(texte.message, score_a_afficher);         // Copie la chaîne dans le message
        taille_texte = recuperer_taille_texte(texte);
        texte.position_y = (int)(((0.966 * ecran.hauteur)) - (taille_texte.h / 2));
        texte.position_x = (int)(((1.5 * rectangle_longueur) - (taille_texte.w / 2))) + offset_menu;
        dessin_texte(texte);

        // on affiche un jeton la ou il sera si on clique
        int souris_x, souris_y;
        SDL_GetMouseState(&souris_x, &souris_y);
        // si la souris est dans la zone de jeu et que on es pas en pahse danimation et que la partie continue
        if (souris_x < (0.92 * ecran.longueur) && souris_x > (offset_menu) && souris_y <= ecran_utilisable.hauteur && en_animation == 0 && (tour_joueur == 1 || tour_joueur == 2))
        {
            // on regarde si on utilise zeus. Si c'est le cas, on affiche un petit rectangle a la place du cercle

            if (utilise_zeus == 0)
            {
                // on affiche un cercle de la couleur du joueur, tout en haut
                // Positionnement des cases

                cercle.centre_y = 0.5 * rectangle_largeur;

                if (mode_affichage == 0)
                {
                    // suit la position de la souris
                    cercle.centre_x = souris_x;
                }
                else
                {
                    // est calé sur les colonnes
                    cercle.centre_x = ((((souris_x - (offset_menu)) / rectangle_longueur) * rectangle_longueur) + 0.5 * rectangle_longueur + offset_menu);

                    // Correction des arrondis
                    if (cercle.centre_x > (offset_menu + ecran_utilisable.longueur))
                    {
                        cercle.centre_x = cercle.centre_x - rectangle_longueur;
                    }
                }

                // determination du rayon
                if (rectangle_largeur < rectangle_longueur)
                {
                    cercle.rayon = (rectangle_largeur / 2) * 0.95;
                }
                else
                {
                    cercle.rayon = (rectangle_longueur / 2) * 0.95;
                }

                // détermination de la couleur
                if (tour_joueur == 1)
                {
                    cercle.couleur = changer_couleur(cercle.couleur, 1, palette, tour_joueur);
                }
                else
                {
                    cercle.couleur = changer_couleur(cercle.couleur, 2, palette, tour_joueur);
                }

                // Contour Plus foncée
                cercle.couleur.r = cercle.couleur.r * 0.7;
                cercle.couleur.g = cercle.couleur.g * 0.7;
                cercle.couleur.b = cercle.couleur.b * 0.7;

                // Dessin du contour du jeton
                dessiner_cellule(cercle, tour_joueur, palette, tour_joueur, 1);

                // Interieur du jeton
                if (rectangle_largeur < rectangle_longueur)
                {
                    cercle.rayon = (rectangle_largeur / 2) * 0.85;
                }
                else
                {
                    cercle.rayon = (rectangle_longueur / 2) * 0.85;
                }

                // Interieur normal
                // détermination de la couleur
                if (tour_joueur == 1)
                {
                    cercle.couleur = changer_couleur(cercle.couleur, 1, palette, tour_joueur);
                }
                else
                {
                    cercle.couleur = changer_couleur(cercle.couleur, 2, palette, tour_joueur);
                }

                // Dessin de l'interieur du jeton
                dessiner_cellule(cercle, tour_joueur, palette, tour_joueur, 0);
            }
            else
            {
                // on definit un rectangle de destination dans leque sera affiché l'éclair, tout en haut

                if (mode_affichage == 0)
                {
                    // suit la position de la souris
                    rectangle_destination.x = souris_x - (0.5 * rectangle_largeur);
                }
                else
                {
                    // est calé sur les colonnes
                    rectangle_destination.x = (((souris_x - offset_menu) / rectangle_longueur) + 1) * rectangle_longueur;

                    // Correction des arrondis
                    if (rectangle_destination.x + 50 > (1104))
                    {
                        rectangle_destination.x = rectangle_destination.x - rectangle_longueur;
                    }
                }

                rectangle_destination.y = 0;

                // taille
                rectangle_destination.h = rectangle_largeur;
                rectangle_destination.w = rectangle_longueur;

                // Afficher la texture à la position et taille spécifiées
                SDL_RenderCopy(renderer, texture_eclair, NULL, &rectangle_destination);
            }
        }

        SDL_RenderPresent(renderer);

        //  Systeme de gestion de fps.

        // si l'attente entre chaque frame est trop courte pour avoir
        // le nombre de fps désiré, on fait une attente de juste assez de temps.
        // En clair : on bride la boucle et on limite le nombre de FPS pour pas que
        // le programme prenne trop de RAM.
        frameTime = SDL_GetTicks() - frameStart;
        if (frameDelay > frameTime)
        {
            SDL_Delay(frameDelay - frameTime);
        }

        // Gestion des événements en attente
        while (SDL_PollEvent(&event))
        {

            //  Systeme de gestion de fps.

            // si l'attente entre chaque frame est trop courte pour avoir
            // le nombre de fps désiré, on fait une attente de juste assez de temps.
            // En clair : on bride la boucle et on limite le nombre de FPS pour pas que
            // le programme prenne trop de RAM.
            frameTime = SDL_GetTicks() - frameStart;
            if (frameDelay > frameTime)
            {
                SDL_Delay(frameDelay - frameTime);
            }

            if (event.type == SDL_QUIT)
            {
                // Quitter la boucle
                quitter = 1;
            }
            //
            // Gestion des événements souris
            //

            // si clique de souris on récupère les coordonnées de la cellule
            // et on la fait changer detat (0 : vide, 1 : joueur 1 , 2 : joueur 2)
            else if (event.type == SDL_MOUSEBUTTONDOWN)
            {

                int x, y;
                SDL_GetMouseState(&x, &y);
                // On regarde si le clic a eu lieu ans la zone de jeu
                if (y < ecran_utilisable.hauteur && x < (ecran_utilisable.longueur + offset_menu) && x > (offset_menu))
                {

                    x = (x - (offset_menu)) / rectangle_longueur;
                    y = 0;

                    // cORRECTION DES ARRONDIS
                    if (x > 9)
                    {
                        x = 9;
                    }

                    // on regarde si on est en mode zeus ou pas
                    if (utilise_zeus == 0)
                    {

                        // on regarde si la colonne sélectionnée est deja remplie
                        int colonne_remplie = 1;
                        for (int pos_y = 1; pos_y < 7; pos_y++)
                        {
                            if (tableau_etat_cellule[pos_y][x] == 0)
                            {
                                colonne_remplie = 0;
                            }
                        }

                        // Un clic change la cellule selon le tour, seulement si on t pas en phase d'animation
                        // et que la colonne ne soit pas deja entierelent prise
                        if (tour_joueur == 1 && tableau_etat_cellule[y][x] == 0 && en_animation == 0 && colonne_remplie == 0)
                        {
                            tableau_etat_cellule[y][x] = 1;

                            if ((overdrive == 1) && (energie_joueur_1 < 999))
                            {
                                energie_joueur_1 += 2;
                            }
                            else if ((energie_joueur_1 < 6))
                            {
                                energie_joueur_1 += 1;
                            }

                            tour_joueur = 2;
                        }
                        else if (tour_joueur == 2 && tableau_etat_cellule[y][x] == 0 && en_animation == 0 && colonne_remplie == 0)
                        {
                            tableau_etat_cellule[y][x] = 2;

                            if ((overdrive == 1) && (energie_joueur_2 < 999))
                            {
                                energie_joueur_2 += 2;
                            }
                            else if ((energie_joueur_2 < 6))
                            {
                                energie_joueur_2 += 1;
                            }

                            tour_joueur = 1;
                        }
                    }
                    // utilise zeus
                    else
                    {
                        pouvoir_zeus(tableau_etat_cellule, x);
                        utilise_zeus = 0;
                        if (tour_joueur == 1)
                        {
                            energie_joueur_1 -= 5;
                            tour_joueur = 2;
                        }
                        else if (tour_joueur == 2)
                        {
                            energie_joueur_2 -= 5;
                            tour_joueur = 1;
                        }
                    }
                }
                // si le clic n'est pas dans la zone de jeu, peut etre qu'il est sur un des boutons ?
                else
                {
                    if (y > bouton_help.yd && y < bouton_help.ya && x > bouton_help.xd && x < bouton_help.xa)
                    {
                        // fait le bouton help
                        // printf("x souris : %d | y souris : %d | barre possible de x : [%d:%d] | barre possible de y : [%d:%d]\n", x, y, bouton_help.xd, bouton_help.xa, bouton_help.yd, bouton_help.ya);
                        int dans_menu_aide = 1;
                        texte.couleur.r = 0;
                        texte.couleur.g = 0;
                        texte.couleur.b = 0;
                        while (dans_menu_aide == 1)
                        {
                            // On recouvre l'écran
                            SDL_SetRenderDrawColor(renderer, menu_r, menu_b, menu_g, 255);
                            SDL_RenderClear(renderer);

                            int hauteur_lignes = ecran.hauteur / 26;
                            int taille_alinea = ecran.longueur / 10;

                            TTF_CloseFont(texte.police);
                            texte.police = TTF_OpenFont(FONT_PATH_ARIAL, 30);

                            strcpy(texte.message, "REGLES");
                            taille_texte = recuperer_taille_texte(texte);
                            texte.position_y = (3 * hauteur_lignes);
                            texte.position_x = (1 * taille_alinea);
                            dessin_texte(texte);

                            strcpy(texte.message, "EXTENSION OLYMPUS");
                            taille_texte = recuperer_taille_texte(texte);
                            texte.position_y = (7 * hauteur_lignes);
                            texte.position_x = (1 * taille_alinea);
                            dessin_texte(texte);

                            strcpy(texte.message, "BOITE A OUTILS");
                            taille_texte = recuperer_taille_texte(texte);
                            texte.position_y = (15 * hauteur_lignes);
                            texte.position_x = (1 * taille_alinea);
                            dessin_texte(texte);

                            TTF_CloseFont(texte.police);
                            texte.police = TTF_OpenFont(FONT_PATH_ARIAL, 25);

                            strcpy(texte.message, "Cliquez sur une colonne pour y déposer un jeton.");
                            taille_texte = recuperer_taille_texte(texte);
                            texte.position_y = (4 * hauteur_lignes);
                            texte.position_x = (2 * taille_alinea);
                            dessin_texte(texte);

                            strcpy(texte.message, "Alignez 4 jetons de votre couleur pour gagner !");
                            taille_texte = recuperer_taille_texte(texte);
                            texte.position_y = (5 * hauteur_lignes);
                            texte.position_x = (2 * taille_alinea);
                            dessin_texte(texte);

                            strcpy(texte.message, "Vous gagnez 1 d'énergie (barre verte) à chaque tours.");
                            taille_texte = recuperer_taille_texte(texte);
                            texte.position_y = (8 * hauteur_lignes);
                            texte.position_x = (2 * taille_alinea);
                            dessin_texte(texte);

                            strcpy(texte.message, "Dépensez votre énergie en cliquant sur les boutons de sorts.");
                            taille_texte = recuperer_taille_texte(texte);
                            texte.position_y = (9 * hauteur_lignes);
                            texte.position_x = (2 * taille_alinea);
                            dessin_texte(texte);

                            strcpy(texte.message, "Eole : déplace les jetons pouvant l\'être vers la gauche/droite [3]");
                            taille_texte = recuperer_taille_texte(texte);
                            texte.position_y = (10 * hauteur_lignes);
                            texte.position_x = (3 * taille_alinea);
                            dessin_texte(texte);

                            strcpy(texte.message, "Pandore : déclenche un effet aléatoire parmis 20 disponibles [4]");
                            taille_texte = recuperer_taille_texte(texte);
                            texte.position_y = (11 * hauteur_lignes);
                            texte.position_x = (3 * taille_alinea);
                            dessin_texte(texte);

                            strcpy(texte.message, "Hades : détruit tout les jetons de la ligne du bas [5]");
                            taille_texte = recuperer_taille_texte(texte);
                            texte.position_y = (12 * hauteur_lignes);
                            texte.position_x = (3 * taille_alinea);
                            dessin_texte(texte);

                            strcpy(texte.message, "Zeus : cliquez sur une colonne pour détruire ses jetons [5]");
                            taille_texte = recuperer_taille_texte(texte);
                            texte.position_y = (13 * hauteur_lignes);
                            texte.position_x = (3 * taille_alinea);
                            dessin_texte(texte);

                            strcpy(texte.message, "e/r : diminue/augmente la composante rouge de la couleur du menu");
                            taille_texte = recuperer_taille_texte(texte);
                            texte.position_y = (16 * hauteur_lignes);
                            texte.position_x = (2 * taille_alinea);
                            dessin_texte(texte);

                            strcpy(texte.message, "f/g : diminue/augmente la composante verte de la couleur du menu");
                            taille_texte = recuperer_taille_texte(texte);
                            texte.position_y = (17 * hauteur_lignes);
                            texte.position_x = (2 * taille_alinea);
                            dessin_texte(texte);

                            strcpy(texte.message, "v/b : diminue/augmente la composante bleue de la couleur du menu");
                            taille_texte = recuperer_taille_texte(texte);
                            texte.position_y = (18 * hauteur_lignes);
                            texte.position_x = (2 * taille_alinea);
                            dessin_texte(texte);

                            strcpy(texte.message, "p : change la palette de couleur des jetons");
                            taille_texte = recuperer_taille_texte(texte);
                            texte.position_y = (19 * hauteur_lignes);
                            texte.position_x = (2 * taille_alinea);
                            dessin_texte(texte);

                            strcpy(texte.message, "m : change la musique");
                            taille_texte = recuperer_taille_texte(texte);
                            texte.position_y = (20 * hauteur_lignes);
                            texte.position_x = (2 * taille_alinea);
                            dessin_texte(texte);

                            strcpy(texte.message, "n : commence une nouvelle manche");
                            taille_texte = recuperer_taille_texte(texte);
                            texte.position_y = (21 * hauteur_lignes);
                            texte.position_x = (2 * taille_alinea);
                            dessin_texte(texte);

                            strcpy(texte.message, "s : change le style de déplacement du jeton à poser");
                            taille_texte = recuperer_taille_texte(texte);
                            texte.position_y = (22 * hauteur_lignes);
                            texte.position_x = (2 * taille_alinea);
                            dessin_texte(texte);

                            strcpy(texte.message, "h : utilise la couleur du menu, en haut du plateau");
                            taille_texte = recuperer_taille_texte(texte);
                            texte.position_y = (23 * hauteur_lignes);
                            texte.position_x = (2 * taille_alinea);
                            dessin_texte(texte);

                            strcpy(texte.message, "q : quitter le menu d'aide");
                            taille_texte = recuperer_taille_texte(texte);
                            texte.position_y = (24 * hauteur_lignes);
                            texte.position_x = (2 * taille_alinea);
                            dessin_texte(texte);

                            // eole gauche
                            rectangle.largeur = rectangle_largeur / 3;
                            rectangle.longueur = rectangle_longueur / 3;
                            rectangle.position_x = (2.33 * taille_alinea);
                            rectangle.position_y = (10 * hauteur_lignes);

                            rectangle_destination.h = rectangle.largeur;
                            rectangle_destination.w = rectangle.longueur;
                            rectangle_destination.x = rectangle.position_x;
                            rectangle_destination.y = rectangle.position_y;
                            SDL_RenderCopy(renderer, texture_eole_gauche, NULL, &rectangle_destination);

                            rectangle.couleur.r = 0;
                            rectangle.couleur.g = 0;
                            rectangle.couleur.b = 0;
                            dessin_rectangle_contour(rectangle);
                            // eole droite
                            rectangle.largeur = rectangle_largeur / 3;
                            rectangle.longueur = rectangle_longueur / 3;
                            rectangle.position_x = (2.66 * taille_alinea);
                            rectangle.position_y = (10 * hauteur_lignes);

                            rectangle_destination.h = rectangle.largeur;
                            rectangle_destination.w = rectangle.longueur;
                            rectangle_destination.x = rectangle.position_x;
                            rectangle_destination.y = rectangle.position_y;
                            SDL_RenderCopy(renderer, texture_eole_droite, NULL, &rectangle_destination);

                            rectangle.couleur.r = 0;
                            rectangle.couleur.g = 0;
                            rectangle.couleur.b = 0;
                            dessin_rectangle_contour(rectangle);
                            //  Pandore
                            rectangle.largeur = rectangle_largeur / 3;
                            rectangle.longueur = rectangle_longueur / 3;
                            rectangle.position_x = (2.66 * taille_alinea);
                            rectangle.position_y = (11 * hauteur_lignes);

                            rectangle_destination.h = rectangle.largeur;
                            rectangle_destination.w = rectangle.longueur;
                            rectangle_destination.x = rectangle.position_x;
                            rectangle_destination.y = rectangle.position_y;
                            SDL_RenderCopy(renderer, texture_pandore, NULL, &rectangle_destination);

                            rectangle.couleur.r = 0;
                            rectangle.couleur.g = 0;
                            rectangle.couleur.b = 0;
                            dessin_rectangle_contour(rectangle);
                            // hades
                            rectangle.largeur = rectangle_largeur / 3;
                            rectangle.longueur = rectangle_longueur / 3;
                            rectangle.position_x = (2.66 * taille_alinea);
                            rectangle.position_y = (12 * hauteur_lignes);

                            rectangle_destination.h = rectangle.largeur;
                            rectangle_destination.w = rectangle.longueur;
                            rectangle_destination.x = rectangle.position_x;
                            rectangle_destination.y = rectangle.position_y;
                            SDL_RenderCopy(renderer, texture_hades, NULL, &rectangle_destination);

                            rectangle.couleur.r = 0;
                            rectangle.couleur.g = 0;
                            rectangle.couleur.b = 0;
                            dessin_rectangle_contour(rectangle);
                            // zeus
                            rectangle.largeur = rectangle_largeur / 3;
                            rectangle.longueur = rectangle_longueur / 3;
                            rectangle.position_x = (2.66 * taille_alinea);
                            rectangle.position_y = (13 * hauteur_lignes);

                            rectangle_destination.h = rectangle.largeur;
                            rectangle_destination.w = rectangle.longueur;
                            rectangle_destination.x = rectangle.position_x;
                            rectangle_destination.y = rectangle.position_y;
                            SDL_RenderCopy(renderer, texture_zeus_spell, NULL, &rectangle_destination);

                            rectangle.couleur.r = 0;
                            rectangle.couleur.g = 0;
                            rectangle.couleur.b = 0;
                            dessin_rectangle_contour(rectangle);

                            // Jetons d'exemple
                            // joueuer 1
                            // Positionnement des cases
                            cercle.centre_x = 8 * rectangle_longueur + (int)(0.5 * rectangle_longueur) + offset_menu;
                            cercle.centre_y = 1 * rectangle_largeur + 0.5 * rectangle_largeur;

                            // determination du rayon
                            if (rectangle_largeur < rectangle_longueur)
                            {
                                cercle.rayon = (rectangle_largeur / 2) * 0.95;
                            }
                            else
                            {
                                cercle.rayon = (rectangle_longueur / 2) * 0.95;
                            }

                            cercle.couleur = changer_couleur(cercle.couleur, 1, palette, tour_joueur);

                            // Contour Plus foncée
                            cercle.couleur.r = cercle.couleur.r * 0.7;
                            cercle.couleur.g = cercle.couleur.g * 0.7;
                            cercle.couleur.b = cercle.couleur.b * 0.7;

                            dessiner_cellule(cercle, tour_joueur, palette, 1, 1);

                            // Interieur du jeton
                            if (rectangle_largeur < rectangle_longueur)
                            {
                                cercle.rayon = (rectangle_largeur / 2) * 0.85;
                            }
                            else
                            {
                                cercle.rayon = (rectangle_longueur / 2) * 0.85;
                            }

                            // Interieur normal
                            // détermination de la couleur
                            cercle.couleur = changer_couleur(cercle.couleur, 1, palette, tour_joueur);

                            // Dessin de l'interieur du jeton
                            dessiner_cellule(cercle, tour_joueur, palette, 1, 0);

                            // joueur 2
                            // Positionnement des cases
                            cercle.centre_x = 9 * rectangle_longueur + (int)(0.5 * rectangle_longueur) + offset_menu;
                            cercle.centre_y = 1 * rectangle_largeur + 0.5 * rectangle_largeur;

                            // determination du rayon
                            if (rectangle_largeur < rectangle_longueur)
                            {
                                cercle.rayon = (rectangle_largeur / 2) * 0.95;
                            }
                            else
                            {
                                cercle.rayon = (rectangle_longueur / 2) * 0.95;
                            }

                            cercle.couleur = changer_couleur(cercle.couleur, 2, palette, tour_joueur);

                            // Contour Plus foncée
                            cercle.couleur.r = cercle.couleur.r * 0.7;
                            cercle.couleur.g = cercle.couleur.g * 0.7;
                            cercle.couleur.b = cercle.couleur.b * 0.7;

                            dessiner_cellule(cercle, tour_joueur, palette, 2, 1);

                            // Interieur du jeton
                            if (rectangle_largeur < rectangle_longueur)
                            {
                                cercle.rayon = (rectangle_largeur / 2) * 0.85;
                            }
                            else
                            {
                                cercle.rayon = (rectangle_longueur / 2) * 0.85;
                            }

                            // Interieur normal
                            // détermination de la couleur
                            cercle.couleur = changer_couleur(cercle.couleur, 2, palette, tour_joueur);

                            // Dessin de l'interieur du jeton
                            dessiner_cellule(cercle, tour_joueur, palette, 2, 0);

                            // Fin jeton d'exemple

                            // on affiche un jeton la ou il sera si on clique
                            int souris_x, souris_y;
                            SDL_GetMouseState(&souris_x, &souris_y);
                            // si la souris est dans la zone de jeu et que on es pas en pahse danimation et que la partie continue
                            if (souris_x < (0.92 * ecran.longueur) && souris_x > (offset_menu) && souris_y <= ecran_utilisable.hauteur && en_animation == 0 && (tour_joueur == 1 || tour_joueur == 2))
                            {
                                // on regarde si on utilise zeus. Si c'est le cas, on affiche un petit rectangle a la place du cercle

                                if (utilise_zeus == 0)
                                {
                                    // on affiche un cercle de la couleur du joueur, tout en haut
                                    // Positionnement des cases

                                    cercle.centre_y = 0.5 * rectangle_largeur;

                                    if (mode_affichage == 0)
                                    {
                                        // suit la position de la souris
                                        cercle.centre_x = souris_x;
                                    }
                                    else
                                    {
                                        // est calé sur les colonnes
                                        cercle.centre_x = ((((souris_x - (offset_menu)) / rectangle_longueur) * rectangle_longueur) + 0.5 * rectangle_longueur + offset_menu);

                                        // Correction des arrondis
                                        if (cercle.centre_x > (offset_menu + ecran_utilisable.longueur))
                                        {
                                            cercle.centre_x = cercle.centre_x - rectangle_longueur;
                                        }
                                    }

                                    // determination du rayon
                                    if (rectangle_largeur < rectangle_longueur)
                                    {
                                        cercle.rayon = (rectangle_largeur / 2) * 0.95;
                                    }
                                    else
                                    {
                                        cercle.rayon = (rectangle_longueur / 2) * 0.95;
                                    }

                                    // détermination de la couleur
                                    if (tour_joueur == 1)
                                    {
                                        cercle.couleur = changer_couleur(cercle.couleur, 1, palette, tour_joueur);
                                    }
                                    else
                                    {
                                        cercle.couleur = changer_couleur(cercle.couleur, 2, palette, tour_joueur);
                                    }

                                    // Contour Plus foncée
                                    cercle.couleur.r = cercle.couleur.r * 0.7;
                                    cercle.couleur.g = cercle.couleur.g * 0.7;
                                    cercle.couleur.b = cercle.couleur.b * 0.7;

                                    // Dessin du contour du jeton
                                    dessiner_cellule(cercle, tour_joueur, palette, tour_joueur, 1);

                                    // Interieur du jeton
                                    if (rectangle_largeur < rectangle_longueur)
                                    {
                                        cercle.rayon = (rectangle_largeur / 2) * 0.85;
                                    }
                                    else
                                    {
                                        cercle.rayon = (rectangle_longueur / 2) * 0.85;
                                    }

                                    // Interieur normal
                                    // détermination de la couleur
                                    if (tour_joueur == 1)
                                    {
                                        cercle.couleur = changer_couleur(cercle.couleur, 1, palette, tour_joueur);
                                    }
                                    else
                                    {
                                        cercle.couleur = changer_couleur(cercle.couleur, 2, palette, tour_joueur);
                                    }

                                    // Dessin de l'interieur du jeton
                                    dessiner_cellule(cercle, tour_joueur, palette, tour_joueur, 0);
                                }
                            }

                            //
                            // regles :
                            //   cliquer sur une colonne pour y déposer un jeton
                            //   alignez 4 jetons de votre couleur pour gagner !
                            //
                            // extension olympus :
                            //   vous gagnez 1 d'énergie a chaque tours
                            //   dépensez votre énergie en cliquants sur les sorts
                            //      éole : déplace les jetons pouvant letre vers la gauche ou la droite
                            //      pandore : déclenche un effet aléatoire parmis 6 disponibles
                            //      hades : détruit la ligne du bas
                            //      zeus : cliquez sur une colonne pour détruire ses jetons
                            //
                            // boite a outils :
                            //   e/r : diminue/augmente la couleur rouge du menu
                            //   f/g : diminue/augmente la couleur verte du menu
                            //   v/b : diminue/augmente la couleur bleue du menu
                            //     p : change la palette de couleur des jetons
                            //     m : change la musique
                            //     n : commence une nouvelle manche
                            //     s : change le style de déplacement du jeton à poser
                            //     h : utilise la couleur du menu en haut du plateau
                            //     q : quitter le menu d'aide
                            //

                            SDL_RenderPresent(renderer); // Afficher le rendu

                            // Gestion des événements dans le menu d'aide
                            while (SDL_PollEvent(&event_dans_menu_aide))
                            {
                                if (event_dans_menu_aide.type == SDL_QUIT)
                                {
                                    quitter = 1;        // Quitter le programme
                                    dans_menu_aide = 0; // Sortir de la boucle d'aide
                                }
                                else if (event_dans_menu_aide.type == SDL_KEYDOWN && event_dans_menu_aide.key.keysym.sym == SDLK_q)
                                {
                                    dans_menu_aide = 0; // Quitter le menu d'aide
                                }
                                else if (event_dans_menu_aide.type == SDL_KEYDOWN && event_dans_menu_aide.key.keysym.sym == SDLK_LSHIFT)
                                {

                                    overdrive = (overdrive + 1) % 2; // Aciver le mode overdrive (recup energie *2, energie max 999)

                                    if ((energie_joueur_1 >= 7))
                                    {
                                        energie_joueur_1 = 6;
                                    }
                                    if ((energie_joueur_2 >= 7))
                                    {
                                        energie_joueur_2 = 6;
                                    }
                                }
                                else if (event_dans_menu_aide.type == SDL_KEYDOWN && event_dans_menu_aide.key.keysym.sym == SDLK_p)
                                {
                                    // Change la couleur
                                    palette = (palette + 1) % 7;
                                }
                                else if (event_dans_menu_aide.type == SDL_KEYDOWN && event_dans_menu_aide.key.keysym.sym == SDLK_m)
                                {
                                    // Change la musique
                                    numero_musique = (numero_musique + 1) % (sizeof(tableau_musique) / sizeof(tableau_musique[0]));
                                    musique = jouer_musique(tableau_musique[numero_musique], &musique);
                                }
                                else if (event_dans_menu_aide.type == SDL_KEYDOWN && event_dans_menu_aide.key.keysym.sym == SDLK_r)
                                {
                                    // augmente la couleur rouge du menu
                                    menu_r = (menu_r + 1) % 256;
                                }
                                else if (event_dans_menu_aide.type == SDL_KEYDOWN && event_dans_menu_aide.key.keysym.sym == SDLK_e)
                                {
                                    // diminue la couleur rouge du menu
                                    menu_r = (menu_r - 1) % 256;
                                }
                                else if (event_dans_menu_aide.type == SDL_KEYDOWN && event_dans_menu_aide.key.keysym.sym == SDLK_g)
                                {
                                    // augmente la couleur verte du menu
                                    menu_g = (menu_g + 1) % 256;
                                }
                                else if (event_dans_menu_aide.type == SDL_KEYDOWN && event_dans_menu_aide.key.keysym.sym == SDLK_f)
                                {
                                    // diminue la couleur verte du menu
                                    menu_g = (menu_g - 1) % 256;
                                }
                                else if (event_dans_menu_aide.type == SDL_KEYDOWN && event_dans_menu_aide.key.keysym.sym == SDLK_b)
                                {
                                    // augmente la couleur bleue du menu
                                    menu_b = (menu_b + 1) % 256;
                                }
                                else if (event_dans_menu_aide.type == SDL_KEYDOWN && event_dans_menu_aide.key.keysym.sym == SDLK_v)
                                {
                                    // diminue la couleur bleue du menu
                                    menu_b = (menu_b - 1) % 256;
                                }
                                else if (event_dans_menu_aide.type == SDL_KEYDOWN && event_dans_menu_aide.key.keysym.sym == SDLK_s)
                                {
                                    // Change le mode de suivi des jetons a poser
                                    mode_affichage = (mode_affichage + 1) % 2;
                                }
                            }
                        }
                    }
                    else if ((y > bouton_eole_gauche.yd && y < bouton_eole_gauche.ya && x > bouton_eole_gauche.xd && x < bouton_eole_gauche.xa) && utilise_zeus == 0)
                    {
                        // fait le bouton eole gauche
                        if ((energie_joueur_1 >= 3 && tour_joueur == 1))
                        {
                            pouvoir_eole_gauche(tableau_etat_cellule, en_animation);
                            energie_joueur_1 -= 3;
                            tour_joueur = 2;
                        }
                        else if ((energie_joueur_2 >= 3 && tour_joueur == 2))
                        {
                            pouvoir_eole_gauche(tableau_etat_cellule, en_animation);
                            energie_joueur_2 -= 3;
                            tour_joueur = 1;
                        }
                    }
                    else if ((y > bouton_eole_droite.yd && y < bouton_eole_droite.ya && x > bouton_eole_droite.xd && x < bouton_eole_droite.xa) && utilise_zeus == 0)
                    {
                        // fait le bouton eole droite
                        if ((energie_joueur_1 >= 3 && tour_joueur == 1))
                        {
                            pouvoir_eole_droite(tableau_etat_cellule, en_animation);
                            energie_joueur_1 -= 3;
                            tour_joueur = 2;
                        }
                        else if ((energie_joueur_2 >= 3 && tour_joueur == 2))
                        {
                            pouvoir_eole_droite(tableau_etat_cellule, en_animation);
                            energie_joueur_2 -= 3;
                            tour_joueur = 1;
                        }
                    }
                    else if ((y > bouton_pandore.yd && y < bouton_pandore.ya && x > bouton_pandore.xd && x < bouton_pandore.xa) && utilise_zeus == 0)
                    {
                        if ((energie_joueur_1 >= 4 && tour_joueur == 1) || (energie_joueur_2 >= 4 && tour_joueur == 2))
                        {

                            int nombre_pandore = 19;

                            nombre_pandore = nombre_aleatoire(1, 20);

                            if (tour_joueur == 1)
                            {
                                energie_joueur_1 -= 4;
                            }
                            else
                            {
                                energie_joueur_2 -= 4;
                            }

                            if (nombre_pandore == 1)
                            {
                                if (tour_joueur == 1)
                                {
                                    tour_joueur = 4;
                                }
                                else
                                {
                                    tour_joueur = 3;
                                }
                            }
                            else if (nombre_pandore == 2)
                            {
                                energie_joueur_1 -= 2;
                                if (energie_joueur_1 < 0)
                                {
                                    energie_joueur_1 = 0;
                                }

                                energie_joueur_2 -= 2;
                                if (energie_joueur_2 < 0)
                                {
                                    energie_joueur_2 = 0;
                                }
                            }
                            else if (nombre_pandore == 3)
                            {
                                if (tour_joueur == 1)
                                {
                                    energie_joueur_1 = 0;
                                }
                                else
                                {
                                    energie_joueur_2 = 0;
                                }
                            }
                            else if (nombre_pandore == 4)
                            {
                                if (tour_joueur == 1)
                                {
                                    energie_joueur_2 += 2;
                                }
                                else
                                {
                                    energie_joueur_1 += 2;
                                }

                                if (energie_joueur_1 > 6)
                                {
                                    energie_joueur_1 = 6;
                                }
                                else if (energie_joueur_2 > 6)
                                {
                                    energie_joueur_2 = 6;
                                }
                            }
                            else if (nombre_pandore == 5)
                            {
                                if (tour_joueur == 1)
                                {
                                    tour_joueur = 2;
                                }
                                else
                                {
                                    tour_joueur = 1;
                                }
                            }
                            else if (nombre_pandore == 6)
                            {
                                pouvoir_hades(tableau_etat_cellule);

                                int colonne_remplie = 1;
                                for (int pos_y = 1; pos_y < 7; pos_y++)
                                {
                                    if (tableau_etat_cellule[pos_y][5] == 0)
                                    {
                                        colonne_remplie = 0;
                                    }
                                }
                                if (colonne_remplie == 0)
                                {
                                    if (tour_joueur == 1)
                                    {
                                        tableau_etat_cellule[0][5] = 2;
                                    }
                                    else
                                    {
                                        tableau_etat_cellule[0][5] = 1;
                                    }
                                }
                            }
                            else if (nombre_pandore == 7)
                            {
                                if (tour_joueur == 1)
                                {
                                    energie_joueur_1 += 4;
                                }
                                else
                                {
                                    energie_joueur_2 += 4;
                                }
                            }
                            else if (nombre_pandore == 8)
                            {
                                reset_grille(tableau_etat_cellule);
                            }
                            else if (nombre_pandore == 9)
                            {
                                pouvoir_hades(tableau_etat_cellule);
                            }
                            else if (nombre_pandore == 10)
                            {
                                if (tour_joueur == 1)
                                {
                                    energie_joueur_1 += 4;
                                    tour_joueur = 2;
                                }
                                else
                                {
                                    energie_joueur_2 += 4;
                                    tour_joueur = 1;
                                }
                            }
                            else if (nombre_pandore == 11)
                            {
                                en_animation = pouvoir_eole_droite(tableau_etat_cellule, en_animation);
                            }
                            else if (nombre_pandore == 12)
                            {
                                en_animation = pouvoir_eole_gauche(tableau_etat_cellule, en_animation);
                            }
                            else if (nombre_pandore == 13)
                            {
                                pouvoir_hades(tableau_etat_cellule);

                                int colonne_remplie = 1;
                                for (int pos_y = 1; pos_y < 7; pos_y++)
                                {
                                    if (tableau_etat_cellule[pos_y][5] == 0)
                                    {
                                        colonne_remplie = 0;
                                    }
                                }
                                if (colonne_remplie == 0)
                                {
                                    if (tour_joueur == 1)
                                    {
                                        tableau_etat_cellule[0][5] = 1;
                                    }
                                    else
                                    {
                                        tableau_etat_cellule[0][5] = 2;
                                    }
                                }
                            }
                            else if (nombre_pandore == 14)
                            {
                                if (tour_joueur == 1)
                                {
                                    energie_joueur_2 = 0;
                                }
                                else
                                {
                                    energie_joueur_1 = 0;
                                }
                            }
                            else if (nombre_pandore == 15)
                            {
                                en_animation = pouvoir_eole_gauche(tableau_etat_cellule, en_animation);
                                en_animation = pouvoir_eole_droite(tableau_etat_cellule, en_animation);
                                pouvoir_hades(tableau_etat_cellule);
                                en_animation = pouvoir_eole_gauche(tableau_etat_cellule, en_animation);
                                en_animation = pouvoir_eole_droite(tableau_etat_cellule, en_animation);
                            }
                            else if (nombre_pandore == 16)
                            {
                                tableau_etat_cellule[0][0] = 99;
                                tableau_etat_cellule[0][2] = 99;
                                tableau_etat_cellule[0][4] = 99;
                                tableau_etat_cellule[0][6] = 99;
                                tableau_etat_cellule[0][8] = 99;
                            }
                            else if (nombre_pandore == 17)
                            {
                                tableau_etat_cellule[0][1] = 99;
                                tableau_etat_cellule[0][3] = 99;
                                tableau_etat_cellule[0][5] = 99;
                                tableau_etat_cellule[0][7] = 99;
                                tableau_etat_cellule[0][9] = 99;
                            }
                            else if (nombre_pandore == 18)
                            {
                                en_animation = pouvoir_eole_gauche(tableau_etat_cellule, en_animation);
                                en_animation = pouvoir_eole_droite(tableau_etat_cellule, en_animation);
                            }
                            else if (nombre_pandore == 19)
                            {
                                pouvoir_hades(tableau_etat_cellule);
                                pouvoir_hades(tableau_etat_cellule);
                                tableau_etat_cellule[0][0] = 99;
                                tableau_etat_cellule[0][9] = 99;
                                en_animation = pouvoir_eole_gauche(tableau_etat_cellule, en_animation);
                                en_animation = pouvoir_eole_gauche(tableau_etat_cellule, en_animation);
                                en_animation = pouvoir_eole_droite(tableau_etat_cellule, en_animation);
                                en_animation = pouvoir_eole_droite(tableau_etat_cellule, en_animation);
                            }
                            else if (nombre_pandore == 20)
                            {
                                if (tour_joueur == 1)
                                {
                                    tour_joueur = 3;
                                }
                                else
                                {
                                    tour_joueur = 4;
                                }
                            }

                            if (nombre_pandore != 1 && nombre_pandore != 20)
                            {
                                if (tour_joueur == 1)
                                {
                                    tour_joueur = 2;
                                }
                                else
                                {
                                    tour_joueur = 1;
                                }
                            }
                        }
                        // fait le bouton pandore
                        // 1 perd la manche V
                        // 2 - 2 énergie a tout le monde V
                        // 3 perd toute son énergie V
                        // 4 donne 2 énergie a l'adversaire V
                        // 5 (ne fais rien (energie perdue)) V
                        // 6 hades puis pose jeton adverse sur colonne 5 V
                        // 7 ne fais rien (pas energie perdue) V
                        // 8 reinitialise le plateau V
                        // 9 hades V
                        // 10 ne fais rien (pas energie perdue, pas passe tour) V
                        // 11 eole droite V
                        // 12 eole gauche V
                        // 13 hades pus pose jeton a soi sur colonne 5 V
                        // 14 tombe l'énergie adverse V
                        // 15 éole  droite  gauche V
                        // 16 zeus sur les colonnes pair V
                        // 17 zeus sur les colonnes impair V
                        // 18 éole gauche droite hades gauche droite  V
                        // 19 double hades double zeus double eole gauche droite V
                        // 20 gagne la manche V
                    }
                    else if ((y > bouton_hades.yd && y < bouton_hades.ya && x > bouton_hades.xd && x < bouton_hades.xa) && utilise_zeus == 0)
                    {
                        // fait le bouton hades
                        if ((energie_joueur_1 >= 5 && tour_joueur == 1))
                        {
                            pouvoir_hades(tableau_etat_cellule);
                            energie_joueur_1 -= 5;
                            tour_joueur = 2;
                        }
                        else if ((energie_joueur_2 >= 5 && tour_joueur == 2))
                        {
                            pouvoir_hades(tableau_etat_cellule);
                            energie_joueur_2 -= 5;
                            tour_joueur = 1;
                        }
                    }
                    else if (y > bouton_zeus.yd && y < bouton_zeus.ya && x > bouton_zeus.xd && x < bouton_zeus.xa)
                    {
                        // fait le bouton zeus
                        // en mode destruction ou pas
                        if (utilise_zeus == 0 && ((energie_joueur_1 >= 5 && tour_joueur == 1) || (energie_joueur_2 >= 5 && tour_joueur == 2)))
                        {
                            utilise_zeus = 1;
                        }
                        else
                        {
                            utilise_zeus = 0;
                        }
                    }
                }
            }
            else if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_n)
            {
                // Reset la grille
                reset_grille(tableau_etat_cellule);
                numero_manche += 1;
                points_ont_ete_ajoute = 0;

                // Punition pour abandon
                if (tour_joueur == 1)
                {
                    score_joueur_2 = (score_joueur_2 + 1) % 1000;
                }
                else if (tour_joueur == 2)
                {
                    score_joueur_1 = (score_joueur_1 + 1) % 1000;
                }

                tour_joueur = tour_joueur_prochaine_manche;

                if (tour_joueur_prochaine_manche == 1)
                {
                    tour_joueur_prochaine_manche = 2;
                }
                else
                {
                    tour_joueur_prochaine_manche = 1;
                }

                energie_joueur_1 = 0;
                energie_joueur_2 = 0;
            }
            else if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_p)
            {
                // Change la couleur
                palette = (palette + 1) % 7;
            }
            else if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_t)
            {
                // bouton pour tester des fonctionnalitées
            }
            else if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_LSHIFT)
            {

                overdrive = (overdrive + 1) % 2; // Aciver le mode overdrive (recup energie *2, energie max 999)

                if ((energie_joueur_1 >= 7))
                {
                    energie_joueur_1 = 6;
                }
                if ((energie_joueur_2 >= 7))
                {
                    energie_joueur_2 = 6;
                }
            }
            else if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_m)
            {
                // Change la musique
                numero_musique = (numero_musique + 1) % (sizeof(tableau_musique) / sizeof(tableau_musique[0]));
                musique = jouer_musique(tableau_musique[numero_musique], &musique);
            }
            else if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_s)
            {
                // Change le mode de suivi des jetons a poser
                mode_affichage = (mode_affichage + 1) % 2;
            }
            else if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_r)
            {
                // augmente la couleur rouge du menu
                menu_r = (menu_r + 1) % 256;
            }
            else if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_e)
            {
                // diminue la couleur rouge du menu
                menu_r = (menu_r - 1) % 256;
            }
            else if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_g)
            {
                // augmente la couleur verte du menu
                menu_g = (menu_g + 1) % 256;
            }
            else if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_f)
            {
                // diminue la couleur verte du menu
                menu_g = (menu_g - 1) % 256;
            }
            else if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_b)
            {
                // augmente la couleur bleue du menu
                menu_b = (menu_b + 1) % 256;
            }
            else if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_v)
            {
                // diminue la couleur bleue du menu
                menu_b = (menu_b - 1) % 256;
            }
            else if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_h)
            {
                // active ou désactive l'affichage en hat de la couleur du menu
                menu_h = (menu_h + 1) % 2;
            }
        }

        // On descend tout les jetons qui doivent l'etre
        en_animation = descendre_jetons(tableau_etat_cellule, en_animation);

        // on checke si il y a un vainqueur, seulement si on est plus en phase d'animation
        if (en_animation == 0)
        {
            tour_joueur = checke_si_victoire(tableau_etat_cellule, tour_joueur);
        }

        // on rajoute les points, mais seulement une fois
        if (tour_joueur == 4 && points_ont_ete_ajoute == 0)
        {
            score_joueur_2 = (score_joueur_2 + 1) % 1000;
            points_ont_ete_ajoute = 1;
        }
        else if (tour_joueur == 3 && points_ont_ete_ajoute == 0)
        {
            score_joueur_1 = (score_joueur_1 + 1) % 1000;
            points_ont_ete_ajoute = 1;
        }

        // printf("%d,%d,%d\n", (offset_menu + ecran_utilisable.longueur), (int)(0.92 * ecran.longueur), (10 * rectangle_longueur) );
    }

    // Nettoyage
    SDL_DestroyTexture(texture_eclair);
    IMG_Quit();
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();

#ifndef _WIN32
    stop_musique(musique);
#endif

    return 0;
}
