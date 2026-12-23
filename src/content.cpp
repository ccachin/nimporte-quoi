#include "content.h"
#include <cstdio>

#define CHOOSE(a) (a[pick(sizeof(a)/sizeof((a)[0]))])

uint32_t Generator::next() {
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return state;
}

const char* categoryName(Category c) {
    switch(c) {
        case Category::Proverbe: return "PROVERBE";
        case Category::Philosophie: return "PENSÉE DU JOUR";
        case Category::Actualite: return "FLASH INFO";
        case Category::Conseil: return "CONSEIL DU JOUR";
        case Category::Statistique: return "LE CHIFFRE DU JOUR";
        case Category::Erreur: return "DIAGNOSTIC";
        case Category::Secret: return "MESSAGE SECRET";
        default: return "TOUS LES MODES";
    }
}

Message Generator::make(Category c) {
    Message result{c, categoryName(c), "", "", 0};
    switch(c) {
        case Category::Proverbe: {
            static const char* fixed[] = {
                "On ne fait pas d'omelette sans casser l'ambiance.",
                "L'habit ne fait pas le grille-pain.",
                "Petit à petit, l'oignon fait son nid.",
                "Qui sème le doute récolte des navets.",
                "Tous les chemins mènent au frigo.",
                "Il ne faut pas pousser mémé dans le Wi-Fi.",
                "La nuit porte conseil, mais le canapé aussi.",
                "Il n'y a pas de fumée sans raclette.",
                "Après la pluie vient le carrelage.",
                "Un tiens vaut mieux que deux brocolis."
            };
            static const char* starts[] = {
                "Il ne faut jamais contrarier",
                "Mieux vaut apprivoiser",
                "Le bonheur commence par",
                "Tout finit par ressembler à",
                "Qui dort n'entend pas",
                "Ne sous-estime jamais",
                "La patience vient à bout de",
                "Un jour, tu comprendras",
                "Le sage ne dérange jamais",
                "Rien ne vaut"
            };
            static const char* ends[] = {
                "un grille-pain susceptible.",
                "une courgette en crise.",
                "le silence des chaussettes.",
                "un poulet en télétravail.",
                "la solitude du ravioli.",
                "un cactus mal renseigné.",
                "le doute d'une aubergine.",
                "un lundi sans mode d'emploi.",
                "la dignité d'un cornichon.",
                "un pingouin en RTT.",
                "le destin d'une pantoufle.",
                "une raclette philosophique.",
                "le côté obscur du beurre.",
                "un biscuit en burnout."
            };
            if (pick(4)==0) result.body = CHOOSE(fixed);
            else result.body = std::string(CHOOSE(starts)) + " " + CHOOSE(ends);
            result.footer = "Transmission orale douteuse";
            result.mood = 1;
            break;
        }
        case Category::Philosophie: {
            static const char* starts[] = {
                "Le sage contemple", "L'homme libre comprend",
                "La vérité se cache derrière", "L'ignorance commence avec",
                "La sagesse appartient à celui qui écoute",
                "Le sens de la vie ressemble à"
            };
            static const char* ends[] = {
                "le silence du micro-ondes.", "la profondeur d'un pot de yaourt.",
                "une soupe sans conviction.", "un escargot pressé.",
                "le regard vide du grille-pain.", "une patate qui doute.",
                "le dernier bout de fromage.", "une télécommande perdue."
            };
            static const char* authors[] = {
                "Un philosophe non identifié", "Socrate, probablement pas",
                "Source : un caillou", "Proverbe apocryphe", "Un sage en pause"
            };
            result.body = std::string(CHOOSE(starts)) + " " + CHOOSE(ends);
            result.footer = CHOOSE(authors);
            result.mood = 4;
            break;
        }
        case Category::Actualite: {
            static const char* subjects[] = {
                "Les escargots", "Les chaussettes", "Les courgettes",
                "Les pigeons", "Les grille-pains", "Les robots",
                "Les croissants", "Les cactus"
            };
            static const char* events[] = {
                "demandent une pause syndicale.",
                "refusent le passage à l'heure d'été.",
                "annoncent leur indépendance.",
                "réclament des excuses publiques.",
                "reportent leur réunion à lundi.",
                "annoncent une grève du silence.",
                "exigent un référendum sur le canapé.",
                "suspendent toute activité logique."
            };
            result.body = std::string(CHOOSE(subjects)) + " " + CHOOSE(events);
            result.footer = "Agence de presse imaginaire";
            result.mood = 2;
            break;
        }
        case Category::Conseil: {
            static const char* tips[] = {
                "Fais semblant de savoir. Personne ne vérifiera.",
                "Prends du recul. Attention au mur.",
                "Si tu ne réussis pas, change de sujet.",
                "Lève-toi tôt pour pouvoir te recoucher plus vite.",
                "Ne remets pas à demain ce que tu peux oublier.",
                "Sois toi-même. Les autres sont déjà occupés.",
                "Sors de ta zone de confort. Puis rentre.",
                "Fais une liste des choses auxquelles tu ne penseras pas.",
                "Respire. C'est déjà un début.",
                "Ne laisse jamais une bonne sieste gâcher ton chômage du cerveau.",
                "Fixe-toi des objectifs. Regarde-les de loin.",
                "Travaille sur toi. Mais pas aujourd'hui."
            };
            result.body = CHOOSE(tips);
            result.footer = "Développement personnel inversé";
            result.mood = 0;
            break;
        }
        case Category::Statistique: {
            static const char* facts[] = {
                "des chaussettes disparues n'ont jamais été retrouvées.",
                "des lundis commencent un lundi.",
                "des gens qui improvisent n'avaient rien prévu.",
                "des grille-pains refusent de parler.",
                "des questions inutiles méritent quand même une réponse.",
                "des courgettes ignorent leur potentiel.",
                "des statistiques sont inventées sur place.",
                "des pauses café mériteraient une pause café."
            };
            char pct[12];
            snprintf(pct, sizeof(pct), "%u %%", 42 + pick(58));
            result.body = std::string(pct) + " " + CHOOSE(facts);
            result.footer = "Source : mon imagination";
            result.mood = 4;
            break;
        }
        case Category::Erreur: {
            static const char* errors[] = {
                "Intelligence détectée.\nAucune preuve trouvée.",
                "Motivation introuvable.\nRedémarrage inutile.",
                "Logique indisponible.\nVeuillez réessayer hier.",
                "Erreur de jugement.\nVersion définitive.",
                "Mémoire pleine.\nRien d'intéressant dedans.",
                "Mise à jour refusée.\nLe cerveau est en congé.",
                "Sens de la vie non trouvé.\nVérifiez le câblage.",
                "Connexion au bon sens perdue.\nNe paniquez pas."
            };
            char code[30];
            snprintf(code, sizeof(code), "ERREUR %03u", 40 + pick(960));
            result.title = code;
            result.body = CHOOSE(errors);
            result.footer = "Diagnostic fictif";
            result.mood = 2;
            break;
        }
        case Category::Secret: {
            static const char* secrets[] = {
                "Félicitations. Tu as débloqué absolument rien.",
                "Diplôme de procrastination. Mention très bien.",
                "Tu es le 42e humain à ne rien comprendre.",
                "Accès au vide intersidéral autorisé.",
                "Le hamster du système te remercie.",
                "Secret ultime : le bouton était le bouton.",
                "Procrastibricolage : fabriquer pour éviter de finir ses projets.",
                "Horoscope : aujourd'hui, quelque chose va probablement se passer.",
                "Frigoréflexion : contemplation du frigo sans objectif précis.",
                "Tu peux maintenant retourner à tes activités inutiles."
            };
            result.body = CHOOSE(secrets);
            result.footer = "ÉDITION CONFIDENTIELLE";
            result.mood = 3;
            break;
        }
        default: break;
    }
    return result;
}

Message Generator::draw(Category mode) {
    for (int i = 0; i < 20; ++i) {
        Category c = mode;
        if (c == Category::Automatique) {
            unsigned r = pick(100);
            c = r < 40 ? Category::Proverbe :
                r < 60 ? Category::Philosophie :
                r < 75 ? Category::Actualite :
                r < 85 ? Category::Conseil :
                r < 94 ? Category::Statistique :
                r < 99 ? Category::Erreur : Category::Secret;
        }
        Message m = make(c);
        if (m.body != previous) {
            previous = m.body;
            return m;
        }
    }
    Message m = make(Category::Proverbe);
    previous = m.body;
    return m;
}

Message Generator::special(const char* title, const char* body,
                           const char* footer, uint8_t mood) {
    previous = body;
    return {Category::Secret, title, body, footer, mood};
}
