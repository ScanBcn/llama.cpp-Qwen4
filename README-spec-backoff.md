# llama.cpp amb pausa dels esborranys

Aquest repositori és el [llama.cpp oficial](https://github.com/ggml-org/llama.cpp) més una opció pròpia,
`--spec-backoff-p-min`. El `README.md` és el del projecte oficial i no s'ha tocat, per poder actualitzar sense conflictes.

## Quin problema resol

En la descodificació especulativa, un model petit proposa uns quants tokens (l'esborrany) i el model gran els comprova
tots de cop. Si els encerta, es guanya velocitat. Si no, la comprovació s'ha pagat igualment, i el resultat és més lent
que no fer servir cap esborrany. Passa quan el text no s'assembla al que coneix el model petit: per exemple, un
esborrany bo amb codi que ha d'escriure prosa en català.

## Què fa

Per a cada seqüència, mesura quina part dels tokens proposats accepta el model gran:

1. Compta l'encert cada 8 esborranys.
2. Si no arriba al mínim `P`, deixa de proposar durant 32 tokens.
3. Després torna a mesurar 8 esborranys. Si tornen a fallar, dobla la pausa: 64, 128, 256 i, com a màxim, 512 tokens.
4. Si l'encert arriba al mínim, la pausa següent torna a ser de 32 tokens.

Cada petició nova comença de zero. La pausa no canvia quin model decideix el text: només quan es fan propostes.

## Com es fa servir

```bash
llama-server -m model.gguf --model-draft esborrany.gguf --spec-type draft-dflash2 --spec-draft-n-max 3 \
  --spec-backoff-p-min 0.35
```

| On | Nom |
|---|---|
| Línia d'ordres | `--spec-backoff-p-min P` |
| Variable d'entorn | `LLAMA_ARG_SPEC_BACKOFF_P_MIN` |
| Fitxer de presets del router | `spec-backoff-p-min = P` |

`P` va de 0 a 1. Per defecte és 0: no fa mai cap pausa i es comporta com l'oficial. El valor adequat és l'encert a partir
del qual l'esborrany surt a compte, i depèn del maquinari, del model i de la mida de l'esborrany. Amb esborranys de 3
tokens, a l'equip de les mesures, és d'un 35 %.

## Mesures

Qwen4 35B-A3B heretic amb un esborrany DFlash2 de 3 tokens, en una Radeon 880M (Vulkan), temperatura 0,7, en tokens per
segon:

| Text | Sense esborrany | Amb esborrany, sense pausa | Amb esborrany i `P = 0.35` |
|---|---|---|---|
| Prosa en català (encert del 5–9 %) | 25,3 | 15,0 | 23,1 |
| Codi | 25,1 | — | 36,2 |

En prosa encara es perd una mica respecte a no fer servir esborrany, perquè cal continuar provant de tant en tant.

## On és el codi

| Fitxer | Contingut |
|---|---|
| `common/speculative-backoff.h` | La lògica de la pausa |
| `common/speculative.cpp` | La crida des de la descodificació especulativa |
| `common/arg.cpp`, `common/common.h` | L'opció i el seu valor per defecte |
| `tests/test-speculative-backoff.cpp` | Els tests |

Els tests de la lògica no necessiten cap model ni compilar la resta:

```bash
g++ -std=c++17 -I common tests/test-speculative-backoff.cpp -o /tmp/test-backoff && /tmp/test-backoff && echo correcte
```

## Branques

| Branca | Contingut |
|---|---|
| `master` | llama.cpp oficial, sense canvis propis |
| `spec-backoff` | Oficial del 17 de desembre de 2026 (`e1c548b`) més aquesta opció |
| `develop` | La versió en ús; ara, igual que `spec-backoff` |
| `spec-backoff-next` | La mateixa opció sobre l'oficial del 19 de desembre de 2026 |
