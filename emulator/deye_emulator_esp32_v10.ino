/*
 * Emulator ESP32 (slave Modbus RTU) pentru displayul HMI Deye GD32F427.
 *
 * Displayul este MASTER: trimite cereri functia 3 la adresa 0xAA,
 * 7 blocuri de registre 0..497. Emulatorul raspunde cu adresa 0xAB
 * (comutabil 0xA2) si valori simulate coerente pentru un invertor
 * monofazat de 8 kW. Scrierile de setari (functiile 0x06 / 0x10)
 * sunt confirmate si memorate in tabela de registre (doar RAM).
 *
 * Harta registrelor este dedusa din parserul firmware-ului original
 * C384; vezi FEZABILITATE-emulator-esp32-registre.txt.
 *
 * ATENTIE: valori SIMULATE, doar pentru banc, pe displayul separat.
 * Nu lega emulatorul in paralel cu DSP-ul real pe acelasi link.
 *
 * Comenzi pe Serial USB (115200):
 *   a = comuta adresa de raspuns 0xAB <-> 0xA2
 *   i = comuta inversarea logica TX/RX (optocuplor)
 *   b = comuta baudrate 9600 <-> 115200
 *   p = pauza / reluare animatie valori
 *   h = ajutor
 */

#include <Arduino.h>
#include "driver/uart.h"

// ---------------- Configurare ----------------
static const int PIN_RX = 16;   // GPIO16 <- pinul 2/3 al mufei (prin rezistenta serie)
static const int PIN_TX = 17;   // GPIO17 -> pinul 3/2 al mufei (prin rezistenta serie)
static const uint8_t ADDR_REQUEST = 0xAA;  // adresa la care cere displayul

static uint8_t  respAddr   = 0xAB;   // adresa de raspuns (0xAB sau 0xA2)
static uint32_t baudRate   = 9600;   // 9600 implicit; 115200 pentru un tip de aparat
static bool     invertLogic = false; // true daca optocuplorul inverseaza semnalele
static bool     animate     = true;
static bool     faultMode   = false;

// ---------------- Tabela de registre ----------------
static const int REG_COUNT = 498;    // registre 0..497
static uint16_t regs[REG_COUNT];

static void setReg(int r, uint16_t v) { if (r >= 0 && r < REG_COUNT) regs[r] = v; }
static void setRegS(int r, int16_t v) { setReg(r, (uint16_t)v); }
static void setReg32(int r, uint32_t v) {  // registru jos + registru sus
  setReg(r, (uint16_t)(v & 0xFFFF));
  setReg(r + 1, (uint16_t)(v >> 16));
}

