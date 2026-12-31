/*
	pendu-raylib.c : le jeu du pendu, dans une fenetre, d'apres lependu.c (ncurses)

	Les lettres : au clavier, ou a la souris sur le clavier dessine
	ESPACE ou ENTREE : mot suivant	RETOUR ARRIERE : themes		ECHAP : quitter

	Les mots viennent des memes fichiers que lependu, dans le repertoire au dessus.
	Apres 4 erreurs, un synonyme sert d'indice, s'il y en a un.
*/

#include "raylib.h"
#include "rlgl.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <math.h>

#define VERSION	"Version raylib 1.0"

#define LARGEUR	900		/* taille du dessin ; la fenetre est agrandie selon l'ecran */
#define HAUTEUR	600

#define FICHIER_DES_SCORES	"score-raylib.hi"
#define SYNONYMES	"../synonymes.txt"
#define ENCRYPTION_KEY	42

#define NBTHEMES	4
#define LGMOT	32		/* longueur maximale d'un mot */
#define LGLIGNE	4096		/* et d'une ligne de synonymes */
#define MINLETTRES	3
#define ERREURS_INDICE	3	/* l'indice vient apres */
#define NBTRAITS	8	/* corde, tete, corps, bras, jambes, yeux */
#define FREQ	22050		/* echantillons par seconde, pour les sons */

#define TOUCHE	54		/* le clavier dessine : 2 rangees de 13 */
#define ECART	10
#define CLAVIER_X	((LARGEUR - 13 * TOUCHE - 12 * ECART) / 2)
#define CLAVIER_Y	440

#define POTENCE_X	250	/* la ou la corde est attachee */
#define POTENCE_Y	96
#define SOL	400
#define ZONE_X	370		/* la partie droite : le mot */
#define ZONE_L	500

#define MENU	0		/* etats du jeu */
#define JEU	1
#define GAGNE	2
#define PERDU	3

struct S_theme	{
	char	*nom,*fichier;
	int	record;
	};

static struct S_theme	themes[NBTHEMES] = {
	{ "Dictionnaire","../dico.txt",0 },
	{ "Pays","../pays.txt",0 },
	{ "Villes","../villes.txt",0 },
	{ "Prénoms","../prenoms.txt",0 }
	};

static char	(*mots)[LGMOT];		/* tous les mots du theme */
static int	nbMots;
static char	mot[LGMOT];		/* le mot a trouver */
static char	indice[LGLIGNE];	/* un synonyme, ou rien */
static int	lettres[26];		/* 0, 1 si elle est bonne, 2 si elle est fausse */
static int	theme,erreurs,maxErreurs;
static int	score,essais,nouveauRecord;
static double	trace;			/* traits du pendu deja dessines */
static double	heureFin;
static double	loupe = 1;		/* agrandit tout le dessin */
static Sound	sonBon,sonFaux,sonGagne,sonPerdu;

/* ------------------------------ les records ------------------------------ */

static void	encrypt_decrypt(str)
char *str;
{
int	i;

for(i = 0;str[i] != '\0';i ++)
	str[i] ^= ENCRYPTION_KEY;
}

static void	lectureScoreDansFichier()
{
FILE	*file;
char	buffer[256];

file = fopen(FICHIER_DES_SCORES,"r");
if(file == NULL)
	return;
if(fgets(buffer,sizeof(buffer),file) != NULL)	{
	encrypt_decrypt(buffer);
	sscanf(buffer,"Score:%d,%d,%d,%d",&themes[0].record,&themes[1].record,
		&themes[2].record,&themes[3].record);
	}
fclose(file);
}

static void	ecrireScoreDansFichier()
{
FILE	*file;
char	buffer[256];

snprintf(buffer,sizeof(buffer),"Score:%d,%d,%d,%d\n",themes[0].record,themes[1].record,
	themes[2].record,themes[3].record);
encrypt_decrypt(buffer);
file = fopen(FICHIER_DES_SCORES,"w");
if(file == NULL)
	return;
fputs(buffer,file);
fclose(file);
}

/* -------------------------------- les mots ------------------------------- */

