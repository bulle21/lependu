#include "pendu.h"
// version maj dans github

// Structure pour représenter un mot et ses synonymes
struct S_MotSynonymes {
    	char *mot;           // Le mot principal
    	char **synonymes;    // Tableau de synonymes
    	int nb_synonymes;    // Nombre de synonymes
	};

// Structure pour le dictionnaire complet
struct S_DictionnaireSynonymes {
    	struct S_MotSynonymes *dico;  // Tableau de mots et synonymes
    	int nb_mots;         // Nombre total de mots
	};


// les globales
int 	record,score,max_erreurs,word_count;
char 	dicoName[LG_DICONAME],
	*mot_a_chercher,
     	**dictionary;
struct 	S_DictionnaireSynonymes *dicoS;


// Fonction pour crypter/décrypter une chaîne (utilise XOR)
void encrypt_decrypt(char *str) 
{
int i;

for(i = 0;str[i] != '\0';i ++) 
    str[i] ^= ENCRYPTION_KEY;
}

// Fonction modifiée pour écrire le score crypté
void ecrireScoreDansFichier(char *f) 
{
FILE 	*file, *temp;
char 	ligne[256], temp_filename[] = "scoresXXXXXX",
	decrypted_line[256],encrypted_line[256];
int  	fd,updated = 0;

// Créer un fichier temporaire avec mkstemp
fd = mkstemp(temp_filename);
if(fd == -1) {
    perror("Erreur lors de la création du fichier temporaire");
    return;
    }

// Ouvrir le fichier temporaire en mode écriture
temp = fdopen(fd, "w");
if(temp == NULL) {
    perror("Erreur lors de l'ouverture du fichier temporaire");
    close(fd);
    return;
    }

// Ouvrir le fichier des scores en lecture
file = fopen(FICHIER_DES_SCORES, "r");
if(file != NULL) {
    while(fgets(ligne, sizeof(ligne), file)) {
        // Retirer le saut de ligne pour le décryptage
        ligne[strcspn(ligne,"\n")] = '\0';
        
        // Décrypter la ligne pour la comparaison
        strcpy(decrypted_line,ligne);
        encrypt_decrypt(decrypted_line);

        // Vérifier si la ligne correspond au fichier
        if(strncmp(decrypted_line,f,strlen(f)) == 0 && decrypted_line[strlen(f)] == ':') {
            // Créer et crypter la nouvelle ligne
            snprintf(encrypted_line,sizeof(encrypted_line),"%s:Score:%d",f,score);
            encrypt_decrypt(encrypted_line);
            fprintf(temp,"%s\n",encrypted_line);
            updated = 1;
            } 
	else 
            fprintf(temp,"%s\n", ligne); // Garder la ligne cryptée originale
        }
    fclose(file);
    }

// Si aucune mise à jour n'a été faite, ajouter une nouvelle ligne cryptée
if(!updated) {
    snprintf(encrypted_line,sizeof(encrypted_line),"%s:Score:%d",f,score);
    encrypt_decrypt(encrypted_line);
    fprintf(temp,"%s\n",encrypted_line);
    }
fclose(temp);

// Remplacer le fichier principal avec le fichier temporaire
if(rename(temp_filename,FICHIER_DES_SCORES) != 0) {
    perror("Erreur lors du remplacement du fichier des scores");
    remove(temp_filename);
    }
}

// Fonction modifiée pour lire le score crypté
void lectureScoreDansFichier(char *f) 
{
FILE *file;
char ligne[256],decrypted_line[256],*token;

record = 0; // Valeur par défaut si aucun score trouvé

file = fopen(FICHIER_DES_SCORES, "r");
if(file != NULL) {
    while(fgets(ligne, sizeof(ligne), file)) {
        // Supprimer le saut de ligne
        ligne[strcspn(ligne, "\n")] = '\0';
            
        // Décrypter la ligne
        strcpy(decrypted_line,ligne);
        encrypt_decrypt(decrypted_line);

        // Extraire le nom du fichier
        token = strtok(decrypted_line,":");
        if(token != NULL && strcmp(token,f) == 0) {
            // Extraire le score
            token = strtok(NULL, ":");
            if(token != NULL && strcmp(token,"Score") == 0) {
                token = strtok(NULL,":");
                if(token != NULL) 
                    record = atoi(token);
                }
            break;
            }
        }
    fclose(file);
    }
}