static void initRegisters() {
  for (int i = 0; i < REG_COUNT; i++) regs[i] = 0;

  // --- Bloc 0: tip / nominal ---
  setReg32(16, 80000);        // putere nominala: 80000 x 0,1 W = 8 kW
  setReg(18, 0x0200);         // numar MPPT in octetul superior: 2
  // reg11 tip/model = 0 (sigur la primul test), reg12 = 0, reg15 = 0
  // reg54 scala putere = 0 (NU 10: ar inmulti reteaua/consumul cu 10)
  // reg58 = 0 (calea speciala oprita)

  // --- Energii (0,1 kWh) ---
  setRegS(60, -25);           // retea net azi: -2,5 kWh (export net)
  setReg(70, 80);             // baterie incarcata azi 8,0 kWh
  setReg(71, 60);             // baterie descarcata azi 6,0 kWh
  setReg32(72, 12340);        // baterie incarcata total 1234,0 kWh
  setReg32(74, 11020);        // baterie descarcata total 1102,0 kWh
  setReg(76, 35);             // import azi 3,5 kWh
  setReg(77, 60);             // export azi 6,0 kWh
  setReg32(78, 23450);        // import total 2345,0 kWh (reg79 = frecventa, vezi mai jos)
  setReg(79, 5000);           // frecventa retea 50,00 Hz (intercalat in totalul import)
  setReg32(81, 34560);        // export total 3456,0 kWh
  setReg(84, 200);            // consum azi 20,0 kWh
  setReg32(85, 45678);        // consum total 4567,8 kWh
  setReg32(96, 56789);        // productie total 5678,9 kWh
  setReg(108, 350);           // productie azi 35,0 kWh

  // --- Temperaturi invertor: (val - 1000) / 10 = grade C ---
  setReg(90, 1250);           // DC 25,0 C
  setReg(91, 1300);           // AC 30,0 C
  // reg93 alarme (Grid Phase Wrong) = 0; reg101..106 alarme = 0
  // reg59 stare meter = 0

  // --- PV tensiune / curent (0,1 V / 0,1 A) ---
  setReg(109, 3600); setReg(110, 85);    // PV1 360,0 V / 8,5 A
  setReg(111, 3400); setReg(112, 80);    // PV2 340,0 V / 8,0 A
  setReg(113, 0);    setReg(114, 0);     // PV3 absent

  // --- Tensiuni (0,1 V) ---
  setReg(150, 2300);          // retea L1
  setReg(151, 2300);          // retea L2
  setReg(152, 2300);          // retea
  setReg(156, 2300);          // iesire invertor
  setReg(157, 2300);          // consum
  setReg(158, 2300);          // consum (alternativ)

  // --- Baterie ---
  setRegS(182, 250);          // temperatura baterie 25,0 C (0,1 C, fara BMS)
  setReg(183, 5250);          // tensiune baterie 52,50 V (0,01 V)
  setReg(184, 75);            // SOC 75 %
  setReg(193, 5000);          // frecventa iesire 50,00 Hz
  setReg(195, 0x0010);        // stare: nibble superior != 0 => ON (de confirmat pe banc)

  // --- Setari de baza ---
  setReg(200, 0);             // BMS prezent: nu
  setReg(204, 200);           // capacitate baterie 200 Ah
  setReg(210, 100);           // curent max incarcare 100 A
  setReg(211, 100);           // curent max descarcare 100 A
  setReg(213, 1);             // tip baterie 1 = afiseaza SOC
  setReg(217, 20);            // SOC oprire 20 %
  setReg(243, 0);             // prioritate: 0 = baterie intai
  setReg(244, 0);             // mod lucru: 0 = vanzare (grid din reg169)
  setReg(245, 8000);          // putere max vanzare 8000 W
  setReg(247, 1);             // export solar pornit
  // Generator presetat ca in DSP: displayul citeste setarile
  // la pornire din emulator (reg242=2, reg326=8192, reg231=1)
  setReg(242, 2); setReg(326, 8192); setReg(231, 1);
  setReg(189, 2500); setReg(153, 2300); setReg(154, 2300);
  setReg(155, 2300); setReg(161, 1087); setReg(166, 2500);
  setReg(168, 2500); setReg(173, 2500); setReg(174, 2500);
  setReg(194, 1);
}

// Valori live animate, echilibrate: PV + Retea(import+) + Baterie(descarcare+) = Consum
static float socFloat = 75.0f;