/* enleve les accents et les majuscules ; les villes ne sont pas en UTF-8 */
static void	enlever_accents(chaine)
char *chaine;
{
static char	*sans = "aaaaaaaceeeeiiiidnooooo-ouuuuyts";	/* de 0xC0 a 0xDF, puis de 0xE0 a 0xFF */
unsigned char	*src,*dest;

src = dest = (unsigned char *) chaine;
while(*src != '\0')	{
	if(*src == 0xC3 && src[1] >= 0x80 && src[1] <= 0xBF)	{
		*dest ++ = sans[src[1] & 31];
		src += 2;
		}
	else if(*src == 0xC5 && (src[1] == 0x92 || src[1] == 0x93))	{	/* oe */
		*dest ++ = 'o';
		*dest ++ = 'e';
		src += 2;
		}
	else if(*src >= 0xC0)
		*dest ++ = sans[*src ++ & 31];
	else if(*src >= 'A' && *src <= 'Z')
		*dest ++ = *src ++ + 'a' - 'A';
	else
		*dest ++ = *src ++;
	}
*dest = '\0';
}

static int	estLettre(c)
int c;
{
return(c >= 'a' && c <= 'z');
}

/* des lettres, des tirets et des apostrophes, et pas un mot trop court */
static int	motJouable(chaine)
char *chaine;
{
int	i,n;

n = 0;
for(i = 0;chaine[i] != '\0';i ++)	{
	if(estLettre(chaine[i]))
		n ++;
	else if(chaine[i] != '-' && chaine[i] != '\'')
		return(0);
	}
return(n >= MINLETTRES && i < LGMOT);
}

/* lit les mots du theme ; rend 0 si le fichier manque */
static int	lireLesMots(fichier)
char *fichier;
{
FILE	*file;
char	ligne[256];
int	place;

nbMots = place = 0;
free(mots);
mots = NULL;
file = fopen(fichier,"r");
if(file == NULL)
	return(0);
while(fgets(ligne,sizeof(ligne),file) != NULL)	{
	ligne[strcspn(ligne,"\r\n")] = '\0';
	enlever_accents(ligne);
	if(!motJouable(ligne))
		continue;
	if(nbMots == place)	{
		place = (place == 0) ? 1000 : place * 2;
		mots = realloc(mots,place * sizeof(*mots));
		if(mots == NULL)
			exit(1);
		}
	strcpy(mots[nbMots ++],ligne);
	}
fclose(file);
return(nbMots > 0);
}

/* la police n'a pas le e dans l'o, ni l'espace insecable */
static void	arrangerTexte(chaine)
char *chaine;
{
unsigned char	*s;

for(s = (unsigned char *) chaine;*s != '\0';s ++)	{
	if(*s == 0xC5 && s[1] == 0x93)	{
		s[0] = 'o';
		s[1] = 'e';
		}
	else if(*s == 0xC2 && s[1] == 0xA0)	{
		s[0] = ' ';
		memmove(s + 1,s + 2,strlen((char *) s + 2) + 1);
		}
	}
}

/* cherche le mot dans les synonymes, et en garde un au hasard */
static void	chercherIndice()
{
FILE	*file;
static char	ligne[LGLIGNE],copie[LGLIGNE];
char	*s;
int	n;

indice[0] = '\0';
file = fopen(SYNONYMES,"r");
if(file == NULL)
	return;
while(indice[0] == '\0' && fgets(ligne,sizeof(ligne),file) != NULL)	{
	ligne[strcspn(ligne,"\r\n")] = '\0';
	strcpy(copie,ligne);
	s = strtok(copie,",");
	if(s == NULL)
		continue;
	enlever_accents(s);
	if(strcmp(s,mot))
		continue;
	n = 0;
	strtok(ligne,",");
	while((s = strtok(NULL,",")) != NULL)	{
		strcpy(copie,s);
		enlever_accents(copie);
		if(strcmp(copie,mot) && GetRandomValue(0,n ++) == 0)	/* autant de chances pour tous */
			strcpy(indice,s);
		}
	break;
	}
fclose(file);
arrangerTexte(indice);
}

static int	calcul_max_tentatives(chaine)
char *chaine;
{
int	longueur;

longueur = strlen(chaine);
if(longueur <= 4)
	return(4);
if(longueur <= 6)
	return(5);
if(longueur <= 8)
	return(6);
if(longueur <= 10)
	return(7);
return(8);
}

/* ------------------------------- la partie ------------------------------- */