// Fonction pour libérer la mémoire du dictionnaire
void liberer_dictionnaireS(dico)
struct S_DictionnaireSynonymes *dico; 
{
int i,j;

if(dico == NULL) 
	return;

for(i = 0;i < dico -> nb_mots;i ++) {
    free(dico -> dico[i].mot);
    for(j = 0;j < dico -> dico[i].nb_synonymes;j++) 
        free(dico -> dico[i].synonymes[j]);
    free(dico -> dico[i].synonymes);
    }
free(dico -> dico);
free(dico);
}

// Fonction pour charger le dictionnaire de synonymes
struct S_DictionnaireSynonymes *charger_synonymes(const char *nom_fichier) 
{
FILE 	*fichier;
char 	ligne[MAX_LIGNE],
	*token;
struct S_DictionnaireSynonymes *dico;
    
// Allouer la structure du dictionnaire
dico = (struct S_DictionnaireSynonymes *) malloc(sizeof(struct S_DictionnaireSynonymes));
if(dico == NULL) {
    perror("Erreur d'allocation mémoire pour le dictionnaire");
    return(NULL);
    }
    
// Initialiser le nombre de mots
dico -> nb_mots = 0;
dico -> dico = NULL;

// Ouvrir le fichier
fichier = fopen(nom_fichier,"r");
if(fichier == NULL) {
    perror("Erreur lors de l'ouverture du fichier");
    free(dico);
    return(NULL);
    }

// Premier passage pour compter le nombre de lignes
while(fgets(ligne,sizeof(ligne),fichier)) 
    (dico -> nb_mots) ++;

rewind(fichier);

// Allouer de la mémoire pour les mots
dico -> dico = (struct S_MotSynonymes *) malloc(dico->nb_mots * sizeof(struct S_MotSynonymes));

if(dico -> dico == NULL) {
    perror("Erreur d'allocation mémoire pour les mots");
    fclose(fichier);
    free(dico);
    return(NULL);
    }

// Réinitialiser le compteur
dico -> nb_mots = 0;

// Lire les lignes
while(fgets(ligne,sizeof(ligne),fichier)) {
    // Supprimer le saut de ligne
    ligne[strcspn(ligne,"\n")] = '\0';

    // Séparer les mots
    token = strtok(ligne,",");
    if(token == NULL) 
	    continue;

    // Allouer mémoire pour le mot principal
    dico -> dico[dico -> nb_mots].mot = strdup(token);
        
    // Allouer mémoire pour les synonymes
    dico -> dico[dico -> nb_mots].synonymes = (char **) malloc(MAX_MOTS * sizeof(char*));
    dico -> dico[dico -> nb_mots].nb_synonymes = 0;

    // Collecter les synonymes
    while((token = strtok(NULL, ",")) != NULL) {
        if(dico -> dico[dico -> nb_mots].nb_synonymes < MAX_MOTS) {
            dico -> dico[dico -> nb_mots].synonymes[dico -> dico[dico -> nb_mots].nb_synonymes] = strdup(token);
            dico -> dico[dico -> nb_mots].nb_synonymes++;
            }
        }

    dico->nb_mots ++;
    }

fclose(fichier);
return(dico);
}

