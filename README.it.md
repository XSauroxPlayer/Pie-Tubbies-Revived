# Pie Tubbies Revived

*[English](README.md)*

[![Support me on Ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/xsauroxplayer)

**Pie Tubbies**, un piccolo gioco gratuito di Grey Olltwit (2000), su Windows 10 e 11: tira le torte in faccia ai pupazzi
che spuntano da dietro le colline. In una finestra grande o a schermo intero, senza installazione.

![Schermata iniziale e gioco](docs/screenshot.png)

## Giocare

1. Scarica `Pie-Tubbies-Revived.zip` dalle [release](../../releases) ed estrailo dove vuoi, ma non in `Programmi`
   (punteggi e impostazioni si salvano nella cartella).
2. Avvia `Pie Tubbies.exe` e premi **Play**.
3. Porta la mano su un pupazzo quando spunta e fai clic. Finisci tutte le torte (la pila a sinistra) prima che il tubo
   grigio a destra sparisca dietro la collina, e passi al livello successivo.

**Alt+Invio** è lo schermo intero. Il gioco è in inglese.

## Cosa sistema

Il gioco è il programma originale, senza modifiche. Carica dalla sua cartella la nostra `winmm.dll`, che:

- apre una finestra grande invece di quella originale di 520x340, minuscola sugli schermi di oggi; si può
  ridimensionare, massimizzare o mettere a schermo intero, sempre con le proporzioni giuste, e il mouse segue;
- tiene i punteggi nella cartella del gioco: l'originale li scriveva nella cartella di Windows, e li perdeva se il
  gioco veniva spostato;
- tiene nella cartella del gioco anche i file temporanei, e li toglie all'uscita;
- fa aprire al comando Help le istruzioni che stanno accanto al gioco, non in una cartella fissa del disco C:.

L'installatore originale non serve.

## Impostazioni

`PieTubbies.ini`, accanto al gioco:

| Chiave | Valori |
| --- | --- |
| `[Window] Enlarge` | `1` (predefinito), `0` = la piccola finestra originale |
| `[Window] Smooth` | `1` (predefinito) immagine sfumata, `0` pixel netti |
| `[Window] Zoom` | grandezza in percentuale (100 = 520x340), `0` (predefinito) = scelta in base allo schermo; si aggiorna quando ridimensioni la finestra |
| `[Debug] LogLevel` | `0` (predefinito), `1` o `2` = scrive `PieTubbies_log.txt` |

## Compilare

Visual Studio 2022 con gli strumenti C++, Python 3 e l'installatore originale in `original\tubbies.exe`:

```
build.bat                    :: wrapper\bin\winmm.dll
python tools\build.py        :: game\, estratto dall'installatore senza eseguirlo
tools\make_dist.ps1          :: dist\Pie-Tubbies-Revived.zip (7-Zip)
```

## Test

`tools/run_test.sh` fa girare il gioco su un desktop nascosto, muto e isolato (`tools/deskrun.c`), gli manda dei clic e
prende schermate. In `NOTES.md` ci sono il formato dell'installatore, il funzionamento del motore e le insidie.

## Licenza

Il codice di questo repository è sotto licenza MIT (vedi `LICENSE`).
Pie Tubbies e i suoi dati appartengono ai rispettivi titolari dei diritti.

## Supporto

Questo progetto è gratuito. Se ti è utile, puoi [offrirmi un caffè su Ko-fi](https://ko-fi.com/xsauroxplayer).