static void	nouveauMot()
{
strcpy(mot,mots[GetRandomValue(0,nbMots - 1)]);
chercherIndice();
memset(lettres,0,sizeof(lettres));
maxErreurs = calcul_max_tentatives(mot);
erreurs = nouveauRecord = 0;
trace = 0;
}

static int	choisirTheme(numero)
int numero;
{
theme = numero;
score = essais = 0;
if(!lireLesMots(themes[theme].fichier))
	return(MENU);
nouveauMot();
return(JEU);
}

/* joue une lettre ; rend le nouvel etat */
static int	jouer(lettre)
int lettre;
{
int	i,bonne,reste;

if(lettres[lettre - 'a'] != 0)
	return(JEU);
bonne = reste = 0;
for(i = 0;mot[i] != '\0';i ++)	{
	if(mot[i] == lettre)
		bonne = 1;
	else if(estLettre(mot[i]) && lettres[mot[i] - 'a'] == 0)
		reste ++;
	}
lettres[lettre - 'a'] = bonne ? 1 : 2;

if(!bonne)	{
	erreurs ++;
	if(erreurs < maxErreurs)	{
		PlaySound(sonFaux);
		return(JEU);
		}
	essais ++;
	heureFin = GetTime();
	PlaySound(sonPerdu);
	return(PERDU);
	}
if(reste > 0)	{
	PlaySound(sonBon);
	return(JEU);
	}
essais ++;
score ++;
heureFin = GetTime();
PlaySound(sonGagne);
if(score > themes[theme].record)	{
	themes[theme].record = score;
	nouveauRecord = 1;
	ecrireScoreDansFichier();
	}
return(GAGNE);
}

/* -------------------------------- les sons ------------------------------- */

/* fabrique un son qui glisse d'une note a l'autre, sans aucun fichier */
static Sound	fabriquerSon(note1,note2,duree)
double note1,note2,duree;
{
Wave	onde;
Sound	son;
short	*t;
int	i,n;
double	phase,reste;

n = duree * FREQ;
t = (short *) MemAlloc(n * sizeof(short));
phase = 0;
for(i = 0;i < n;i ++)	{
	reste = 1.0 - (double) i / n;
	phase += 2 * PI * (note2 + (note1 - note2) * reste) / FREQ;
	t[i] = 9000 * reste * sin(phase);
	}
onde.frameCount = n;
onde.sampleRate = FREQ;
onde.sampleSize = 16;
onde.channels = 1;
onde.data = t;
son = LoadSoundFromWave(onde);
UnloadWave(onde);
return(son);
}

/* ------------------------------ le bonhomme ------------------------------ */

static Vector2	attache;		/* le bonhomme tourne autour de ce point */
static double	angle;

static Vector2	tourner(x,y)
double x,y;
{
Vector2	p;

p.x = attache.x + x * cos(angle) - y * sin(angle);
p.y = attache.y + x * sin(angle) + y * cos(angle);
return(p);
}

/* un trait aux bouts ronds, dessine jusqu'a la fraction "part" */
static void	trait(x1,y1,x2,y2,epais,part,couleur)
double x1,y1,x2,y2,epais,part;
Color couleur;
{
Vector2	a,b;

if(part <= 0)
	return;
if(part > 1)
	part = 1;
a = tourner(x1,y1);
b = tourner(x1 + (x2 - x1) * part,y1 + (y2 - y1) * part);
DrawLineEx(a,b,epais,couleur);
DrawCircleV(a,epais / 2,couleur);
DrawCircleV(b,epais / 2,couleur);
}

static void	dessinerYeux(etat)
int etat;
{
int	cote;

for(cote = -1;cote <= 1;cote += 2)	{
	if(etat == PERDU && trace >= NBTRAITS)	{
		trait(cote * 8.0 - 4,54.0,cote * 8.0 + 4,62.0,2.0,1.0,MAROON);
		trait(cote * 8.0 + 4,54.0,cote * 8.0 - 4,62.0,2.0,1.0,MAROON);
		}
	else
		DrawCircleV(tourner(cote * 8.0,58.0),3,DARKGRAY);
	}
if(etat == GAGNE)	{
	trait(-8.0,68.0,0.0,73.0,2.0,1.0,DARKGRAY);
	trait(0.0,73.0,8.0,68.0,2.0,1.0,DARKGRAY);
	}
else
	trait(-6.0,71.0,6.0,71.0,2.0,1.0,DARKGRAY);
}