static void updateLiveValues() {
  if (faultMode) {
    // Fault realist: productie/consum/retea/baterie putere = 0,
    // raman SOC + tensiune baterie, tensiune retea + frecventa.
    setReg(186,0); setReg(187,0); setReg(188,0); setReg(189,0);
    setReg(110,0); setReg(112,0);
    setRegS(169,0); setRegS(170,0); setRegS(172,0); setRegS(167,0);
    setRegS(160,0);
    setRegS(175,0); setRegS(177,0); setRegS(178,0);
    setRegS(190,0); setRegS(191,0);
    setReg(153,0); setReg(154,0); setReg(155,0); setReg(161,0);
    setReg(166,0); setReg(168,0); setReg(173,0); setReg(174,0);
    setReg(195,0);              // stare OFF in fault
    return;
  }
  setReg(195,0x0010);           // ON normal
  float t = millis() / 1000.0f;
  int pvTotal = (int)(5000 + 1500 * sinf(t * 0.05f));        // 3500..6500 W, lent
  int load    = (int)(2500 + 700 * sinf(t * 0.11f + 1.0f));  // 1800..3200 W
  int batt    = (int)(800 * sinf(t * 0.07f + 3.0f));         // -800 (incarcare) .. +800
  int grid    = load - pvTotal - batt;                       // + import / - export

  int pv1 = pvTotal * 52 / 100;
  int pv2 = pvTotal - pv1;
  setReg(186, (uint16_t)pv1);          // PV1 W
  setReg(187, (uint16_t)pv2);          // PV2 W
  setReg(188, 0);                      // PV3 W
  if (!regs[242]) setReg(189, 0);      // GridTie/Gen W
  // Curenti PV coerenti cu puterea (0,1 A): I = P / V
  setReg(110, (uint16_t)(pv1 * 10 / 360));
  setReg(112, (uint16_t)(pv2 * 10 / 340));

  setRegS(169, (int16_t)grid);         // retea W (+import / -export)
  setRegS(170, (int16_t)grid);         // CT1
  setRegS(171, 0);                     // CT2
  setRegS(172, (int16_t)grid);         // retea alternativ (CT)
  setRegS(167, (int16_t)grid);         // LD1
  setRegS(160, (int16_t)(grid * 100 / 230));  // curent retea 0,01 A

  setRegS(175, (int16_t)load);         // iesire invertor W
  setRegS(176, 0);                     // consum L2
  setRegS(177, (int16_t)load);         // consum L1
  setRegS(178, (int16_t)load);         // consum W

  setRegS(190, (int16_t)batt);         // baterie W (+descarcare / -incarcare)
  setRegS(191, (int16_t)(batt * 100 / 52));   // curent baterie 0,01 A

  // SOC se misca incet in sensul bateriei, intre 20 si 95 %
  socFloat += (batt < 0 ? 0.002f : -0.002f);
  if (socFloat > 95) socFloat = 95;
  if (socFloat < 20) socFloat = 20;
  setReg(184, (uint16_t)socFloat);
  setReg(183, (uint16_t)(4800 + socFloat * 8));  // 48,0..55,6 V dupa SOC
}

// ---------------- Modbus RTU ----------------
static uint16_t modbusCrc(const uint8_t *buf, int len) {
  uint16_t crc = 0xFFFF;
  for (int i = 0; i < len; i++) {
    crc ^= buf[i];
    for (int b = 0; b < 8; b++)
      crc = (crc & 1) ? (crc >> 1) ^ 0xA001 : crc >> 1;
  }
  return crc;
}

static void sendFrame(const uint8_t *buf, int len) {
  uint16_t crc = modbusCrc(buf, len);
  Serial2.write(buf, len);
  Serial2.write((uint8_t)(crc & 0xFF));        // CRC octet jos primul
  Serial2.write((uint8_t)(crc >> 8));
  Serial2.flush();
}

static void sendException(uint8_t func, uint8_t code) {
  uint8_t resp[3] = { respAddr, (uint8_t)(func | 0x80), code };
  sendFrame(resp, 3);
}

static uint32_t reqCount = 0, respCount = 0, writeCount = 0;