// Fonction pour trouver un synonyme au hasard pour un mot donné
char *fct_synonyme(struct S_DictionnaireSynonymes *dico,const char *mot) 
{
int i,index;

if(dico == NULL) 
	return(NULL);

// Initialiser le générateur de nombres aléatoires
srand(time(NULL));

// Rechercher le mot dans le dictionnaire
for(i = 0;i < dico -> nb_mots;i++) {
	enlever_accents(dico -> dico[i].mot); // enlever accents eventuellment ... OH
    	if(strcasecmp(dico -> dico[i].mot,mot) == 0) {
        	// Si des synonymes existent
        	if(dico -> dico[i].nb_synonymes > 0) {
            		// Choisir un synonyme au hasard
            		index = rand() % dico -> dico[i].nb_synonymes;
            		return(strdup(dico -> dico[i].synonymes[index]));
            		}
        	break;
        	}
    	}
return(NULL);
}


char **read_dictionary(const char *filename, int *word_count) 
{
int 	i,fd, capacity;
char 	**words, *line_end, buffer[MAX_WORD_LENGTH];
ssize_t bytes_read;
off_t 	current_pos = 0;
    
if((fd = open(filename, O_RDONLY)) == -1) {
    perror("Erreur lors de l'ouverture du fichier");
    return NULL;
    }
    
// Allocation initiale du tableau de mots
words = (char **) malloc(INITIAL_CAPACITY * sizeof(char *));
capacity = INITIAL_CAPACITY;
*word_count = 0;
    
while((bytes_read = pread(fd, buffer,sizeof(buffer) - 1,current_pos)) > 0) {
    buffer[bytes_read] = '\0';
        
    // Recherche de la fin de ligne (0D0A)
    line_end = strstr(buffer,"\r\n");
    if(line_end) {
        *line_end = '\0';
            
        // Vérifier si nous avons besoin de réallouer
        if(*word_count >= capacity) {
            capacity *= 2;
            words = (char **) realloc(words, capacity * sizeof(char *));
            }
            
        // Allouer et copier le mot
        words[*word_count] = (char *) malloc(strlen(buffer) + 1);
            
        // Convertir en minuscules
        for(i = 0; buffer[i];i ++) 
            words[*word_count][i] = tolower(buffer[i]);
        words[*word_count][strlen(buffer)] = '\0';
            
        (*word_count)++;
            
        // Passer à la prochaine ligne
        current_pos += (line_end - buffer) + 2;
        } 
    else 
        break;
    }
    
close(fd);
return(words);
}

char *select_random_word(char **words, int word_count) 
{
int random_index;

if(word_count == 0) 
    return(NULL);
    
// Initialiser le générateur de nombres aléatoires
srand(time(NULL));
    
// Sélectionner un mot aléatoire
random_index = rand() % word_count;
return(words[random_index]);
}

void free_dictionary(char **words, int word_count) 
{
int i;

for(i = 0; i < word_count; i++) 
    free(words[i]);
free(words);
}

void enlever_accents(char *chaine) 
{
char *src = chaine;
char dest[256]; // Pour stocker la chaîne transformée
int  i = 0;

if(chaine == NULL) 
	return;

while(*src) {
    // Identifier les caractères accentués en UTF-8
    if((unsigned char) *src == 0xC3) { // Les caractères accentués commencent par 0xC3 en UTF-8
        switch((unsigned char)src[1]) {
            case 0xA0: case 0xA1: case 0xA2: case 0xA3: case 0xA4: case 0xA5: 
		    dest[i++] = 'a'; 
		    break;
            case 0xA8: case 0xA9: case 0xAA: case 0xAB: 
		    dest[i++] = 'e'; 
		    break;
            case 0xAC: case 0xAD: case 0xAE: case 0xAF: 
		    dest[i++] = 'i'; 
		    break;
            case 0xB2: case 0xB3: case 0xB4: case 0xB5: case 0xB6: 
		    dest[i++] = 'o'; 
		    break;
            case 0xB9: case 0xBA: case 0xBB: case 0xBC: 
		    dest[i++] = 'u'; 
		    break;
            case 0xBD: case 0xBE: 
		    dest[i++] = 'y'; 
		    break;
            case 0x87: dest[i++] = 'c'; 
		    break;
            default: 
		    break;
            }
        src += 2; // Sauter les deux octets du caractère UTF-8
    	} 
    else 
        dest[i ++] = *src ++; // Copier les caractères non accentués
    }

dest[i] = '\0'; // Terminer la chaîne
strcpy(chaine,dest); // Copier la chaîne transformée dans l'original
}