static void	dessinerPendu(etat)
int etat;
{
Vector2	centre;
double	temps,bras;

/* la potence */
DrawRectangle(40,SOL,290,8,DARKGREEN);
DrawRectangle(90,POTENCE_Y - 12,14,SOL - POTENCE_Y + 12,BROWN);
DrawRectangle(76,POTENCE_Y - 12,POTENCE_X - 76 + 20,12,BROWN);
DrawLineEx((Vector2) { 100,POTENCE_Y + 52 },(Vector2) { 152,POTENCE_Y - 4 },9,BROWN);

temps = GetTime() - heureFin;
attache.x = POTENCE_X;
attache.y = POTENCE_Y;
angle = 0;
bras = 132;
if(etat == GAGNE)	{			/* il est sauve : il saute de joie */
	attache.y = SOL - 218 - 22 * fabs(sin(temps * 5));
	bras = 72;
	trace = NBTRAITS;
	}
else	{
	if(etat == PERDU && trace >= NBTRAITS)
		angle = 0.16 * sin(temps * 2.2);
	trait(0.0,0.0,0.0,40.0,4.0,trace,BEIGE);
	}
if(trace > 1)	{
	centre = tourner(0.0,62.0);
	DrawRing(centre,19,23,-90,-90 + 360 * ((trace < 2) ? trace - 1 : 1),48,DARKGRAY);
	}
if(trace >= 2)
	dessinerYeux(etat);
trait(0.0,86.0,0.0,160.0,5.0,trace - 2,DARKGRAY);
trait(0.0,100.0,-36.0,bras,5.0,trace - 3,DARKGRAY);
trait(0.0,100.0,36.0,bras,5.0,trace - 4,DARKGRAY);
trait(0.0,160.0,-28.0,216.0,5.0,trace - 5,DARKGRAY);
trait(0.0,160.0,28.0,216.0,5.0,trace - 6,DARKGRAY);
}

/* ------------------------------- l'affichage ----------------------------- */

/* centre un texte dans une largeur, en plus petit s'il depasse */
static void	centrer(texte,x,y,largeur,taille,couleur)
char *texte;
int x,y,largeur,taille;
Color couleur;
{
while(taille > 10 && MeasureText(texte,taille) > largeur)
	taille --;
DrawText(texte,x + (largeur - MeasureText(texte,taille)) / 2,y,taille,couleur);
}

static Rectangle	placeDuTheme(i)
int i;
{
return((Rectangle) { ZONE_X + 50,190 + i * 60,ZONE_L - 100,48 });
}

static Rectangle	placeDeLaLettre(i)
int i;
{
return((Rectangle) { CLAVIER_X + (i % 13) * (TOUCHE + ECART),
	CLAVIER_Y + (i / 13) * (TOUCHE + ECART),TOUCHE,TOUCHE });
}

static void	dessinerMenu(curseur)
int curseur;
{
int	i;
Rectangle	r;
char	ligne[80];

centrer("LE PENDU",ZONE_X,60,ZONE_L,60,MAROON);
centrer(VERSION,ZONE_X,130,ZONE_L,20,GRAY);
for(i = 0;i < NBTHEMES;i ++)	{
	r = placeDuTheme(i);
	DrawRectangleRec(r,(i == curseur) ? DARKGREEN : LIGHTGRAY);
	snprintf(ligne,sizeof(ligne),"%d   %s",i + 1,themes[i].nom);
	DrawText(ligne,r.x + 20,r.y + 14,20,(i == curseur) ? WHITE : DARKGRAY);
	snprintf(ligne,sizeof(ligne),"record : %d",themes[i].record);
	DrawText(ligne,r.x + r.width - 20 - MeasureText(ligne,20),r.y + 14,20,
		(i == curseur) ? WHITE : GRAY);
	}
centrer("HAUT / BAS, puis ENTRÉE, ou un clic   ÉCHAP : quitter",0,520,LARGEUR,20,DARKGRAY);
}

