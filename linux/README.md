# Diku Edit su Linux

Questa directory contiene il port Linux di **Diku Edit**: una libreria portabile C++17 e una CLI per lavorare con aree MUD.

## Cosa supporta

| Formato | Estensioni | Stato |
|---------|------------|-------|
| Bastion/Magma unificato | `.are` | Lettura e scrittura |
| Diku nativo (split files) | `.zon`, `.wld`, `.mob`, `.obj`, `.shp`, `.spe` | Lettura e scrittura |
| Conversione | `.are` ↔ bundle Diku | Supportata |

L'interfaccia grafica MFC originale (`WinDE.exe`) resta solo su Windows. Su Linux si usa la CLI `dikuedit`.

## Build

```bash
cd linux
cmake -S . -B build
cmake --build build
ctest --test-dir build
```

## Uso CLI

```bash
# Informazioni su un'area
./build/dikuedit/dikuedit info ../Areas/base.are
./build/dikuedit/dikuedit info tests/sample_diku

# Caricare e salvare
./build/dikuedit/dikuedit load-are ../Areas/base.are
./build/dikuedit/dikuedit save-diku /tmp/zone30
./build/dikuedit/dikuedit save-are /tmp/output.are

# Conversione
./build/dikuedit/dikuedit convert are-to-diku ../Areas/base.are /tmp/zone
./build/dikuedit/dikuedit convert diku-to-are tests/sample_diku /tmp/from-diku.are
```

## Struttura

```
linux/
  diku-core/     Libreria portabile (modelli + I/O)
  dikuedit/      CLI
  tests/         Test automatici e zone di esempio
```

## Formato Diku nativo

Una zona classica Diku è un bundle di file con lo stesso prefisso numerico:

```
30.zon   metadati zona e reset
30.wld   stanze
30.mob   mob
30.obj   oggetti
30.shp   negozi (opzionale)
30.spe   speciali mob (opzionale)
```

La CLI accetta:
- un singolo file (es. `30.zon`) e carica automaticamente gli altri file con lo stesso prefisso
- una directory contenente i file della zona

## Prossimi passi

1. Interfaccia grafica Qt per replicare l'editor MFC su Linux
2. Supporto completo a quest, mobprogs e formati legacy aggiuntivi
3. Integrazione con il codice Windows esistente tramite `diku-core` come libreria statica

## Note di compatibilità

- I file `.are` Bastion/Magma con estensioni custom (trappole, campi extra mob/oggetto) sono supportati nel formato `.are`
- La conversione verso Diku nativo classico può perdere campi non presenti nei formati split originali
- I reset Bastion a 8 argomenti vengono normalizzati al formato Diku a 4-5 argomenti quando possibile