static void handleFrame(const uint8_t *f, int len) {
  if (len < 4) return;
  uint16_t crcRx = f[len - 2] | ((uint16_t)f[len - 1] << 8);
  if (modbusCrc(f, len - 2) != crcRx) {
    Serial.println("[!] cadru cu CRC gresit, ignorat");
    return;
  }
  uint8_t addr = f[0], func = f[1];
  if (addr != ADDR_REQUEST) {
    Serial.printf("[?] cerere la adresa 0x%02X (astept 0xAA), ignorata\n", addr);
    return;
  }
  reqCount++;

  if (func == 0x03 && len == 8) {                       // citire registre
    int start = (f[2] << 8) | f[3];
    int count = (f[4] << 8) | f[5];
    if (count < 1 || count > 127 || start + count > REG_COUNT) {
      sendException(func, 0x02);
      return;
    }
    static uint8_t resp[3 + 2 * 127];
    resp[0] = respAddr;
    resp[1] = 0x03;
    resp[2] = (uint8_t)(2 * count);
    for (int i = 0; i < count; i++) {
      resp[3 + 2 * i]     = (uint8_t)(regs[start + i] >> 8);   // big-endian
      resp[3 + 2 * i + 1] = (uint8_t)(regs[start + i] & 0xFF);
    }
    delay(5);                                           // pauza RTU inainte de raspuns
    sendFrame(resp, 3 + 2 * count);
    respCount++;
    if (respCount <= 14 || respCount % 100 == 0)
      Serial.printf("F3 citire reg %d..%d -> raspuns 0x%02X (#%lu)\n",
                    start, start + count - 1, respAddr, (unsigned long)respCount);
  }
  else if (func == 0x06 && len == 8) {                  // scriere registru unic
    int reg = (f[2] << 8) | f[3];
    uint16_t val = (f[4] << 8) | f[5];
    if (reg >= REG_COUNT) { sendException(func, 0x02); return; }
    regs[reg] = val;
    uint8_t resp[6] = { 0xAA, 0x06, f[2], f[3], f[4], f[5] };
    delay(5);
    sendFrame(resp, 6);                                 // ecou standard
    writeCount++;
    Serial.printf("F6 scriere reg %d = %u (memorat)\n", reg, val);
  }
  else if (func == 0x10 && len >= 9) {                  // scriere registre multiple
    int start = (f[2] << 8) | f[3];
    int count = (f[4] << 8) | f[5];
    int byteCount = f[6];
    if (count < 1 || start + count > REG_COUNT || byteCount != 2 * count ||
        len != 9 + byteCount) {
      sendException(func, 0x02);
      return;
    }
    for (int i = 0; i < count; i++)
      regs[start + i] = (f[7 + 2 * i] << 8) | f[7 + 2 * i + 1];
    uint8_t resp[6] = { 0xAA, 0x10, f[2], f[3], f[4], f[5] };
    delay(5);
    sendFrame(resp, 6);                                 // confirmare standard
    writeCount++;
    Serial.printf("F16 scriere reg %d..%d =", start, start + count - 1);
    for (int i = 0; i < count; i++) Serial.printf(" %u", regs[start + i]);
    Serial.println();
  }
  else {
    Serial.printf("[?] functie necunoscuta 0x%02X, lungime %d\n", func, len);
    sendException(func, 0x01);
  }
}

// ---------------- UART / setup ----------------
static void startUart() {
  Serial2.end();
  Serial2.begin(baudRate, SERIAL_8N1, PIN_RX, PIN_TX);
  if (invertLogic)
    uart_set_line_inverse(UART_NUM_2,
                          (uart_signal_inv_t)(UART_SIGNAL_TXD_INV | UART_SIGNAL_RXD_INV));
  else
    uart_set_line_inverse(UART_NUM_2, UART_SIGNAL_INV_DISABLE);
}

static void printHelp() {
  Serial.println("Comenzi: a=adresa AB/A2, i=inversare logica, b=baud 9600/115200, p=pauza animatie, f=fault on/off, h=ajutor");
  Serial.printf("Stare: raspuns 0x%02X, baud %lu, inversat %s, animatie %s\n",
                respAddr, (unsigned long)baudRate,
                invertLogic ? "DA" : "nu", animate ? "pornita" : "pauza");
}

void setup() {
  Serial.begin(115200);
  delay(300);
  initRegisters();
  updateLiveValues();
  startUart();
  Serial.println();
  Serial.println("=== Emulator Deye HMI v9 (generator presetat la pornire) ===");
  Serial.printf("UART2 RX=GPIO%d TX=GPIO%d, cereri la 0xAA\n", PIN_RX, PIN_TX);
  printHelp();
  Serial.println("Astept cereri de la display...");
}

static uint8_t rxBuf[300];
static int rxLen = 0;
static uint32_t lastRxMs = 0;
static uint32_t lastAnimMs = 0;
static uint32_t lastStatsMs = 0;

