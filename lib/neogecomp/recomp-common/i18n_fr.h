// SPDX-License-Identifier: GPL-3.0-only
// The in-game menu's words in French (i18n.h), for GunRun on Android: each English text, then what it is in French.
// Include i18n.h, not this. A text left out stays in English; {} in a text is filled in (Format), {1} {2} by place.
#pragma once

#include "i18n.h"

namespace recomp::i18n {

inline constexpr Entry kFrench[] = {
    {"Difficulty", "Difficulté"},
    {"Takes effect with your next new game.", "Compte à partir de ta prochaine partie."},
    {"4 (normal)", "4 (normale)"},
    {"1 (easiest)", "1 (la plus facile)"},
    {"8 (hardest)", "8 (la plus dure)"},
    {"Lives", "Vies"},
    {"How many lives each credit gives. Takes effect with your next new game.",
     "Nombre de vies par crédit. Compte à partir de ta prochaine partie."},
    {"3 (normal)", "3 (normal)"},
    {"60fps", "60 images/s"},
    {"Draws an extra picture between every two of the game's own, so everything moves more smoothly. The game itself "
     "doesn't change. Turn it off if the game slows down.",
     "Ajoute une image entre deux images du jeu : les mouvements sont plus fluides. Le jeu lui-même ne change pas. À "
     "couper si le jeu ralentit."},
    {"Off", "Non"},
    {"On", "Oui"},
    {"Volume", "Volume"},
    {"How loud the game is. Changes right away.", "Le volume du jeu. Change tout de suite."},
    {"Muted", "Muet"},
    {"Invincibility", "Invincible"},
    {"Nothing can hurt you.", "Rien ne peut te blesser."},
    {"Infinite ammo", "Munitions infinies"},
    {"Special weapons never run out.", "Les armes spéciales ne se vident jamais."},
    {"Infinite vehicle armor", "Véhicule indestructible"},
    {"Your vehicle never breaks down. Its armor fills back up after every hit.",
     "Ton véhicule ne tombe jamais en panne : son blindage se refait après chaque coup."},
    {"Infinite lives", "Vies infinies"},
    {"You never run out of lives.", "Tu ne perds jamais ta dernière vie."},
    {"Infinite grenades", "Grenades infinies"},
    {"Grenades never run out.", "Les grenades ne s'épuisent jamais."},
    {"Infinite time", "Temps infini"},
    {"The clock never runs down.", "Le chrono ne descend jamais."},
    {"Game", "Jeu"},
    {"Board", "Borne"},
    {"Sound", "Son"},
    {"Cheats", "Triche"},
    {"Alternative modes", "Autres modes"},
    {"Other ways to play: training, and the game's other modes.",
     "D'autres façons de jouer : l'entraînement et les autres modes du jeu."},
    {"Training mode", "Mode entraînement"},
    {"Display", "Image"},
    {"Audio", "Son"},
    {"Controls", "Commandes"},
    {"System", "Système"},
    {"Insert coin", "Mettre une pièce"},
    {"Puts a coin in slot 1.", "Met une pièce dans la fente 1."},
    {"Online", "En ligne"},
    {"Training", "Entraînement"},
    {"Modes", "Modes"},
    {"Stage", "Niveau"},
    {"Back", "Retour"},
    {"Save state", "Sauver"},
    {"Load state", "Charger"},
    {"Slot", "Case"},
    {"Reset game", "Titre"},
    {"Quit game", "Quitter"},
    {"Quit", "Quitter"},
    {"Reset", "Revenir au titre"},
    {"Resume", "Reprendre"},
    {"Back to the game.", "Retour au jeu."},
    {"default", "par défaut"},
    {"Tap: choose or change   Slide: go through the rows",
     "Toucher : choisir ou changer   Glisser : parcourir la liste"},
    {"changed", "modifié"},
    {"Speed", "Vitesse"},
    {"Optimized overclocks the Neo Geo's CPU to 200%, which gets rid of most of the original slowdown. Arcade keeps "
     "it at 100%, slowdown and all. Changes right away.",
     "Fluide fait tourner le processeur de la Neo Geo à 200 %, ce qui supprime presque tous les ralentissements "
     "d'origine. Borne le laisse à 100 %, ralentissements compris. Change tout de suite."},
    {"Optimized", "Fluide"},
    {"Arcade", "Borne"},
    {"Picture size", "Taille de l'image"},
    {"Normal is as big as fits with the right proportions. Stretch to fill covers the whole screen, which can look "
     "wider. Integer scale keeps every pixel the same size, with a frame around the picture. Changes right away.",
     "Normale : la plus grande possible, avec les bonnes proportions. Étirée : tout l'écran, donc un peu plus large. "
     "Pixels entiers : tous les pixels ont la même taille, avec un cadre autour. Change tout de suite."},
    {"Normal", "Normale"},
    {"Stretch to fill", "Étirée"},
    {"Integer scale", "Pixels entiers"},
    {"Takes effect the next time you start the game.", "Compte au prochain lancement du jeu."},
    {"How many lives each credit gives. Takes effect the next time you start the game.",
     "Nombre de vies par crédit. Compte au prochain lancement du jeu."},
    {"Vulcan Fix", "Canon verrouillé"},
    {"Hold fire in a Slug to lock the Vulcan's angle and keep firing while you move. Let go to turn it again. Off is "
     "how the arcade played.",
     "Dans un Slug, garde le tir appuyé pour bloquer l'angle du canon et tirer en roulant. Relâche pour le tourner. "
     "Non : comme sur la borne."},
    {"Blood", "Sang"},
    {"Red is how Japan's arcades had it. White is how most other countries got it. Takes effect the next time you "
     "start the game.",
     "Rouge comme au Japon, ou blanc comme dans la plupart des autres pays. Compte au prochain lancement du jeu."},
    {"Red", "Rouge"},
    {"White", "Blanc"},
    {"Continues", "Continuer"},
    {"Off means a Game Over is really the end. Takes effect the next time you start the game.",
     "Non : un Game Over est vraiment la fin. Compte au prochain lancement du jeu."},
    {"Time limit", "Temps"},
    {"How much time the clock gives you. The machines were set to 60. Takes effect the next time you start the game.",
     "Le temps que donne le chrono. Les bornes étaient réglées sur 60. Compte au prochain lancement du jeu."},
    {"60 (normal)", "60 (normal)"},
    {"Free play", "Parties gratuites"},
    {"On needs no coins. Off is like the real machine: put a coin in with Select first. Takes effect the next time "
     "you start the game.",
     "Oui : pas besoin de pièce. Non : comme sur la vraie borne. Le bouton START met la pièce lui-même. Compte au "
     "prochain lancement du jeu."},
    {"Demo sound", "Son de la démo"},
    {"Sound while the title screen and demos play on their own. Takes effect the next time you start the game.",
     "Le son pendant l'écran titre et les démos. Compte au prochain lancement du jeu."},
    {"How to Play", "Mode d'emploi"},
    {"The instructions you see when you start a game. Takes effect the next time you start the game.",
     "Les explications au début d'une partie. Compte au prochain lancement du jeu."},
    {"Show level", "Afficher le niveau"},
    {"The difficulty level at the bottom of the screen. The first arcade game showed it, the others didn't. Takes "
     "effect the next time you start the game.",
     "La difficulté en bas de l'écran. Le premier jeu l'affichait, pas les autres. Compte au prochain lancement du "
     "jeu."},
    {"Like the arcade", "Comme la borne"},
    {"Show credits", "Afficher les crédits"},
    {"The number of coins at the bottom of the screen. With Free play on, you don't need it. Changes right away.",
     "Le nombre de pièces en bas de l'écran. Inutile avec les parties gratuites. Change tout de suite."},
    {"Game language", "Langue du jeu"},
    {"The language of the text inside the game. Changing it restarts the game from its title, and you'll be asked "
     "first.",
     "La langue des textes du jeu (le français n'existe pas). La changer relance le jeu à son titre, après "
     "confirmation."},
    {"English", "Anglais"},
    {"Japanese", "Japonais"},
    {"Portuguese", "Portugais"},
    {"Spanish", "Espagnol"},
    {"Sound filter", "Filtre du son"},
    {"The Neo Geo's sound can be harsh on headphones and good speakers. Soft takes the edge off, and Softer takes "
     "off more. Off leaves the sound as it is. Changes right away.",
     "Le son de la Neo Geo peut être agressif au casque. Doux l'arrondit, Très doux encore plus. Non le laisse tel "
     "quel. Change tout de suite."},
    {"Soft", "Doux"},
    {"Softer", "Très doux"},
    {"Rapid fire", "Tir automatique"},
    {"Hold the shoot button to keep firing. In a Slug, Vulcan Fix comes first: with it on, holding still locks the "
     "angle. Changes right away.",
     "Garde le tir appuyé pour tirer sans arrêt. Dans un Slug, Canon verrouillé passe d'abord : appuyer bloque alors "
     "l'angle. Change tout de suite."},
    {"Controller rumble", "Vibration de la manette"},
    {"Shakes your controller when you fire and when you get hit. Changes right away.",
     "La manette vibre quand tu tires et quand tu es touché. Change tout de suite."},
    {"FPS counter", "Compteur d'images/s"},
    {"Shows the frames per second in the top right corner. It should say 59, because the Neo Geo runs at 59.19 Hz. "
     "If it's lower, your computer can't keep up. Game speed is the game's own: 100% is full speed, and it drops "
     "when the game slows down like it did in the arcade.",
     "Les images par seconde, en haut à droite. 59 est normal : la Neo Geo tourne à 59,19 Hz. Moins, c'est que ton "
     "appareil ne suit pas. La vitesse du jeu est à part : 100 % est la pleine vitesse, et elle baisse quand le jeu "
     "ralentit comme sur la borne."},
    {"On, with game speed", "Oui, avec la vitesse"},
    {"Draws an extra picture between every two of the game's own, so everything moves more smoothly. The game itself "
     "doesn't change. Works best with Speed on Optimized. It adds 1/60 of a second of input lag, and you may see "
     "glitches. Turns the options under Less input lag off. Changes right away.",
     "Ajoute une image entre deux images du jeu : les mouvements sont plus fluides. Le jeu ne change pas. Mieux avec "
     "la vitesse sur Fluide. Ajoute 1/60 de seconde de retard, et de petits défauts sont possibles. Coupe les "
     "options de Réponse plus rapide. Change tout de suite."},
    {"Screen flashes", "Flashs"},
    {"The white flashes that fill the screen when you fire the shotgun, and in some explosions. Turn them off if "
     "they bother your eyes. Smaller flashes, like the ones on enemies you hit, stay. Changes right away.",
     "Les flashs blancs sur tout l'écran, avec le fusil à pompe et certaines explosions. Coupe-les s'ils te gênent. "
     "Les petits flashs, comme sur les ennemis touchés, restent. Change tout de suite."},
    {"Skip the game's delay", "Sauter le retard du jeu"},
    {"Cuts input lag (called run-ahead in other programs). The game takes a few frames to react to a button. This "
     "works those frames out in advance, so you see the result sooner. The game itself plays exactly the same. It "
     "needs a fast PC, even more so with 2 or more frames. Auto uses as many as your PC can handle, up to 3. If you "
     "pick a number and pictures come late, it turns itself down for a while. Changes right away. Turns 60fps off.",
     "Le jeu met quelques images à réagir à un bouton. Ceci les calcule d'avance (run-ahead), et tu vois le résultat "
     "plus tôt. Le jeu reste le même. Demande un appareil rapide, surtout à partir de 2 images. Auto en prend autant "
     "que possible, jusqu'à 3. Se réduit tout seul si les images arrivent en retard. Change tout de suite. Coupe les "
     "60 images/s."},
    {"Auto", "Auto"},
    {"1 frame", "1 image"},
    {"2 frames", "2 images"},
    {"3 frames", "3 images"},
    {"4 frames", "4 images"},
    {"Answer mid-frame", "Réagir en cours d'image"},
    {"Cuts input lag by about 8 ms (also called early frame). The next frame starts the moment you press or let go "
     "of a button, instead of up to a frame later. The game's speed stays the same. It uses a bit more of your "
     "processor, and does nothing while Rapid fire is on. Changes right away. Turns 60fps off.",
     "Environ 8 ms de retard en moins. L'image suivante commence dès que tu appuies ou relâches. La vitesse du jeu "
     "ne change pas. Sans effet avec le Tir automatique. Change tout de suite. Coupe les 60 images/s."},
    {"Show it a frame sooner", "Afficher une image plus tôt"},
    {"Cuts input lag by 17 ms (also called one frame less). Each picture is shown one frame sooner than the arcade "
     "board showed it. The game itself plays exactly the same. It needs a fast PC, as much as 1 frame of Skip the "
     "game's delay, and it turns itself off for a while if pictures come late. Changes right away. Turns 60fps off.",
     "17 ms de retard en moins : chaque image s'affiche une image plus tôt que sur la borne. Le jeu reste le même. "
     "Demande un appareil rapide, et se coupe un moment si les images arrivent en retard. Change tout de suite. "
     "Coupe les 60 images/s."},
    {"Input lag readout", "Mesure du retard"},
    {"Shows the input lag at the bottom of the picture: the total, how many frames the game takes to react, how many "
     "the options under Less input lag save, and how long this program takes. Your screen adds a little on top of "
     "that. Changes right away.",
     "Affiche le retard en bas de l'image : le total, les images que le jeu met à réagir, celles que gagnent les "
     "options de Réponse plus rapide, et le temps de l'application. Ton écran en ajoute un peu. Change tout de suite."},
    {"Countdown after the menu", "Décompte après le menu"},
    {"Gives you a countdown to get ready when you close the menu or load a save. Off goes straight back to the game.",
     "Un décompte pour te préparer quand tu fermes le menu ou charges une sauvegarde. Non : le jeu reprend aussitôt."},
    {"1 second", "1 seconde"},
    {"2 seconds", "2 secondes"},
    {"3 seconds", "3 secondes"},
    {"4 seconds", "4 secondes"},
    {"5 seconds", "5 secondes"},
    {"Overlay opacity", "Opacité des repères"},
    {"How solid the readouts, hit boxes and other extras look over the picture. Faint lets more of the picture "
     "through, and High contrast is the most solid. It doesn't affect the game's own graphics or this menu.",
     "La visibilité des mesures, des zones de contact et des autres repères sur l'image. Léger laisse mieux voir le "
     "jeu, Contraste fort se voit le plus. Ne change ni le jeu ni ce menu."},
    {"Faint", "Léger"},
    {"High contrast", "Contraste fort"},
    {"Mission", "Mission"},
    {"New games start at the mission you pick here. With The game's, they start the normal way. To go there right "
     "now, use Start there.",
     "Les nouvelles parties commencent à cette mission. Avec Celle du jeu, elles commencent normalement. Pour y "
     "aller tout de suite : Y aller maintenant."},
    {"The game's", "Celle du jeu"},
    {"Mission 1", "Mission 1"},
    {"Mission 2", "Mission 2"},
    {"Mission 3", "Mission 3"},
    {"Mission 4", "Mission 4"},
    {"Mission 5", "Mission 5"},
    {"Final Mission", "Mission finale"},
    {"Start from", "Commencer à"},
    {"Where each mission starts: the beginning, a later part or the boss. The part before it is played out of sight, "
     "and you drop in as if you'd just lost a life. To go there right now, use Start there.",
     "L'endroit où commence chaque mission : le début, une partie plus loin ou le boss. Tu y arrives comme après une "
     "vie perdue. Pour y aller tout de suite : Y aller maintenant."},
    {"Beginning", "Début"},
    {"Part 2", "Partie 2"},
    {"Part 3", "Partie 3"},
    {"Part 4", "Partie 4"},
    {"Boss", "Boss"},
    {"First weapon", "Première arme"},
    {"The weapon you have at the start of every life.", "L'arme que tu as au début de chaque vie."},
    {"Rocket Launcher", "Lance-roquettes"},
    {"Flame Shot", "Lance-flammes"},
    {"Shotgun", "Fusil à pompe"},
    {"Heavy Machine Gun", "Mitrailleuse lourde"},
    {"Dual Machine Gun", "Double mitrailleuse"},
    {"Laser Gun", "Laser"},
    {"Enemy Chaser", "Missiles à tête chercheuse"},
    {"Iron Lizard", "Lézard de fer"},
    {"Drop Shot", "Tir rebondissant"},
    {"Super Grenade", "Super grenade"},
    {"Thunder Cloud", "Nuage d'orage"},
    {"Call the Slug", "Appeler le Slug"},
    {"Press D to bring in a Slug when there isn't one around.",
     "Le bouton D fait venir un Slug quand il n'y en a pas."},
    {"Show hit boxes", "Zones de contact"},
    {"Draws boxes over the picture that show what can hit what, using the game's own numbers. You can change the "
     "color of each kind below, or hide it.",
     "Dessine des cadres qui montrent ce qui peut toucher quoi, d'après les chiffres du jeu. La couleur de chaque "
     "type se règle en dessous."},
    {"Hit boxes", "Zones de contact"},
    {"Boxes over the picture that show what can hit what. You can turn each kind on or off and change its color.",
     "Des cadres qui montrent ce qui peut toucher quoi. Chaque type se règle à part, avec sa couleur."},
    {"Player", "Joueur"},
    {"Where you and your vehicle can be hit.", "Où toi et ton véhicule pouvez être touchés."},
    {"Yellow", "Jaune"},
    {"Pink", "Rose"},
    {"Orange", "Orange"},
    {"Green", "Vert"},
    {"Cyan", "Cyan"},
    {"Blue", "Bleu"},
    {"Purple", "Violet"},
    {"Hidden", "Masqué"},
    {"Enemy attacks", "Attaques ennemies"},
    {"Enemy shots, explosions and blades, while they can hurt you.",
     "Les tirs, explosions et lames ennemis, tant qu'ils peuvent te blesser."},
    {"Enemies", "Ennemis"},
    {"Enemies and anything else you can shoot.", "Les ennemis et tout ce que tu peux toucher."},
    {"Player attacks", "Tes attaques"},
    {"Your shots, grenades, explosions and knife.", "Tes tirs, grenades, explosions et couteau."},
    {"Pickups", "Objets"},
    {"Where you can pick an item up.", "Où tu peux ramasser un objet."},
    {"Grenades and cannon shells refill as you use them.", "Les grenades et les obus se rechargent à mesure."},
    {"Use in every game", "Pour tous les jeux"},
    {"On: all the games use this list and these settings, and a change in one changes it in all of them. Off: each "
     "game has its own.",
     "Oui : tous les jeux partagent ces réglages. Non : chaque jeu a les siens."},
    {"Score attack", "Course au score"},
    {"Get the highest score you can on one credit. For one player, from Mission 1, with the arcade's difficulty and "
     "3 lives. No continues, cheats or rewind. Your best scores are kept. This leaves the game you're in.",
     "Le meilleur score possible avec un seul crédit. À un joueur, depuis la mission 1, avec la difficulté de la "
     "borne et 3 vies. Sans continuer ni tricher. Tes meilleurs scores sont gardés. Ta partie en cours s'arrête."},
    {"Speedrun", "Course contre la montre"},
    {"Play the whole game against the clock. For one player, from Mission 1. The time starts when you land and stops "
     "with the last hit on the last boss. No saves, rewind, fast forward, cheats or training. This leaves the game "
     "you're in.",
     "Tout le jeu contre la montre, à un joueur, depuis la mission 1. Le temps part à ton arrivée et s'arrête au "
     "dernier coup sur le dernier boss. Sans sauvegarde, triche ni entraînement. Ta partie en cours s'arrête."},
    {"Start there", "Y aller maintenant"},
    {"Starts a new game right now, at the place picked in Mission and Start from. With Mission on The game's, that's "
     "Mission 1. You'll leave the game you're in.",
     "Commence tout de suite une partie à l'endroit choisi avec Mission et Commencer à. Avec Celle du jeu, c'est la "
     "mission 1. Ta partie en cours s'arrête."},
    {"Less input lag", "Réponse plus rapide"},
    {"Ways to see your button presses sooner. The game itself plays exactly the same with any of them.",
     "Pour voir plus tôt l'effet de tes appuis. Le jeu lui-même reste exactement le même."},
    {"Test menu", "Menu de test"},
    {"GunRun's settings override the ones in here, like Difficulty and Lives. The arcade board's test switch. It "
     "opens the game's test menu, with its settings, tests and bookkeeping.",
     "L'interrupteur de test de la borne : il ouvre le menu de test du jeu, avec ses réglages et ses compteurs. Les "
     "réglages de GunRun, comme Difficulté et Vies, passent avant ceux de ce menu."},
    {"Gadgets", "Mesures"},
    {"empty", "vide"},
    {"none yet", "aucune"},
    {"Yes", "Oui"},
    {"No", "Non"},
    {"Reset all options", "Tout remettre par défaut"},
    {"Reset all options: are you sure?", "Tout remettre par défaut : sûr ?"},
    {"Reset all", "Tout remettre"},
    {"Puts every option on this page back to its default.", "Remet toutes les options de cette page par défaut."},
    {"Keeps every option as it is.", "Garde toutes les options telles quelles."},
    {"Reset to defaults.", "Remis par défaut."},
    {"Every option is back as it first was.", "Toutes les options sont revenues par défaut."},
    {"Closes the game.", "Ferme le jeu."},
    {"Goes back to the title.", "Revient à l'écran titre."},
    {"Saves your game in this slot.", "Garde ta partie dans cette case."},
    {"The state could not be saved.", "La sauvegarde n'a pas marché."},
    {"No state in that slot (or one from another version).",
     "Pas de sauvegarde dans cette case (ou d'une autre version)."},
    {"Saved.", "Sauvegardé."},
    {"You can only save during a mission.", "On ne peut sauver que pendant une mission."},
    {"There's no save in this slot.", "Pas de sauvegarde dans cette case."},
    {"Slot {}", "Case {}"},
    {"{} of {}", "{} sur {}"},
    {"{} changed", "{} modifiés"},
    {"{} again to quit the game.", "Encore une fois pour quitter le jeu."},
    {"{} again to reset the game.", "Encore une fois pour revenir au titre."},
    {"Left and right pick the slot. Press anything else when you're done.", "Gauche et droite choisissent la case."},
    {"Left/Right: the slot (1-{}) that Save state and Load state use.",
     "La case (1 à {}) qu'utilisent Sauver et Charger."},
    {"Back to the first page. Left does the same.", "Retour à la première page."},
    {"Turns the game's sound off or back on.", "Coupe ou remet le son du jeu."},
    {"Mute", "Muet"},
    {"Save", "Sauver"},
    {"Load", "Charger"},
    {"Picture", "Affichage"},
    {"Look", "Style"},
    {"On-screen info", "Infos sur l'image"},
    {"Sure?", "Sûr ?"},
    {"CHANGE LANGUAGE?", "CHANGER LA LANGUE ?"},
    {"The game will restart from its title, and you'll lose your place. Save first if you want to keep it. A save "
     "keeps the language it was made in.",
     "Le jeu va redémarrer à son titre, et ta partie en cours sera perdue. Sauve d'abord si tu veux la garder. Une "
     "sauvegarde garde la langue dans laquelle elle a été faite."},
    {"Continue", "Continuer"},
    {"Cancel", "Annuler"},
    {"This couldn't be saved.", "La sauvegarde n'a pas marché."},
    {"Loads the save in this slot.", "Reprend la sauvegarde de cette case."},
    {"Loads the save in this slot. That ends your Score attack run.",
     "Reprend la sauvegarde de cette case. Ta Course au score s'arrête."},
    {"Puts every option back to its default, and the speed back to full.",
     "Remet toutes les options par défaut, et la vitesse normale."},
    {"Play", "Jouer"},
    {"Advanced", "Avancé"},
    {"Options you'll rarely need.", "Des réglages dont tu auras rarement besoin."},
    {"Pick a mission", "Choisir une mission"},
    {"Start at any mission, at a later part of it or at its boss.",
     "Commence à la mission de ton choix, à une partie plus loin ou au boss."},
    {"Boss Rush", "Boss à la suite"},
    {"All bosses", "Tous les boss"},
    {"Fight the boss of every mission against the clock, or just one of them.",
     "Affronte le boss de chaque mission contre la montre, ou un seul d'entre eux."},
    {"Fight the boss of every mission against the clock, one after the other. For one player, from the boss of "
     "Mission 1. The time only runs during the fights. No saves, rewind, fast forward, cheats or training. This "
     "leaves the game you're in.",
     "Affronte les boss de toutes les missions contre la montre, l'un après l'autre. Pour un joueur, à partir du "
     "boss de la mission 1. Le temps ne compte que pendant les combats. Pas de sauvegarde, de triche ni "
     "d'entraînement. Cela quitte la partie en cours."},
    {"Fight this boss alone against the clock. For one player. The time only runs during the fight. No saves, "
     "rewind, fast forward, cheats or training. This leaves the game you're in.",
     "Affronte seulement ce boss, contre la montre. Pour un joueur. Le temps ne compte que pendant le combat. Pas de "
     "sauvegarde, de triche ni d'entraînement. Cela quitte la partie en cours."},
    {"Boss health bar", "Barre de vie du boss"},
    {"Shows you how close a boss is to dying, with its name, at the top of the screen.",
     "Montre en haut de l'écran le nom du boss et ce qu'il lui reste de vie."},
    {"Shows a boss's name and how much health it has left, at the top of the screen.",
     "Montre en haut de l'écran le nom du boss et ce qu'il lui reste de vie."},
    {"Music volume", "Musique"},
    {"Effects volume", "Effets sonores"},
    {"How loud the music is.", "Le volume de la musique."},
    {"How loud the sound effects and voices are.", "Le volume des effets sonores et des voix."},
    {"Turns the music up or down.", "Monte ou baisse la musique."},
    {"Turns the sound effects and voices up or down.", "Monte ou baisse les effets sonores et les voix."},
    {"Turns the whole game up or down.", "Monte ou baisse tout le son du jeu."},
    {"Slug attack", "Attaque du Slug"},
    {"Shoot + Jump", "Tir + Saut"},
    {"D", "D"},
    {"The button that makes your Slug charge and blow up. Pick D if jumping with Rapid fire on sets it off by "
     "accident: Shoot and Jump together no longer do it then. D is V on the keyboard and Y on a gamepad, unless you "
     "changed it.",
     "Le bouton qui lance ton Slug sur l'ennemi et le fait exploser. Choisis D si l'attaque part sans le vouloir "
     "quand tu sautes avec le tir automatique : Tir et Saut ensemble ne la lancent alors plus."},
    {"The button that makes your Slug charge and blow up. With D, pressing Shoot and Jump together no longer does "
     "it, so you can jump while you keep firing. D is V on the keyboard and Y on a gamepad, unless you changed it.",
     "Le bouton qui lance ton Slug sur l'ennemi et le fait exploser. Avec D, Tir et Saut ensemble ne la lancent plus "
     ": tu peux sauter en continuant de tirer."},
    {"How hard the game is. 1 is the easiest and 8 the hardest. The arcade used 4.",
     "La difficulté du jeu, de 1 (la plus facile) à 8 (la plus dure). La borne était sur 4."},
    {"More lives let you last longer before you have to continue. The arcade gave you 3.",
     "Avec plus de vies, tu tiens plus longtemps avant de devoir continuer. La borne en donnait 3."},
    {"Lets you play on after a Game Over. Turn it off if you want a Game Over to be the end.",
     "Permet de continuer après un Game Over. Désactive-le si un Game Over doit être la fin."},
    {"Optimized gets rid of most of the original slowdown, so big fights run smoothly. It runs the Neo Geo's CPU at "
     "200%. Arcade keeps the slowdown. We recommend Optimized.",
     "Fluide supprime presque tous les ralentissements d'origine : les gros combats restent fluides. Le processeur "
     "de la Neo Geo tourne à 200 %. Arcade garde les ralentissements. Fluide est conseillé."},
    {"Choose red or white blood. Japan's arcades had red, most other countries got white.",
     "Choisis du sang rouge ou blanc. Il était rouge au Japon, et blanc dans la plupart des autres pays."},
    {"Choose red or white blood. The arcade machine had white.",
     "Choisis du sang rouge ou blanc. Il était blanc sur la borne."},
    {"Makes a Slug's Vulcan easier to aim. Hold fire to lock its angle and keep shooting while you move. Let go to "
     "turn it again. The arcade didn't have this.",
     "Rend la mitrailleuse du Slug plus facile à viser. Garde le tir appuyé pour bloquer son angle et tirer en te "
     "déplaçant. Relâche pour la tourner de nouveau. La borne n'avait pas cette option."},
    {"Gives you more time on the clock. The arcade gave you 60.",
     "Te donne plus de temps au chronomètre. La borne donnait 60."},
    {"Play without putting in coins. With it off, you need a coin before you can start, like in the arcade. On a "
     "gamepad, choose a button for Coin under Controls first.",
     "Joue sans mettre de pièce. Désactivé, il faut une pièce pour commencer, comme sur la borne : START la met pour "
     "toi."},
    {"On needs no coins. Off is like the real machine: put a coin in first. On a gamepad, choose a button for Coin "
     "under Controls.",
     "Activé : pas besoin de pièce. Désactivé : il faut une pièce pour commencer, comme sur la borne. START la met "
     "pour toi."},
    {"The language you read in the game. Metal Slug 5 only has English and Japanese.",
     "La langue des textes du jeu. Metal Slug 5 n'a que l'anglais et le japonais."},
    {"The language you read in the game.", "La langue des textes du jeu."},
    {"Straight to the title", "Directement au titre"},
    {"Gets you into the game faster by skipping the logos.", "Passe les logos pour arriver plus vite au jeu."},
    {"Gives you a moment to get ready before the game goes on.",
     "Te laisse un moment pour te préparer avant que le jeu reprenne."},
    {"Lets you hear the title screen and demos. Turn it off if you want them quiet.",
     "Fait entendre l'écran titre et les démos. Désactive-le pour les rendre muets."},
    {"Shows the instructions when you start a game. Turn it off to get going sooner.",
     "Montre les instructions au début d'une partie. Désactive-le pour commencer plus vite."},
    {"Shows which difficulty you're on, at the bottom of the screen. In the arcade, only the first game did.",
     "Montre la difficulté en bas de l'écran. Sur les bornes, seul le premier jeu le faisait."},
    {"Shows how many coins you have left. With Free play on, you don't need it.",
     "Montre combien de pièces il te reste. Inutile si les parties gratuites sont activées."},
    {"Makes everything move more smoothly. The game itself plays the same. It adds a little input lag, and you may "
     "see glitches.",
     "Rend tous les mouvements plus fluides. Le jeu lui-même ne change pas. Les boutons répondent un peu moins vite, "
     "et de petits défauts d'image sont possibles."},
    {"Turns the options under Less input lag off.", "Désactive les options de Réponse plus rapide."},
    {"Turn this off if bright flashes bother your eyes. Small ones, like on enemies you hit, stay.",
     "Désactive-le si les grands éclairs te gênent. Les petits, comme sur les ennemis touchés, restent."},
    {"Normal is as big as fits without stretching. Stretch to fill covers the whole screen, which can look wider. "
     "Integer scale gives you the most even pixels, with a frame around the picture.",
     "Normale est la plus grande sans déformer. Étirée remplit tout l'écran, et peut paraître plus large. Pixels "
     "entiers donne les pixels les plus réguliers, avec un cadre autour de l'image."},
    {"Shows you whether your computer keeps up, in the top right corner. It should say 59, the Neo Geo's own speed.",
     "Montre en haut à droite si l'appareil suit bien. Il doit indiquer 59, la vitesse de la Neo Geo."},
    {"Shows you how long it takes until a button press is on the picture. Your screen adds a little on top of that.",
     "Montre le temps entre un appui et son effet à l'image. L'écran en ajoute un peu."},
    {"Makes the readouts easier to read, or less in the way. High contrast is the most solid, Faint the most "
     "see-through.",
     "Rend les affichages plus lisibles ou plus discrets. Contraste fort est le plus opaque, Léger le plus "
     "transparent."},
    {"Turn this on if the sound is harsh on headphones or good speakers. Softer takes off more than Soft.",
     "Active-le si le son est agressif au casque ou sur de bonnes enceintes. Très doux adoucit davantage que Doux."},
    {"Hold the shoot button instead of tapping it. In a Slug, Vulcan Fix comes first: with it on, holding still "
     "locks the angle.",
     "Garde le bouton de tir appuyé au lieu de le marteler. Dans un Slug, Canon verrouillé passe avant : s'il est "
     "activé, garder le tir bloque l'angle."},
    {"Hold the shoot button instead of tapping it.", "Garde le bouton de tir appuyé au lieu de le marteler."},
    {"Lets you feel it in your controller when you fire and when you get hit.",
     "Fait vibrer la manette quand tu tires et quand tu es touché."},
    {"Shows your button presses sooner, by skipping the few frames the game takes to react. It plays the same. It "
     "needs a fast PC, even more so with 2 or more frames. Auto uses as many as your PC can handle, up to 3.",
     "Montre plus tôt l'effet de tes appuis, en sautant les quelques images que le jeu met à réagir. Le jeu ne "
     "change pas. Demande un appareil rapide, surtout avec 2 images ou plus. Auto en saute autant que l'appareil le "
     "peut, jusqu'à 3."},
    {"Shows your button presses about 8 ms sooner. It uses a bit more of your processor, and does nothing while "
     "Rapid fire is on.",
     "Montre l'effet de tes appuis environ 8 ms plus tôt. Utilise un peu plus le processeur, et ne fait rien quand "
     "le tir automatique est activé."},
    {"Shows your button presses a little sooner. It does nothing while Rapid fire is on.",
     "Montre l'effet de tes appuis un peu plus tôt. Ne fait rien quand le tir automatique est activé."},
    {"Shows everything 17 ms sooner than the arcade machine did. It needs a fast PC, and turns itself off for a "
     "while if the picture can't keep up.",
     "Montre tout 17 ms plus tôt que la borne. Demande un appareil rapide, et se coupe un moment si l'image ne suit "
     "pas."},
    {"Shows you exactly what can hit what, with boxes over the picture. Change the color of each kind below, or hide "
     "it.",
     "Montre exactement ce qui peut toucher quoi, avec des cadres sur l'image. Change la couleur de chaque sorte "
     "ci-dessous, ou cache-la."},
    {"Shows you exactly what can hit what, with boxes over the picture.",
     "Montre exactement ce qui peut toucher quoi, avec des cadres sur l'image."},
    {"Start every life with the weapon you pick.", "Commence chaque vie avec l'arme choisie."},
    {"Keep your special weapon for as long as you like. It never runs out.",
     "Garde ton arme spéciale aussi longtemps que tu veux. Elle ne s'épuise jamais."},
    {"Get a Slug whenever there isn't one around. Press D, which is V on the keyboard and Y on a gamepad unless you "
     "changed it.",
     "Fais venir un Slug quand il n'y en a pas. Appuie sur D."},
    {"Your vehicle never breaks down, however often it gets hit.",
     "Ton véhicule n'est jamais détruit, quel que soit le nombre de coups reçus."},
    {"Take as long as you like. The clock never runs down.", "Prends tout ton temps. Le chronomètre ne descend plus."},
    {"You beat the boss!", "Boss vaincu !"},
    {"You beat every boss!", "Tous les boss sont vaincus !"},
    {"Bosses beaten", "Boss vaincus"},
    {"Turns 60fps off.", "Désactive 60 images/s."},
    {"Changing it restarts the game from its title, and you'll be asked first.",
     "En changer relance le jeu à son titre, après confirmation."},
    {"Changes right away.", "Change tout de suite."},
    {"Choose red or white blood. Japan's arcades had red, most other countries got white. Takes effect the next time "
     "you start the game.",
     "Choisis du sang rouge ou blanc. Il était rouge au Japon, et blanc dans la plupart des autres pays. Compte au "
     "prochain lancement du jeu."},
    {"Gives you more time on the clock. The arcade gave you 60. Takes effect the next time you start the game.",
     "Te donne plus de temps au chronomètre. La borne donnait 60. Compte au prochain lancement du jeu."},
    {"How hard the game is. 1 is the easiest and 8 the hardest. The arcade used 4. Takes effect the next time you "
     "start the game.",
     "La difficulté du jeu, de 1 (la plus facile) à 8 (la plus dure). La borne était sur 4. Compte au prochain "
     "lancement du jeu."},
    {"How hard the game is. 1 is the easiest and 8 the hardest. The arcade used 4. Takes effect with your next new "
     "game.",
     "La difficulté du jeu, de 1 (la plus facile) à 8 (la plus dure). La borne était sur 4. Compte à partir de ta "
     "prochaine partie."},
    {"How loud the music is. Changes right away.", "Le volume de la musique. Change tout de suite."},
    {"How loud the sound effects and voices are. Changes right away.",
     "Le volume des effets sonores et des voix. Change tout de suite."},
    {"Lets you hear the title screen and demos. Turn it off if you want them quiet. Takes effect the next time you "
     "start the game.",
     "Fait entendre l'écran titre et les démos. Désactive-le pour les rendre muets. Compte au prochain lancement du "
     "jeu."},
    {"Lets you play on after a Game Over. Turn it off if you want a Game Over to be the end. Takes effect the next "
     "time you start the game.",
     "Permet de continuer après un Game Over. Désactive-le si un Game Over doit être la fin. Compte au prochain "
     "lancement du jeu."},
    {"Makes everything move more smoothly. The game itself plays the same. It adds a little input lag, and you may "
     "see glitches. Turns the options under Less input lag off.",
     "Rend tous les mouvements plus fluides. Le jeu lui-même ne change pas. Les boutons répondent un peu moins vite, "
     "et de petits défauts d'image sont possibles. Désactive les options de Réponse plus rapide."},
    {"More lives let you last longer before you have to continue. The arcade gave you 3. Takes effect the next time "
     "you start the game.",
     "Avec plus de vies, tu tiens plus longtemps avant de devoir continuer. La borne en donnait 3. Compte au "
     "prochain lancement du jeu."},
    {"More lives let you last longer before you have to continue. The arcade gave you 3. Takes effect with your next "
     "new game.",
     "Avec plus de vies, tu tiens plus longtemps avant de devoir continuer. La borne en donnait 3. Compte à partir "
     "de ta prochaine partie."},
    {"On needs no coins. Off is like the real machine: put a coin in first. On a gamepad, choose a button for Coin "
     "under Controls. Takes effect the next time you start the game.",
     "Activé : pas besoin de pièce. Désactivé : il faut une pièce pour commencer, comme sur la borne. START la met "
     "pour toi. Compte au prochain lancement du jeu."},
    {"Play without putting in coins. With it off, you need a coin before you can start, like in the arcade. On a "
     "gamepad, choose a button for Coin under Controls first. Takes effect the next time you start the game.",
     "Joue sans mettre de pièce. Désactivé, il faut une pièce pour commencer, comme sur la borne : START la met pour "
     "toi. Compte au prochain lancement du jeu."},
    {"Shows a boss's name and how much health it has left, at the top of the screen. Changes right away.",
     "Montre en haut de l'écran le nom du boss et ce qu'il lui reste de vie. Change tout de suite."},
    {"Shows everything 17 ms sooner than the arcade machine did. It needs a fast PC, and turns itself off for a "
     "while if the picture can't keep up. Turns 60fps off.",
     "Montre tout 17 ms plus tôt que la borne. Demande un appareil rapide, et se coupe un moment si l'image ne suit "
     "pas. Désactive 60 images/s."},
    {"Shows the instructions when you start a game. Turn it off to get going sooner. Takes effect the next time you "
     "start the game.",
     "Montre les instructions au début d'une partie. Désactive-le pour commencer plus vite. Compte au prochain "
     "lancement du jeu."},
    {"Shows which difficulty you're on, at the bottom of the screen. In the arcade, only the first game did. Takes "
     "effect the next time you start the game.",
     "Montre la difficulté en bas de l'écran. Sur les bornes, seul le premier jeu le faisait. Compte au prochain "
     "lancement du jeu."},
    {"Shows your button presses about 8 ms sooner. It uses a bit more of your processor, and does nothing while "
     "Rapid fire is on. Turns 60fps off.",
     "Montre l'effet de tes appuis environ 8 ms plus tôt. Utilise un peu plus le processeur, et ne fait rien quand "
     "le tir automatique est activé. Désactive 60 images/s."},
    {"Shows your button presses sooner, by skipping the few frames the game takes to react. It plays the same. It "
     "needs a fast PC, even more so with 2 or more frames. Auto uses as many as your PC can handle, up to 3. Turns "
     "60fps off.",
     "Montre plus tôt l'effet de tes appuis, en sautant les quelques images que le jeu met à réagir. Le jeu ne "
     "change pas. Demande un appareil rapide, surtout avec 2 images ou plus. Auto en saute autant que l'appareil le "
     "peut, jusqu'à 3. Désactive 60 images/s."},
    {"The button that makes your Slug charge and blow up. With D, pressing Shoot and Jump together no longer does "
     "it, so you can jump while you keep firing. D is V on the keyboard and Y on a gamepad, unless you changed it. "
     "Changes right away.",
     "Le bouton qui lance ton Slug sur l'ennemi et le fait exploser. Avec D, Tir et Saut ensemble ne la lancent plus "
     ": tu peux sauter en continuant de tirer. Change tout de suite."},
    {"The language you read in the game. Changing it restarts the game from its title, and you'll be asked first.",
     "La langue des textes du jeu. En changer relance le jeu à son titre, après confirmation."},
};

} // namespace recomp::i18n