void dessiner_pendu(WINDOW *win,PenduEtat etape,int couleur) 
{
// Appliquer la couleur si spécifiée
if(couleur > 0) 
    wattron(win, COLOR_PAIR(couleur));

// Effacer la fenêtre avant de redessiner
wclear(win);
box(win,0,0);

mvwprintw(win,1,2,"Pendu :");

// Dessin de la potence (toujours affichée)
mvwprintw(win,2,10,"   +---+");
mvwprintw(win,3,10,"   |   |");
mvwprintw(win,4,10,"       |");
mvwprintw(win,5,10,"       |");
mvwprintw(win,6,10,"       |");
mvwprintw(win,7,10,"       |");

// Dessin progressif selon l'état
if(etape >= TETE) {
    	mvwprintw(win,4,10,"   O   |");
    	mvwprintw(win,5,10,"       |");
    	mvwprintw(win,6,10,"       |");
    	mvwprintw(win,7,10,"       |");
	}
	
if(etape >= CORPS) {
    	mvwprintw(win,4,10,"   O   |");
    	mvwprintw(win,5,10,"   |   |");
    	mvwprintw(win,6,10,"       |");
    	mvwprintw(win,7,10,"       |");
	}
	
if(etape >= BRAS_GAUCHE) {
      	mvwprintw(win,4,10,"   O   |");
	mvwprintw(win,5,10,"  /|   |");
       	mvwprintw(win,6,10,"       |");
       	mvwprintw(win,7,10,"       |");
    	}

if(etape >= BRAS_DROIT) {
       	mvwprintw(win,4,10,"   O   |");
       	mvwprintw(win,5,10,"  /|\\  |");
       	mvwprintw(win,6,10,"       |");
       	mvwprintw(win,7,10,"       |");
	}

if(etape >= JAMBE_GAUCHE) {
       	mvwprintw(win,4,10,"   O   |");
       	mvwprintw(win,5,10,"  /|\\  |");
       	mvwprintw(win,6,10,"  /    |");
       	mvwprintw(win,7,10,"       |");
	}

if(etape >= JAMBE_DROITE) {
       	mvwprintw(win,4, 10,"   O   |");
       	mvwprintw(win,5, 10,"  /|\\  |");
       	mvwprintw(win,6, 10,"  / \\  |");
       	mvwprintw(win,7, 10,"       |");
 	}

// Ligne de base (toujours affichée)
mvwprintw(win,8,10, "=========");

if(couleur > 0) 
        wattroff(win, COLOR_PAIR(couleur));

wrefresh(win);
}


// Ajout de la fonction pour faire clignoter le pendu
void faire_clignoter_pendu(WINDOW *win) 
{
int i = 0;
    
// Faire clignoter 5 fois
do	{
    // Effacer le pendu
    wclear(win);
    box(win, 0, 0);
    wrefresh(win);
    napms(250); // Pause de 500ms
    
    // Redessiner le pendu complet
    dessiner_pendu(win,COMPLET,4);
    wrefresh(win);
    napms(250); // Pause de 500ms
    } while(i++ < 2);

dessiner_pendu(win,COMPLET,0);
wrefresh(win);
}


// Fonction pour calcul dynamiquement les tentatives
int calcul_max_tentatives(const char *mot) 
{
int longueur = strlen(mot);

if(longueur <= 4) 
	return(4);        // Mots très courts
else if(longueur <= 6) 
	return(5);        // Mots courts
else if(longueur <= 8) 
	return(6);        // Mots moyens
else if(longueur <= 10) 
	return(7);        // Mots longs
return(8);                // Mots très longs
}