static void	dessinerMot(etat)
int etat;
{
int	i,n,pas,taille,x;
char	lettre[2];
Color	couleur;

n = strlen(mot);
pas = ZONE_L / n;
if(pas > 52)
	pas = 52;
taille = (pas > 40) ? 40 : 30;
if(pas < 30)
	taille = 20;
x = ZONE_X + (ZONE_L - n * pas) / 2;
lettre[1] = '\0';
for(i = 0;i < n;i ++,x += pas)	{
	couleur = (etat == GAGNE) ? DARKGREEN : DARKGRAY;
	lettre[0] = mot[i];
	if(estLettre(mot[i]))	{
		lettre[0] += 'A' - 'a';
		DrawRectangle(x + 3,215,pas - 6,4,couleur);
		if(lettres[mot[i] - 'a'] != 1)	{
			if(etat != PERDU)
				continue;
			couleur = MAROON;	/* celles qui manquaient */
			}
		}
	DrawText(lettre,x + (pas - MeasureText(lettre,taille)) / 2,208 - taille,taille,couleur);
	}
}

static void	dessinerClavier(etat)
int etat;
{
int	i;
Rectangle	r;
char	lettre[2];
Color	fond;

lettre[1] = '\0';
for(i = 0;i < 26;i ++)	{
	r = placeDeLaLettre(i);
	lettre[0] = 'A' + i;
	fond = LIGHTGRAY;
	if(lettres[i] == 1)
		fond = DARKGREEN;
	else if(lettres[i] == 2)
		fond = Fade(MAROON,0.35);
	else if(etat == JEU && CheckCollisionPointRec(GetMousePosition(),r))
		fond = ORANGE;
	DrawRectangleRounded(r,0.2,6,fond);
	DrawText(lettre,r.x + (TOUCHE - MeasureText(lettre,30)) / 2,r.y + 13,30,
		(lettres[i] == 0) ? DARKGRAY : WHITE);
	}
}

static void	dessiner(etat,curseur)
int etat,curseur;
{
int	i,voulu;
char	ligne[LGLIGNE + 20];

/* les traits du pendu avancent peu a peu ; chaque erreur en ajoute au moins un */
if(etat == JEU || etat == PERDU)	{
	voulu = (erreurs * NBTRAITS + maxErreurs - 1) / maxErreurs;
	if(trace < voulu)	{
		trace += 0.07;
		if(trace > voulu)
			trace = voulu;
		}
	}
if(etat == MENU)
	trace = NBTRAITS - 1;

BeginDrawing();
ClearBackground(RAYWHITE);
rlPushMatrix();
rlScalef(loupe,loupe,1);
dessinerPendu(etat);
if(etat == MENU)	{
	dessinerMenu(curseur);
	rlPopMatrix();
	EndDrawing();
	return;
	}

DrawText(themes[theme].nom,40,20,20,MAROON);
snprintf(ligne,sizeof(ligne),"Score : %d / %d",score,essais);
DrawText(ligne,ZONE_X,20,20,DARKGRAY);
snprintf(ligne,sizeof(ligne),"Record : %d",themes[theme].record);
DrawText(ligne,LARGEUR - 40 - MeasureText(ligne,20),20,20,DARKGRAY);

dessinerMot(etat);
snprintf(ligne,sizeof(ligne),"Erreurs : %d / %d",erreurs,maxErreurs);
DrawText(ligne,ZONE_X,250,20,DARKGRAY);
for(i = 0;i < maxErreurs;i ++)
	DrawCircle(ZONE_X + 210 + i * 26,260,8,(i < erreurs) ? MAROON : LIGHTGRAY);

if(indice[0] != '\0' && (erreurs > ERREURS_INDICE || etat != JEU))	{
	snprintf(ligne,sizeof(ligne),"Indice : %s",indice);
	centrer(ligne,ZONE_X,290,ZONE_L,20,ORANGE);
	}
if(etat != JEU)	{
	centrer((etat == GAGNE) ? "GAGNÉ !" : "PERDU !",ZONE_X,325,ZONE_L,40,
		(etat == GAGNE) ? DARKGREEN : MAROON);
	if(nouveauRecord)
		centrer("Nouveau record !",ZONE_X,372,ZONE_L,20,DARKGREEN);
	centrer("ESPACE ou un clic : mot suivant",ZONE_X,400,ZONE_L,20,DARKGRAY);
	}
dessinerClavier(etat);
centrer("RETOUR ARRIÈRE : thèmes   ÉCHAP : quitter",0,575,LARGEUR,10,GRAY);
rlPopMatrix();
EndDrawing();
}