void loop() {
  // Citire cadre RTU: sfarsit de cadru = pauza > 4 ms fara octeti
  while (Serial2.available()) {
    int c = Serial2.read();
    if (c < 0) break;
    if (rxLen < (int)sizeof(rxBuf)) rxBuf[rxLen++] = (uint8_t)c;
    lastRxMs = millis();
  }
  if (rxLen > 0 && millis() - lastRxMs >= 4) {
    handleFrame(rxBuf, rxLen);
    rxLen = 0;
  }

  // Animatie valori live, o data pe secunda
  if (animate && millis() - lastAnimMs >= 1000) {
    lastAnimMs = millis();
    updateLiveValues();
  }

  // Statistici la 30 s, ca sa vezi daca displayul cere
  if (millis() - lastStatsMs >= 30000) {
    lastStatsMs = millis();
    Serial.printf("[stat] cereri %lu, raspunsuri %lu, scrieri %lu\n",
                  (unsigned long)reqCount, (unsigned long)respCount,
                  (unsigned long)writeCount);
    if (reqCount == 0)
      Serial.println("[stat] NICI O cerere primita: verifica legarea TX/RX, 5V pe pin4, masa comuna.");
  }

  // Comenzi de pe Serial USB
  while (Serial.available()) {
    char c = (char)Serial.read();
    if (c == 'a' || c == 'A') {
      respAddr = (respAddr == 0xAB) ? 0xA2 : 0xAB;
      Serial.printf("Adresa de raspuns: 0x%02X\n", respAddr);
    } else if (c == 'i' || c == 'I') {
      invertLogic = !invertLogic;
      startUart();
      Serial.printf("Inversare logica TX/RX: %s\n", invertLogic ? "DA" : "nu");
    } else if (c == 'b' || c == 'B') {
      baudRate = (baudRate == 9600) ? 115200 : 9600;
      startUart();
      Serial.printf("Baudrate: %lu\n", (unsigned long)baudRate);
    } else if (c == 'p' || c == 'P') {
      animate = !animate;
      Serial.printf("Animatie: %s\n", animate ? "pornita" : "pauza");
    } else if (c == 'f' || c == 'F') {
      faultMode = !faultMode;
      bool fault = faultMode;
      // reg93 bit1 = Grid Phase Wrong; reg101 bit0 = camp alarma
      regs[93]  = fault ? 0x0002 : 0x0000;
      regs[101] = fault ? 0x0001 : 0x0000;
      updateLiveValues();
      Serial.printf("Fault: %s (reg93=0x%04X reg101=0x%04X)\n",
                    fault ? "PORNIT" : "oprit", regs[93], regs[101]);
    } else if (c == 'l' || c == 'L') {
      regs[213] = (regs[213]==1) ? 0 : 1;
      Serial.printf("Mod baterie: %s (reg213=%u)\n",
                    regs[213]==1 ? "Litiu" : "Voltage", regs[213]);
    } else if (c == 'm' || c == 'M') {
      regs[200] = regs[200] ? 0 : 1;
      Serial.printf("Comunicare BMS: %s (reg200=%u)\n",
                    regs[200] ? "OK" : "LIPSA", regs[200]);
    } else if (c == 'g' || c == 'G') {
      static bool gen = false;
      gen = !gen;
      regs[242] = gen ? 2 : 0;
      regs[326] = gen ? 8192 : 0;
      regs[231] = gen ? 1 : 0;
      regs[189] = gen ? 2500 : 0;
      // candidat DSP: tensiune/curent/putere generator + semnal
      regs[153] = gen ? 2300 : 0;
      regs[154] = gen ? 2300 : 0;
      regs[155] = gen ? 2300 : 0;
      regs[161] = gen ? 1087 : 0;
      regs[166] = gen ? 2500 : 0;
      regs[168] = gen ? 2500 : 0;
      regs[173] = gen ? 2500 : 0;
      regs[174] = gen ? 2500 : 0;
      regs[194] = gen ? 1 : 0;
      Serial.printf("Generator: %s (reg242=%u reg326=%u putere=%uW)\n",
                    gen ? "ACTIV" : "oprit", regs[242], regs[326], regs[189]);
    } else if (c == 'h' || c == 'H') {
      printHelp();
    }
  }
}