void finish(int n)
{
if(record < score)
	ecrireScoreDansFichier(dicoName);

// Libération mémoire et fermeture ncurses
liberer_dictionnaireS(dicoS);
free(mot_a_chercher);
free_dictionary(dictionary,word_count);

endwin();
exit(n);
}


int main(int n,char **t) 
{
int 	essais = 0,i,trouve,ch;
char 	choix,mot_affiche[MAX_WORD_LENGTH],
	rejouer, lettre_deja_saisie = 0,
	lettres_incorrectes[MAX_WRONG_LETTERS] = {0}; // Tableau pour stocker les lettres incorrectes
int 	nb_lettres_incorrectes = 0,erreurs = 0,lettres_trouvees = 0,total_lettres = 0;
char 	*synonyme;
    
if(n == 2) strcpy(dicoName,t[1]); else strcpy(dicoName,DICO); 

//decoupe des fichiers de mots dans un tableau en memoire avec des 0 en caractere terminateur
if((dictionary = read_dictionary(dicoName,&word_count)) == NULL) {
    fprintf(stderr, "impossible de lire le fichier %s\n", DICO);
    return(-1);
    }

// Charger le dictionnaire de synonymes
if((dicoS = charger_synonymes(SYNONYMES)) == NULL) {
    printf("Erreur de chargement du dictionnaire des synonymes.\n");
    return(-1);
    }

// lecture du score dans un fichier
record = score = 0;
lectureScoreDansFichier(dicoName);
			       
//les signaux ...
(void) signal(SIGINT, finish);           /* arrange interrupts to terminate */
signal(SIGABRT,finish);
signal(SIGQUIT,finish);
signal(SIGKILL,finish);
signal(SIGTERM,finish);
signal(SIGCONT,finish);

// Initialisation ncurses avec plus de contrôles
initscr();            // Initialise l'écran
start_color();        // Active les couleurs si disponibles
cbreak();             // Désactive le buffering de ligne
noecho();             // Désactive l'affichage des touches
keypad(stdscr, TRUE); // Active les touches spéciales
curs_set(0);          // Cache le curseur
    
use_default_colors(); // utilise les couleurs de fond par defaut
    
// Initialisation des couleurs
init_pair(1,COLOR_BLUE,-1);
init_pair(2,COLOR_BLUE,-1);
init_pair(3,COLOR_GREEN,-1);
init_pair(4,COLOR_RED,-1);
init_pair(5,COLOR_YELLOW,-1);

// Définir le fond de l'écran principal
bkgd(COLOR_PAIR(2));
clear();
refresh();

// Fenêtre principale
WINDOW *win_jeu = newwin(20,50,2,2);
wbkgd(win_jeu,COLOR_PAIR(1));
box(win_jeu,0,0);
    
// Fenêtre pour le pendu
WINDOW *win_pendu = newwin(10,30,2,55);
wbkgd(win_pendu, COLOR_PAIR(2));
box(win_pendu,0,0);

// Titre du jeu
mvwprintw(win_jeu,2,15,"JEU DU PENDU");
mvwprintw(win_jeu,18,35,"Score:%3d/%3d",score,essais);
mvwprintw(win_jeu,18,2,"Record:%3d",record);
    
// Fenêtre pour les lettres incorrectes
WINDOW *win_lettres_incorrectes = newwin(10,30,12,55);
wbkgd(win_lettres_incorrectes,COLOR_PAIR(2));
box(win_lettres_incorrectes,0,0);
mvwprintw(win_lettres_incorrectes,1,2,"Lettres incorrectes :");
    
// Fenêtre de fin 
WINDOW *win_fin = newwin(10,83,24,2);
wbkgd(win_fin, COLOR_PAIR(2));
box(win_fin,0,0);

do {

	// Choisir un mot aléatoirement
	mot_a_chercher = strdup(select_random_word(dictionary,word_count));
    
	// Chercher un synonyme 
	synonyme = fct_synonyme(dicoS,mot_a_chercher);

	// Initialisation du mot à deviner
	for(i = 0;i < strlen(mot_a_chercher);i ++) {
    		if(isalpha(mot_a_chercher[i])) 
        		mot_affiche[i] = '_'; // Masquer les lettres
     		else 
        		mot_affiche[i] = mot_a_chercher[i]; // Afficher directement les caractères spéciaux comme le tiret
		}
	mot_affiche[strlen(mot_a_chercher)] = '\0';

	max_erreurs = calcul_max_tentatives(mot_a_chercher); // a ponderer s'il y a des tirets ....
	for(i = 0;i < MAX_WRONG_LETTERS;i ++)
		lettres_incorrectes[i] = 0; 
	nb_lettres_incorrectes = erreurs = lettres_trouvees = lettre_deja_saisie = total_lettres= 0;

	for(i = 0;i < strlen(mot_a_chercher);i ++) 
    	if(isalpha(mot_a_chercher[i])) 
        	total_lettres ++;

	while(erreurs < max_erreurs && lettres_trouvees < total_lettres) {
    	// Effacer et réinitialiser les fenêtres
    
    	// wclear(win_jeu);
    	//box(win_jeu, 0, 0);
    	//mvwprintw(win_jeu,2,15,"JEU DU PENDU");
        
    	// Afficher le mot
    	mvwprintw(win_jeu,5,2,"Mot : ");
    	for(i = 0; i < strlen(mot_a_chercher); i++) 
        	mvwprintw(win_jeu,5,8 + i*2, "%c", mot_affiche[i]);
       	 
    	// Afficher les erreurs
    	mvwprintw(win_jeu,7,2, "Erreurs : %d / %d", erreurs,max_erreurs);
        
    	// Dessiner le pendu selon les erreurs
    	dessiner_pendu(win_pendu,(PenduEtat)((erreurs * JAMBE_DROITE) / max_erreurs),1);
        
    	// Afficher les lettres incorrectes
    	wclear(win_lettres_incorrectes);
    	box(win_lettres_incorrectes,0,0);
    	mvwprintw(win_lettres_incorrectes,1,2, "Lettres incorrectes :");
    	for(i = 0; i < nb_lettres_incorrectes;i ++) 
        	mvwprintw(win_lettres_incorrectes,2 + i/10,2 + (i%10)*2, "%c", lettres_incorrectes[i]);
        
    	// Demander une lettre
    	mvwprintw(win_jeu, 10, 2, "Entrez une lettre : ");

	#ifdef DEBUG
    	//verifications ...OH
    	mvwprintw(win_jeu, 12, 2, "%s ",mot_a_chercher);
	#endif
        
    	if(erreurs > 3 && synonyme)  {
        	wattron(win_fin,COLOR_PAIR(5));
    		mvwprintw(win_jeu,14,2,"%s",synonyme);
        	wattroff(win_fin,COLOR_PAIR(5));
    		}

    	// Rafraîchir toutes les fenêtres
    	wrefresh(win_jeu);
    	wrefresh(win_pendu);
    	wrefresh(win_lettres_incorrectes);
       	 
    	// Capturer la lettre
    	ch = getch();
        
    	// Vérifier si c'est une lettre valide
    	if(ch < 'a' || ch > 'z') 
	    	continue;
    
    	trouve = 0;
    	for(i = 0;i < strlen(mot_a_chercher);i ++) {
    		if(!isalpha(mot_a_chercher[i])) 
			continue; // Ignorer les caractères spéciaux
	
    		if(mot_a_chercher[i] == ch )	{
			trouve = 1;
			if(mot_affiche[i] != '_') 
				continue;
			else	{
       				mot_affiche[i] = ch;
       				lettres_trouvees ++;
    				}
			}
		}
	 
    	if(!trouve) {
        	// Vérifier si la lettre n'a pas déjà été saisie incorrectement
        	lettre_deja_saisie = 0;
        	for(i = 0; i < nb_lettres_incorrectes; i++) 
            	if(lettres_incorrectes[i] == ch) {
                	lettre_deja_saisie = 1;
                	break;
            		}
        	if(!lettre_deja_saisie) {
            	if(nb_lettres_incorrectes < MAX_WRONG_LETTERS) {
                	lettres_incorrectes[nb_lettres_incorrectes] = ch;
                	nb_lettres_incorrectes++;
                	}
            	erreurs ++;
            	}
        	}
    	}
   	 
	// Écran de fin
	
	//OH
	// Afficher le mot
    	mvwprintw(win_jeu,5,2,"Mot : ");
    	for(i = 0; i < strlen(mot_a_chercher); i++)
        	mvwprintw(win_jeu,5,8 + i*2, "%c", mot_affiche[i]);
	
    	// Afficher les erreurs
    	mvwprintw(win_jeu,7,2, "Erreurs : %d / %d", erreurs, calcul_max_tentatives(mot_a_chercher));


    	// Afficher les lettres incorrectes
    	wclear(win_lettres_incorrectes);
    	box(win_lettres_incorrectes,0,0);
    	mvwprintw(win_lettres_incorrectes,1,2, "Lettres incorrectes :");
    	for(i = 0; i < nb_lettres_incorrectes;i ++)
        	mvwprintw(win_lettres_incorrectes,2 + i/10,2 + (i%10)*2, "%c", lettres_incorrectes[i]);
	
	if(lettres_trouvees >= total_lettres) {
        	wattron(win_fin,COLOR_PAIR(3));
    		mvwprintw(win_fin, 2, 2, "Félicitations ! Vous avez gagné !");
    		mvwprintw(win_fin, 3, 2, "Le mot était : %s", mot_a_chercher);
		mvwprintw(win_jeu,18,35,"Score:%3d/%3d",++ score,++ essais);
        	wattroff(win_fin,COLOR_PAIR(3));
    		} 
    
	else {
    		wattron(win_fin, COLOR_PAIR(4));
    		mvwprintw(win_fin, 2, 2, "Dommage ! Vous avez perdu.");
    		wattroff(win_fin, COLOR_PAIR(4));
    		mvwprintw(win_fin, 3, 2, "Le mot était : %s", mot_a_chercher);
    
    		// Dessiner le pendu complet et le faire clignoter
    		dessiner_pendu(win_pendu,COMPLET,4);
    		wrefresh(win_pendu);
    
    		essais ++;

#ifdef BEEP
    		beep();
#endif
		}

	// Rafraîchir toutes les fenêtres
	wrefresh(win_jeu);
	wrefresh(win_pendu);
	wrefresh(win_lettres_incorrectes);
	wrefresh(win_fin);
	
	// Fenêtre de "rejouer"
    	WINDOW *win_rejouer = newwin(5, 40, (LINES - 5) / 2, (COLS - 40) / 2);
    	box(win_rejouer, 0, 0);
    	mvwprintw(win_rejouer, 1, 2, "Appuyez sur ESPACE pour rejouer");
    	mvwprintw(win_rejouer, 2, 2, "Ou sur une autre touche pour quitter.");
    	wrefresh(win_rejouer);
	
	if(lettres_trouvees < total_lettres) 
	    	faire_clignoter_pendu(win_pendu);

    	// Capturer la réponse
    	choix = wgetch(win_rejouer);
    	wclear(win_rejouer);
    	wrefresh(win_rejouer);
    	delwin(win_rejouer);
	
    	// Décider de rejouer ou non
    	rejouer = (choix == ' ');
    	if(rejouer)	{
    		free(mot_a_chercher);
    		wclear(win_jeu);
    		box(win_jeu, 0, 0);
    		mvwprintw(win_jeu,2,15,"JEU DU PENDU");
		mvwprintw(win_jeu,18,35,"Score:%3d/%3d",score,essais);
		mvwprintw(win_jeu,18,2,"Record:%3d",record);
    		wclear(win_fin);
    		wrefresh(win_fin);
    		}

	} while(rejouer);    

finish(0);
return(0);
}
