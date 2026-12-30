# Deye HMI — Interfață română v52 (GD32F427)

Interfață grafică nouă, în limba română cu diacritice, integrată în firmware-ul
original al displayului HMI Deye (GD32F427, 480×320), pe date reale ale
invertorului. Meniul **SETĂRI original rămâne nemodificat** și se accesează
din interfața nouă. Ecranul principal original este înlocuit; spațiul eliberat
(~18,4 KB cod + iconițe) găzduiește interfața nouă într-un singur fișier,
fără overlay din flash extern.

> ⚠️ Proiect experimental, testat pe banc prin JTAG și cu emulator ESP32.
> Scrierea online (prin bootloader) a bin-ului modificat **nu este dovedită**:
> mărimea identică și CRC-ul recalculat nu garantează acceptarea.
> Prima scriere se face pe un display de banc, cu backup original și cale
> de întoarcere prin JTAG. Nu scrie pe invertorul din producție fără test.

![Panou principal v52](docs/previzualizare_panou_etapa3_v52.png)
![Flux Energie v52](docs/previzualizare_flux_etapa3_v52.png)

*Previzualizări randate din glifele binarului final, cu valori exemplu.*

## Fișiere

| Fișier | Descriere |
|---|---|
| `firmware/MCU1-SG-Ver0000-C384-LoraNEW14-CK_5_PANOU-v16-etapa3-v52.bin` | Bin online v52, 475.136 octeți, se scrie de la `0x0800C000` |
| `firmware/DEYE_GD32F427_PANOU-v16-etapa3-v52_JTAG-full.hex` | Imagine full JTAG v52 (Intel HEX, 512 KB flash) |
| `firmware/DEYE_GD32F427_PANOU-v16-etapa3-v52_JTAG-full.bin` | Imagine full JTAG v52 (binar, de la `0x08000000`) |
| `original/MCU1-SG-Ver0000-C384-LoraNEW14-CK_5.bin` | Pachetul original Deye nemodificat (baza patch-ului, calea de întoarcere) |
| `source/etapa3_v52.c` | Codul sursă al interfeței noi (Panou/Grafice/Totaluri/Putere/Flux/detalii) |
| `source/build_panou_v16_etapa3_v52.py` | Builder: compilează, lipește în cave-urile originalului, verifică țintele din binarul final, recalculează trailerul lungime+CRC32 |
| `source/link.ld`, `source/link_pages_e3v52.ld`, `source/page_addrs_e3v52.h` | Linker scripts + adresele paginilor generate la build |
| `emulator/deye_emulator_esp32_v10.ino` | Emulator ESP32 al DSP-ului (Modbus RTU) pentru test pe banc fără invertor |
| `docs/previzualizare_*.png` | Previzualizări Panou / Flux randate din glifele binarului final |

### SHA-256

```
e261a0c2bad2e7d3c15f7163ed5ae824ee08a71dfa0553e79b5c809e101f99d4  firmware/MCU1-SG-Ver0000-C384-LoraNEW14-CK_5_PANOU-v16-etapa3-v52.bin
cc2a0bea7f40c5d826730f472d999dc7a8a15826f325202106b80a99669b2b3f  firmware/DEYE_GD32F427_PANOU-v16-etapa3-v52_JTAG-full.hex
135a6a76552a3e003e832a27aa9be61fa373a9c8513a7a9aa68d45f2ab435318  firmware/DEYE_GD32F427_PANOU-v16-etapa3-v52_JTAG-full.bin
7f2e82461e41c17e73f5c40b0c057013eba6ddf5f5f7249b10fb20c555771b60  original/MCU1-SG-Ver0000-C384-LoraNEW14-CK_5.bin
```

## Ce conține v52

### Panou principal
- Carduri Invertor / Solar PV / Rețea / Baterie pe date reale din RAM-ul
  originalului, cu diacritice (font clonat cu glife românești).
- Indicatoare cu arc din stânga, pe modul valorii, gradient verde→galben→roșu
  raportat la puterea nominală reală (display universal monofazat 3–15 kW,
  autoscalat la pornire).
- Stare ON / OFF / COMM., oră și dată, buton mare „Flux Energie”
  (aria touch pe tot butonul).

### Flux Energie
- Noduri Solar / Rețea / Invertor / Baterie / Consum cu săgeți animate în
  sensul real al puterii, viteză constantă independentă de putere, fază
  proprie care supraviețuiește trecerii prin Setări.
- Toate nodurile sunt atingibile și deschid paginile de detalii;
  Înapoi revine la pagina anterioară.