/* ---------------------------------- le jeu ------------------------------- */

/* ouvre une fenetre aussi haute que possible, par pas d'une demi-taille */
static void	ouvrirFenetre()
{
int	ecran;
double	zoom,zoom2;

SetConfigFlags(FLAG_WINDOW_HIGHDPI);	/* sinon un quart de la fenetre sur un ecran Retina */
InitWindow(LARGEUR,HAUTEUR,"Le pendu");		/* une premiere, pour connaitre l'ecran */
ecran = GetCurrentMonitor();
zoom = floor(2 * 0.9 * GetMonitorHeight(ecran) / HAUTEUR) / 2;
zoom2 = floor(2 * 0.95 * GetMonitorWidth(ecran) / LARGEUR) / 2;
if(zoom2 < zoom)
	zoom = zoom2;
if(zoom < 1)
	zoom = 1;
if(zoom > 1)	{
	CloseWindow();
	SetConfigFlags(FLAG_WINDOW_HIGHDPI);
	InitWindow(LARGEUR * zoom,HAUTEUR * zoom,"Le pendu");
	}
loupe = zoom;
SetMouseScale(1 / zoom,1 / zoom);
}

int	main()
{
int	i,etat,curseur,c,touche,clic;
Vector2	souris;

ouvrirFenetre();
InitAudioDevice();
SetTargetFPS(60);
ChangeDirectory(GetApplicationDirectory());	/* les fichiers sont a cote du programme */
sonBon = fabriquerSon(600.0,900.0,0.08);
sonFaux = fabriquerSon(220.0,140.0,0.2);
sonGagne = fabriquerSon(500.0,1200.0,0.5);
sonPerdu = fabriquerSon(400.0,80.0,0.8);
lectureScoreDansFichier();
etat = MENU;
curseur = 0;

while(!WindowShouldClose())	{
	souris = GetMousePosition();
	clic = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);

	/* les lettres passent par GetCharPressed(), qui connait le clavier francais */
	while((c = GetCharPressed()) != 0)	{
		if(c >= 'A' && c <= 'Z')
			c += 'a' - 'A';
		if(etat == JEU && c >= 'a' && c <= 'z')
			etat = jouer(c);
		}
	if(etat == JEU && clic)	{
		for(i = 0;i < 26 && etat == JEU;i ++)
			if(CheckCollisionPointRec(souris,placeDeLaLettre(i)))
				etat = jouer('a' + i);
		clic = 0;
		}
	if(etat == MENU)	{
		for(i = 0;i < NBTHEMES && etat == MENU;i ++)
			if(CheckCollisionPointRec(souris,placeDuTheme(i)))	{
				if(GetMouseDelta().x != 0 || GetMouseDelta().y != 0 || clic)
					curseur = i;
				if(clic)
					etat = choisirTheme(i);
				}
		clic = 0;
		}
	while((touche = GetKeyPressed()) != 0)	{
		if(etat == MENU)	{
			if(touche == KEY_UP)
				curseur = (curseur + NBTHEMES - 1) % NBTHEMES;
			else if(touche == KEY_DOWN)
				curseur = (curseur + 1) % NBTHEMES;
			else if(touche >= KEY_ONE && touche < KEY_ONE + NBTHEMES)
				etat = choisirTheme(curseur = touche - KEY_ONE);
			else if(touche >= KEY_KP_1 && touche < KEY_KP_1 + NBTHEMES)
				etat = choisirTheme(curseur = touche - KEY_KP_1);
			else if(touche == KEY_ENTER || touche == KEY_KP_ENTER || touche == KEY_SPACE)
				etat = choisirTheme(curseur);
			}
		else if(touche == KEY_BACKSPACE)
			etat = MENU;
		else if(etat != JEU && (touche == KEY_SPACE || touche == KEY_ENTER
			|| touche == KEY_KP_ENTER))
			clic = 1;
		}
	if(clic && (etat == GAGNE || etat == PERDU))	{
		nouveauMot();
		etat = JEU;
		}
	dessiner(etat,curseur);
	}

free(mots);
UnloadSound(sonBon);
UnloadSound(sonFaux);
UnloadSound(sonGagne);
UnloadSound(sonPerdu);
CloseAudioDevice();
CloseWindow();
return(0);
}
