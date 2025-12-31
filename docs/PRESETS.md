# CMake Presets - Guide d'Utilisation

Ce projet utilise les **CMake Presets** pour simplifier la configuration du build avec différents niveaux d'optimisation.

## 📋 Presets Disponibles

| Preset | Description | Flags |
|--------|-------------|-------|
| `debug` | Développement | `-g -O0` |
| `o3-native` | **Recommandé** - Optimisé pour CPU actuel | `-O3 -march=native` |
| `gcc-ofast-native` | Aggressif - Performance maximale | `-Ofast -march=native -mtune=native -ffast-math` |

---

## 🚀 Utilisation Rapide

```bash
# Lister les presets disponibles
cmake --list-presets

# Configurer avec un preset
cmake --preset o3-native

# Compiler
cmake --build build/o3-native

# Lancer les tests
./build/o3-native/fast_intersection_tests

# Lancer les benchmarks
./build/o3-native/fast_intersection_benchmarks
```

---

## 📊 Comparaison de Performance

### Comparer O3 vs Ofast

```bash
# Builder O3 Native
cmake --preset o3-native
cmake --build build/o3-native --target fast_intersection_benchmarks
./build/o3-native/fast_intersection_benchmarks \
    --benchmark_out=o3.json \
    --benchmark_out_format=json

# Builder GCC Ofast Native
cmake --preset gcc-ofast-native
cmake --build build/gcc-ofast-native --target fast_intersection_benchmarks
./build/gcc-ofast-native/fast_intersection_benchmarks \
    --benchmark_out=ofast.json \
    --benchmark_out_format=json

# Comparer les résultats
python3 scripts/compare_benchmarks.py o3.json ofast.json
```

### Exemple de Sortie

```
Benchmark                | o3.json        | ofast.json     |
-------------------------------------------------------
Naive/XSmall           | 1.45 µs       | 1.42 µs        | +2.07%
Naive/Small            | 18.75 µs      | 18.12 µs       | +3.45%
Naive/Medium           | 316.72 µs     | 305.43 µs     | +3.67%
Naive/Large            | 3.42 ms       | 3.28 ms        | +4.12%

SUMMARY
gcc-ofast-native       : +3.20% (geometric mean over 10 benchmarks)
```

---

## ⚠️ Notes Importantes

### Preset `gcc-ofast-native`

Le preset `gcc-ofast-native` utilise `-Ofast` et `-ffast-math` qui peuvent :

- **Violer la norme IEEE 754** pour les calculs flottants
- **Réarranger les expressions** mathématiques
- **Affecter la précision** des calculs

**Recommandation :** Vérifiez toujours que les tests passent avec ce preset !

```bash
# Toujours vérifier avec O3 Native d'abord
cmake --preset o3-native
cmake --build build/o3-native
./build/o3-native/fast_intersection_tests

# Puis tester Ofast
cmake --preset gcc-ofast-native
cmake --build build/gcc-ofast-native
./build/gcc-ofast-native/fast_intersection_tests
```

---

## 📁 Structure des Répertoires

```
build/
├── debug/
│   └── fast_intersection_tests
├── o3-native/
│   ├── fast_intersection_tests
│   └── fast_intersection_benchmarks
└── gcc-ofast-native/
    └── fast_intersection_benchmarks
```

---

## 💡 Workflow Recommandé

1. **Développement** : utilisez `debug`
2. **Tests normaux** : utilisez `o3-native`
3. **Benchmarks finaux** : comparez `o3-native` vs `gcc-ofast-native`

---

## 🔧 Ajouter un Preset Personnel

Pour ajouter votre propre preset (ex: pour un CPU spécifique) :

Créez `CMakeUserPresets.json` (déjà dans `.gitignore`) :

```json
{
  "version": 3,
  "cmakeMinimumRequired": {
    "major": 3,
    "minor": 20,
    "patch": 0
  },
  "configurePresets": [
    {
      "name": "gcc-zen3",
      "displayName": "GCC Optimized for AMD Zen 3",
      "binaryDir": "${sourceDir}/build/gcc-zen3",
      "generator": "Ninja",
      "cacheVariables": {
        "CMAKE_CXX_COMPILER": "g++",
        "CMAKE_CXX_FLAGS_RELEASE": "-O3 -march=znver3 -mtune=znver3 -DNDEBUG"
      }
    }
  ]
}
```

---

## 📖 Référence des Flags

| Flag | Description |
|------|-------------|
| `-O3` | Optimisation niveau 3 (safe) |
| `-Ofast` | Optimisation agressive (peut violer IEEE 754) |
| `-march=native` | Optimise pour le CPU exact de la machine |
| `-mtune=native` | Optimise le scheduling pour le CPU exact |
| `-ffast-math` | Active les optimisations mathématiques agressives |
| `-DNDEBUG` | Désactive les assertions `assert()` |