- **Generator**: iconiță jos-centru când portul e activ (Gen Force / Gen
  Signal), săgeți ascuțite Generator→Invertor doar când produce (>40 W),
  linie simplă în fault sau fără comunicare, touch activ exact când
  iconița e vizibilă.
- **Fault**: codul de eroare (ex. W03) în locul ON, producție zero,
  săgeți oprite, ca în comportamentul real.

### Pagini de detalii (în română, cu bare colorate proporționale)
- **Invertor, Solar PV, Rețea, Baterie, Consum** — valori reale, scalări
  verificate pe banc.
- **Generator** — ca la Rețea (Putere / Tensiune / Frecvență / Curent cu
  bare) plus **Semnal** și **Charge** On/Off.
- **Rețea** — rând **Charge / Semnal** (Grid Charge + Grid Signal).
- **Baterie** — buton **Li-BMS** sus-dreapta doar când bateria e setată
  Litiu adevărat (reg213=1 + reg200=1; nu apare pe Voltage, Procent sau
  No Battery); pagina Li-BMS arată Tensiune Medie, Curent Total,
  Temp. Medie, SOC Total și **Comunicare OK/LIPSA** (temperatura -100 °C
  înseamnă comunicare lipsă).

### Grafice / Totaluri / Putere
- Grafice pe 24 h cu axă bipolară adevărată (exportul sub zero),
  serii Consum / Rețea / Solar (verde) / **Generator (galben, istoric
  propriu eșantionat la 15 minute)**.
- Totaluri și Putere pe contoarele reale ale originalului.

### Registre mapate din loguri de banc (Modbus DSP↔HMI)
Protocolul DSP–HMI e Modbus RTU în clar, displayul master, funcția 3 la
adresa `0xAA`, răspuns `0xAB`, 9600 8N1, link izolat prin optocuplor pe
conectorul cu 4 pini.

| Registru | Semnificație |
|---|---|
| reg231 | Gen Charge |
| reg232 | Grid Charge |
| reg242 bit0 | Grid Signal |
| reg242 bit1 | Gen Signal |
| reg326 bit13 | Gen Force |
| reg213 + reg200 | Tip baterie: 1+1 = Litiu, 2 = No Battery |

## Emulator ESP32 (test pe banc)
`emulator/deye_emulator_esp32_v10.ino` — ESP32 DEVKIT V1, UART2
RX=GPIO16 / TX=GPIO17, 9600 8N1, 498 registre simulate (8 kW), setările
scrise de display se păstrează și se servesc înapoi la pornire.
Comenzi Serial: `f` fault on/off (realist: producție zero, W03),
`l` Litiu/Voltage, `m` comunicare BMS, `g` generator, `a/i/b/p/h`.
Alimentare display: 5 V pe pinul 4 al conectorului (AMS1117-3.3),
pinul 1 masă izolată, pinii 2/3 comunicare prin optocuplor.

## Build din sursă
Necesită `clang`, `ld.lld`, `readelf` (binutils) și Python 3 cu
`keystone-engine`, `capstone` și `Pillow`
(`pip install keystone-engine capstone Pillow`). Din rădăcina repo-ului:

```sh
python3 source/build_panou_v16_etapa3_v52.py
```

Builderul pornește de la bin-ul original din `original/`, compilează
`source/etapa3_v52.c` (Panou `-Os`, pagini `-Oz`), lipește codul în
cave-urile eliberate de ecranul principal original, regenerează adresele
paginilor în același build, verifică țintele reale ale branch-urilor în
binarul final și recalculează trailerul (lungime + CRC32, fără
semnătură). Ieșirile se scriu în `firmware/`, previzualizările în
`docs/`. Buildul e reproductibil: dintr-un checkout curat produce
exact hash-urile SHA-256 de mai sus. Singura piesă care nu vine din
bin-ul online original e prefixul de bootloader (primii 48 KB) al
imaginii full JTAG, luat din imaginea full deja inclusă în repo.

## Stare și limite cunoscute
- Confirmat pe banc (JTAG + emulator): navigare, detalii, Generator,
  Li-BMS, fault, Grafice.
- **Netestat încă**: scrierea online prin bootloader și proba completă pe
  invertor real (valori/semne/scalare pe alt nominal decât 8 kW).
- Rezerva de spațiu în cave e aproape plină; funcțiile noi cer măsurarea
  spațiului eliberat, nu doar a celui liber.
- Firmware-ul original și mărcile aparțin Deye; pachetul e pentru
  cercetare/reparație pe propriul echipament. Fără garanție.
