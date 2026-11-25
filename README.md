# 🗺️ Optimisation d'itinéraires sur réseau routier (C / Graphes / TSP-ACO)

![Language](https://img.shields.io/badge/Langage-C-00599C?style=flat-square)
![Build](https://img.shields.io/badge/Build-CMake-064F8C?style=flat-square)
![Algorithms](https://img.shields.io/badge/Algo-Dijkstra%20%7C%20TSP%20%7C%20ACO-orange?style=flat-square)
![Output](https://img.shields.io/badge/Visualisation-GeoJSON-2ea44f?style=flat-square)

Moteur de calcul et d'optimisation de tournées développé en **C** sur les réseaux routiers réels de **Laval** et de la **Mayenne**. Le programme modélise la carte sous forme de graphe orienté pondéré, calcule les plus courts chemins par **Dijkstra**, résout le problème du voyageur de commerce (**TSP**) par heuristique et **colonie de fourmis (ACO)**, puis exporte les trajets au format **GeoJSON** pour visualisation cartographique.

---

## Contexte du projet

Projet d'algorithmique et de théorie des graphes réalisé en binôme en 2ᵉ année à l'**ESIEA (campus de Laval)** par **Augustin Levrard** et **[Prénom] Masson**.

L'objectif était de concevoir une chaîne complète performante en **C pur**, sans bibliothèques algorithmiques externes, capable de traiter des graphes routiers de grande taille (données de Laval et du département de la Mayenne) tout en maîtrisant la complexité temporelle et la gestion mémoire.

---

## Fonctionnalités & Algorithmes

| Module | Fichiers | Description |
| :--- | :--- | :--- |
| **Structures de données** | `utils/heap_int.*`, `utils/list_int.*` | Implémentation *from scratch* d'un tas binaire (file de priorité) et de listes chaînées d'entiers |
| **Modélisation du graphe** | `graph/graph.*` | Chargement des réseaux routiers (`*_graph.txt`) et coordonnées d'intersections (`*_inter.txt`) |
| **Plus court chemin** | `graph/shortest_path.*` | Algorithme de **Dijkstra** accéléré par tas binaire et calcul de matrices de distances |
| **Problème du voyageur (TSP)** | `graph/tsp.*` | Résolution de tournées multi-étapes par **heuristique** puis optimisation par **colonie de fourmis (ACO)** |
| **Export cartographique** | `main.c` | Génération de fichiers `.geojson` visualisables directement sur carte |

---

## Jeu de données & Progression des tests

Le dépôt inclut les graphes réels de **Laval** et de la **Mayenne** (`data/`) ainsi qu'une suite de tests progressifs (`test/`) avec les sorties textuelles et cartographiques attendues :

1. **`test/1_dijkstra/`** — Calcul de plus courts chemins entre deux intersections.
2. **`test/2_path_matrix/`** — Construction de la matrice complète des plus courts chemins entre plusieurs points.
3. **`test/3_tsp_heuristic/`** — Résolution approchée du TSP par heuristique gloutonne/locale.
4. **`test/4_tsp_aco/`** — Optimisation du TSP par algorithme de colonie de fourmis (*Ant Colony Optimization*).
5. **`test/5_final/`** — Scénario complet combinant chargement du réseau, calcul des chemins et export GeoJSON.

> **Astuce visualisation :** GitHub affiche nativement les fichiers `.geojson` sur une carte interactive. Tu peux par exemple cliquer directement sur [`test/5_final/output.geojson`](test/5_final/output.geojson) pour visualiser l'itinéraire calculé sur la carte.

---

## Compilation et exécution

Le projet utilise **CMake** et se compile aussi bien sous Linux/macOS que sous Windows.

### 1. Cloner le dépôt

```bash
git clone [https://github.com/](https://github.com/)<ton-compte>/road-network-tsp-c.git
cd road-network-tsp-c