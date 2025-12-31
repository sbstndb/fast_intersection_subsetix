# CSG sur Mesh Compressé par Intervalles

## Objectif
Implémenter des opérations booléennes (Union, Intersection, Différence) sur des meshes 3D compressés.

## Représentation
Le mesh est décrit par des intervalles sur l'axe X (Run-Length Encoding). La gestion des axes Y et Z est sparse (beaucoup de vide).

## Contrainte Matérielle
Initialement pensé pour CUDA (performance), le focus s'est déplacé vers du CPU haute performance (AVX, OpenMP) avec une contrainte de densité spécifique : **1 à 4 intervalles par ligne (Y, Z) maximum**.

---

## 1. Structure de Données : La "ActiveLineList"

Étant donné la nature sparse (peu d'intervalles par ligne), il est interdit de boucler sur toutes les coordonnées (Y, Z). On doit construire une liste compacte des seules lignes contenant des données (dans le Mesh A ou B).

- **Format** : Tableau plat de structures {y, z}
- **Avantage** : Élimine 99% des itérations vides, maximise l'efficacité du cache L1

---

## 2. Choix de l'Algorithme : Row-wise Merge (Approche 1)

Bien que l'Approche 3 (Global Event Stream) soit intéressante pour le GPU, elle est inefficace sur CPU pour de petits intervalles (overhead de tri et gestion de contexte trop élevé par rapport au travail utile).

On adopte donc l'**Approche 1 (Fusion Ligne à Ligne)** :
- Chaque thread (OpenMP) traite une ligne (y, z) indépendamment
- Les listes d'intervalles pour A et B sont fusionnées pour générer le résultat

---

## 3. Stratégie d'Optimisation CPU

Avec seulement 1 à 4 intervalles par ligne, nous sommes limités par la latence mémoire et les prédictions de branchements, pas par la puissance de calcul brut.

- **Multithreading (OpenMP)** : Utilisation de `schedule(static, 64)` et de Thread Local Storage (TLS) pour éviter la contention lors de l'écriture des résultats
- **Vectorisation** : L'AVX est inutile pour la fusion elle-même (listes trop courtes), mais peut servir à construire la ActiveLineList
- **Accès Mémoire** : L'approche "Fetch All, Compute, Store" est privilégiée : charger les 4 intervalles max dans des registres/variables locales, calculer, écrire

---

## 4. DÉVELOPPEMENT DÉTAILLÉ : Implémentation Branchless pour l'Intersection

C'est le point critique de performance. Avec des données minuscules, les branchements (if/else) dans la boucle de fusion causent des "pipeline stalls" (erreurs de prédiction). L'objectif est de créer une boucle 100% branchless utilisant des opérations CMOV (Conditional Move) et de l'arithmétique pure sur registres.

### Principes Clés

1. **Sentinelles Infinies** : On complète les tableaux d'intervalles locaux avec la valeur +INFINI à l'index 4. Cela permet de lire au-delà de la taille réelle des données sans jamais faire de test de fin de liste (out of bounds).

2. **Unrolling Fixe** : La boucle est déroulée exactement 8 fois (4 intervalles A + 4 intervalles B = 8 événements max). Pas de `while(i < count)`.

3. **CMOV** : L'utilisation de l'opérateur ternaire `condition ? val1 : val2` force le compilateur à utiliser des instructions de mouvement conditionnel, évitant les sauts.

### Implémentation C++ (Optimisée Intersection)

```cpp
#include <algorithm>
#include <limits>
#include <stdint.h>
#include <cstring>

// Structure compacte pour tenir dans les registres
struct Event {
    float x;
    int8_t delta; // +1 (Start) ou -1 (End)
};

struct Interval {
    float start;
    float end;
};

// Fonction de traitement d'une ligne UNIQUE pour l'INTERSECTION (A ∩ B)
// Entrée : Pointeurs vers les listes d'intervalles A et B, et leurs tailles (max 4)
// Sortie : Buffer résultat et nombre d'intervalles produits
void processIntersectionBranchless(
    const Event* listA, int countA,
    const Event* listB, int countB,
    Interval* outputBuffer, int& outCount)
{
    // --- 1. CHARGEMENT & SENTINELLES ---
    const float INF = std::numeric_limits<float>::infinity();

    // Buffers locaux sur la pile (L1 Cache speed)
    Event localA[5];
    Event localB[5];

    // Copie des données réelles
    std::memcpy(localA, listA, countA * sizeof(Event));
    std::memcpy(localB, listB, countB * sizeof(Event));

    // Remplissage du reste avec +INFINI pour éviter les if de fin de liste
    for(int i = countA; i < 5; ++i) localA[i] = {INF, 0};
    for(int i = countB; i < 5; ++i) localB[i] = {INF, 0};

    // --- 2. ÉTAT (Registres CPU) ---
    int idxA = 0;
    int idxB = 0;
    int cntA = 0; // Compteur activité Mesh A
    int cntB = 0; // Compteur activité Mesh B
    bool prevIntersect = false;

    // Buffer intermédiaire pour les transitions (max 8 événements)
    float transitionsX[8];
    bool transitionsType[8]; // true=Entrée, false=Sortie
    int transIdx = 0;

    // --- 3. BOUCLE BRANCHLESS (Unrolled 8x) ---
    // On itère 8 fois car le pire cas est 4A + 4B.
    // Aucun 'if' pour vérifier les limites, ni pour choisir A ou B.

    for (int k = 0; k < 8; ++k) {
        // A. Choix de l'événement minimum (CMOV)
        bool a_is_min = localA[idxA].x < localB[idxB].x;

        // Sélection des valeurs sans saut
        float curX = a_is_min ? localA[idxA].x : localB[idxB].x;
        int8_t curDelta = a_is_min ? localA[idxA].delta : localB[idxB].delta;

        // B. Incrémentation des index (Arithmétique)
        idxA += a_is_min ? 1 : 0;
        idxB += a_is_min ? 0 : 1;

        // C. Mise à jour des compteurs (Branchless)
        cntA += a_is_min ? curDelta : 0;
        cntB += a_is_min ? 0 : curDelta;

        // D. LOGIQUE INTERSECTION
        bool isInsideA = (cntA > 0);
        bool isInsideB = (cntB > 0);
        bool currIntersect = isInsideA && isInsideB;

        // E. Détection de changement d'état (Front montant/descendant)
        bool hasChanged = (currIntersect != prevIntersect);

        if (hasChanged) {
            transitionsX[transIdx] = curX;
            // Si on était false avant, c'est un Start (true), sinon End (false)
            transitionsType[transIdx] = !prevIntersect;
            transIdx++;
        }

        prevIntersect = currIntersect;
    }

    // --- 4. COMPACTION (Pairage Start/End) ---
    // On reformate la liste de transitions en Intervalles [Start, End]
    outCount = 0;
    for (int i = 0; i < transIdx; i += 2) {
        outputBuffer[outCount].start = transitionsX[i];
        outputBuffer[outCount].end   = transitionsX[i+1];
        outCount++;
    }
}
```

### Pourquoi cette implémentation est rapide ?

1. **Prédiction de branchement nulle** : Le processeur ne devine pas, il calcule tout (idxA et idxB sont calculés en parallèle) et sélectionne le bon résultat via CMOV.

2. **Latence masquée** : Toutes les données (localA, localB) vivent dans le cache L1 ou les registres. Aucun accès RAM dans la boucle.

3. **Déterminisme** : Le temps d'exécution est constant (8 itérations), ce qui est idéal pour le temps réel et le parallélisme.
