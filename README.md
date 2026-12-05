# Raytracer CPU en C++

Moteur de rendu par lancer de rayons écrit en C++, réalisé dans le cadre de l'UE **HAI719I Programmation 3D** du Master IMAGINE (Université de Montpellier, 2025-2026).

Partant d'une simple intersection rayon-sphère, le moteur gère au final l'éclairage de Phong, les ombres douces, les surfaces miroir, le verre (réfraction et Fresnel) et le rendu de maillages triangulés.

<p align="center">
  <img src="images/07_verre.png" width="520" alt="Boîte de Cornell avec une sphère miroir et une sphère en verre">
</p>

## Fonctionnalités

- **Intersections** rayon-sphère, rayon-carré et rayon-triangle (coordonnées barycentriques)
- **Éclairage de Phong** : composantes ambiante, diffuse et spéculaire, plusieurs lumières
- **Ombres dures** par rayons d'ombre, puis **ombres douces** par échantillonnage Monte Carlo d'une lumière sphérique
- **Surfaces miroir** par réflexion récursive
- **Verre** : réfraction (Snell-Descartes) et coefficient de Fresnel (approximation de Schlick), avec gestion de l'entrée et de la sortie du rayon
- **Maillages** au format OFF, avec **interpolation des normales** (lissage de Phong)
- **Anticrénelage** par plusieurs rayons aléatoires par pixel

## Galerie

| Ombres douces, 32 échantillons | Ombres douces, 256 échantillons |
|:---:|:---:|
| ![Ombres douces à 32 échantillons](images/02_soft_shadows_32.png) | ![Ombres douces à 256 échantillons](images/03_soft_shadows_256.png) |

| Maillage sans interpolation | Maillage avec normales interpolées |
|:---:|:---:|
| ![Maillage facetté](images/05_maillage_facettes.png) | ![Maillage lissé](images/06_maillage_interpole.png) |

| Premier rendu (intersections seules) | Sphère miroir |
|:---:|:---:|
| ![Premier rendu](images/01_intersections.png) | ![Sphère miroir](images/04_miroir.png) |

## Compilation

Le projet utilise OpenGL et GLUT pour la fenêtre de prévisualisation. Sous Debian / Ubuntu :

```bash
sudo apt install g++ make freeglut3-dev libglu1-mesa-dev
make
./main
```

## Utilisation

La fenêtre affiche une prévisualisation OpenGL de la scène. Le rendu par lancer de rayons se lance depuis cette vue.

| Commande | Action |
|---|---|
| `r` | Lancer le rendu depuis le point de vue courant (image écrite dans `rendu.ppm`) |
| `+` | Passer à la scène suivante (sphère seule, carré seul, boîte de Cornell) |
| Clic gauche + glisser | Tourner autour de la scène |
| Clic droit + glisser | Déplacer la caméra |
| Clic molette + glisser | Zoomer |
| `w` | Basculer en affichage fil de fer |
| `f` | Plein écran |
| `q` / `Échap` | Quitter |

Le rendu tourne sur un seul cœur du processeur : comptez de quelques secondes à plusieurs minutes selon la taille de la fenêtre et le nombre d'échantillons des ombres douces (paramètre `shadowResolution` dans `src/Scene.h`).

## Structure du code

```text
.
├── main.cpp          Fenêtre GLUT, boucle de rendu, anticrénelage, écriture de l'image
├── src/
│   ├── Scene.h       Lancer de rayons récursif, éclairage, ombres, matériaux, scènes
│   ├── Sphere.h      Intersection rayon-sphère
│   ├── Square.h      Intersection rayon-carré
│   ├── Triangle.h    Intersection rayon-triangle (barycentriques)
│   ├── Mesh.h/.cpp   Chargement OFF et intersection des maillages
│   ├── Material.h    Matériaux : Phong, miroir, verre
│   └── …             Caméra, trackball, vecteurs, chargement d'images
├── data/meshes/      Maillages au format OFF
└── images/           Rendus utilisés dans ce README
```

## Pistes d'amélioration

- Structure d'accélération (BVH ou KD-tree) pour les maillages volumineux
- Rendu multithread
- Prise en charge des textures et des normal maps

## Crédits

Le code de base fourni pour l'UE (fenêtre gMini de Tamy Boubekeur, caméra, trackball, vecteurs, chargement des maillages et des images) a servi de point de départ. Les intersections, le lancer de rayons, l'éclairage, les ombres et les matériaux ont été implémentés par Jérémy Nicolas.
