### Descriere repo 

Interfață română cu diacritice pentru displayul HMI Deye GD32F427, integrată în firmware-ul original, pe date reale. Meniul SETĂRI original rămâne nemodificat.

## Topics (About → Topics)
`deye` `inverter` `gd32f427` `firmware` `hmi` `modbus` `esp32` `romana` `solar`

---

## Release

**Tag:** `v52`
**Titlu:** `v52 — Interfață română pentru HMI Deye (GD32F427)`

### Text release (copiază tot blocul de mai jos)

Interfață grafică nouă, în limba română cu diacritice, pentru displayul HMI Deye (GD32F427, 480×320), integrată în firmware-ul original și alimentată cu date reale ale invertorului. Meniul **SETĂRI original rămâne nemodificat** și se accesează din interfața nouă.

### Ce conține
- **Panou principal** — carduri Invertor / Solar PV / Rețea / Baterie, arcuri gradient verde→galben→roșu raportate la puterea nominală reală (display universal monofazat 3–15 kW), stare ON / OFF / COMM., oră și dată.
- **Flux Energie** — noduri Solar / Rețea / Invertor / Baterie / Consum cu săgeți animate în sensul real al puterii; toate nodurile deschid pagini de detalii, Înapoi revine la pagina anterioară.
- **Generator** — iconiță jos-centru când portul e activ (Gen Force / Gen Signal), săgeți Generator→Invertor doar când produce, pagină de detalii ca la Rețea plus Semnal și Charge.
- **Fault** — codul de eroare (ex. W03) în locul ON, producție zero, săgeți oprite.
- **Baterie / Li-BMS** — butonul Li-BMS apare doar pe Litiu adevărat; pagina arată Tensiune Medie, Curent Total, Temp. Medie, SOC Total și Comunicare OK/LIPSA (temperatura -100 °C = comunicare lipsă).
- **Grafice 24 h** — axă bipolară adevărată (exportul sub zero), Solar verde, Generator galben cu istoric propriu. Plus Totaluri și Putere pe contoarele reale.
- **Cod sursă + builder reproductibil** — din checkout curat, buildul produce exact hash-urile de mai jos.
- **Emulator ESP32** al DSP-ului (Modbus RTU) pentru test pe banc fără invertor.
- **Pachetul original Deye nemodificat**, ca bază și cale de întoarcere.

### ⚠️ Stare și limite
Proiect experimental, confirmat pe banc prin JTAG + emulator ESP32. **Scrierea online (prin bootloader) a bin-ului modificat nu este dovedită** — mărimea identică și CRC-ul recalculat nu garantează acceptarea. Prima scriere se face pe un display de banc, cu backup original și cale de întoarcere prin JTAG. Nu scrie pe invertorul din producție fără test. Proba completă pe invertor real urmează.

- Bin online: 475.136 octeți, se scrie de la `0x0800C000`
- Imagine full JTAG: de la `0x08000000`

### SHA-256
```
e261a0c2bad2e7d3c15f7163ed5ae824ee08a71dfa0553e79b5c809e101f99d4  firmware/MCU1-SG-Ver0000-C384-LoraNEW14-CK_5_PANOU-v16-etapa3-v52.bin
cc2a0bea7f40c5d826730f472d999dc7a8a15826f325202106b80a99669b2b3f  firmware/DEYE_GD32F427_PANOU-v16-etapa3-v52_JTAG-full.hex
135a6a76552a3e003e832a27aa9be61fa373a9c8513a7a9aa68d45f2ab435318  firmware/DEYE_GD32F427_PANOU-v16-etapa3-v52_JTAG-full.bin
7f2e82461e41c17e73f5c40b0c057013eba6ddf5f5f7249b10fb20c555771b60  original/MCU1-SG-Ver0000-C384-LoraNEW14-CK_5.bin
```

Firmware-ul original și mărcile aparțin Deye; proiectul e pentru cercetare/reparație pe propriul echipament. Fără garanție.
