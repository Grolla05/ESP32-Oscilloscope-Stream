/*
 * ESP32 Oscilloscope Stream — osciloscópio de 1 canal com streaming via WebSocket
 * Autor: Felipe Grolla
 *
 *   GPIO34 (ADC1_CH6) <- saída do front-end analógico (divisor + offset 1,65 V + clamp)
 *   GPIO35 (ADC1_CH7) <- cursor do potenciômetro 10k (time/div)
 *   GPIO26            -> sinal de teste PWM (1 kHz, 50 %) — ligue na entrada para testar
 *   GPIO4             <- botão RUN/STOP (outro lado no GND, INPUT_PULLUP)
 *   GPIO21 / GPIO22   -> SDA / SCL da OLED SSD1306 (0x3C)
 *
 * Arquitetura (dual-core):
 *   Core 1: tarefaAmostragem — ADC contínuo por DMA (adc_continuous do ESP-IDF 5),
 *           decimação, trigger por software e captura com pré-trigger. Cada quadro
 *           pronto vai para um double buffer (PingPong).
 *   Core 0: tarefaRede — Wi-Fi, servidor HTTP (porta 80, página embutida) e
 *           WebSocket (porta 81) com frames binários de uint16_t (ver frame.h).
 *   loop(): (Core 1, prioridade baixa) potenciômetro, botão e OLED.
 *
 * Toda a lógica (trigger, captura, base de tempo, conversões, medições, frame,
 * comandos) está em .h/.cpp sem Arduino.h e é testada no PC (pasta tests/).
 * Credenciais: copie secrets_example.h para secrets.h e preencha.
 */

#include <WiFi.h>
#include <WebServer.h>
#include <WebSocketsServer.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <esp_adc/adc_continuous.h>
#include <esp_adc/adc_cali.h>
#include <esp_adc/adc_cali_scheme.h>

#include "secrets.h"
#include "debounce.h"
#include "trigger.h"
#include "captura.h"
#include "timebase.h"
#include "conversao.h"
#include "medicao.h"
#include "frame.h"
#include "comando.h"
#include "pingpong.h"
#include "oled_traco.h"
#include "formata.h"
#include "pagina_web.h"

// ---------------- Pinos e parâmetros ----------------
const uint8_t PIN_SDA    = 21;
const uint8_t PIN_SCL    = 22;
const uint8_t PIN_BOTAO  = 4;
const uint8_t PIN_TESTE  = 26;  // PWM de teste
// GPIO34 = ADC1 canal 6 (sinal), GPIO35 = ADC1 canal 7 (pot). Só ADC1 funciona com Wi-Fi.
const adc_channel_t CANAL_SINAL = ADC_CHANNEL_6;
const adc_channel_t CANAL_POT   = ADC_CHANNEL_7;

// O padrão do ADC alterna sinal e pot, então o sinal recebe metade da taxa total.
const uint32_t ADC_FREQ_TOTAL_HZ = 200000;
const uint32_t FS_NOMINAL_HZ     = ADC_FREQ_TOTAL_HZ / 2;   // 100 kSPS no sinal
const uint32_t ADC_FRAME_BYTES   = 1024;                    // 512 conversões por leitura do DMA
const uint16_t PONTOS_POR_DIV    = 50;
const uint16_t HISTERESE_POT     = 60;

// Front-end (Esquemático/oscilloscope_stream.asc): R1 33k em série, R2/R3 22k para 3V3/GND.
const float R_SERIE = 33000.0f, R_TOPO = 22000.0f, R_BASE = 22000.0f, VCC_MV = 3300.0f;

#define OLED_LARGURA   128
#define OLED_ALTURA     64
#define OLED_ENDERECO 0x3C
#define WIFI_RETRY_MS 10000UL
#define ENVIO_MS         40UL   // ~25 quadros/s no WebSocket
#define OLED_MS         100UL

// ---------------- Estado compartilhado entre os núcleos ----------------
struct ConfigScope {
  uint8_t       tdivIdx = 4;  // 1 ms/div
  ConfigTrigger trig;
  ModoTrigger   modo = ModoTrigger::Auto;
};

struct Quadro {
  uint16_t      a[CAPTURA_MAX];
  uint16_t      n;
  uint16_t      idxTrig;
  bool          disparou;
  uint32_t      dtNs;
  uint8_t       tdivIdx;
  ConfigTrigger trig;
  ModoTrigger   modo;
};

struct InfoOled {
  uint8_t  sup[OLED_LARGURA];
  uint8_t  inf[OLED_LARGURA];
  bool     valido = false;
  bool     disparou = false;
  bool     freqValida = false;
  uint32_t freqMilliHz = 0;
  int32_t  vppMv = 0;
};

portMUX_TYPE muxCfg  = portMUX_INITIALIZER_UNLOCKED;
portMUX_TYPE muxPP   = portMUX_INITIALIZER_UNLOCKED;
portMUX_TYPE muxOled = portMUX_INITIALIZER_UNLOCKED;

ConfigScope       cfgPedida;           // escrita por rede/loop, lida pela amostragem
volatile bool     cfgNova  = true;
volatile bool     rodando  = true;
volatile uint16_t potRaw   = 0;
volatile uint32_t fsMedido = FS_NOMINAL_HZ;
volatile uint32_t freqGerador = 1000;

Quadro   quadros[2];
PingPong pingpong;
InfoOled infoOled;
EscalaEntrada escala;

adc_continuous_handle_t adcHandle = nullptr;
Captura captura;  // ~2 KB: global para não estourar a pilha da task

Adafruit_SSD1306 display(OLED_LARGURA, OLED_ALTURA, &Wire, -1);
Debounce botao(40, true);
WebServer servidor(80);
WebSocketsServer ws(81);

// ---------------- ADC contínuo (DMA) ----------------
CalAdc lerCalibracao() {
  CalAdc cal;  // padrão ideal se não houver calibração
#if ADC_CALI_SCHEME_LINE_FITTING_SUPPORTED
  adc_cali_handle_t h = nullptr;
  adc_cali_line_fitting_config_t c = {};
  c.unit_id  = ADC_UNIT_1;
  c.atten    = ADC_ATTEN_DB_12;
  c.bitwidth = ADC_BITWIDTH_12;
#if CONFIG_IDF_TARGET_ESP32
  c.default_vref = 1100;
#endif
  if (adc_cali_create_scheme_line_fitting(&c, &h) == ESP_OK) {
    int mv1 = 0, mv2 = 0;
    adc_cali_raw_to_voltage(h, 500, &mv1);
    adc_cali_raw_to_voltage(h, 3500, &mv2);
    cal = calDeDoisPontos(500, mv1, 3500, mv2);
    adc_cali_delete_scheme_line_fitting(h);
  }
#endif
  return cal;
}

bool iniciarAdc() {
  adc_continuous_handle_cfg_t hcfg = {};
  hcfg.max_store_buf_size = ADC_FRAME_BYTES * 4;
  hcfg.conv_frame_size    = ADC_FRAME_BYTES;
  if (adc_continuous_new_handle(&hcfg, &adcHandle) != ESP_OK) return false;

  adc_digi_pattern_config_t padrao[2] = {};
  padrao[0].atten = ADC_ATTEN_DB_12; padrao[0].channel = CANAL_SINAL;
  padrao[0].unit  = ADC_UNIT_1;      padrao[0].bit_width = ADC_BITWIDTH_12;
  padrao[1] = padrao[0];
  padrao[1].channel = CANAL_POT;

  adc_continuous_config_t cfg = {};
  cfg.pattern_num    = 2;
  cfg.adc_pattern    = padrao;
  cfg.sample_freq_hz = ADC_FREQ_TOTAL_HZ;
  cfg.conv_mode      = ADC_CONV_SINGLE_UNIT_1;
  cfg.format         = ADC_DIGI_OUTPUT_FORMAT_TYPE1;
  if (adc_continuous_config(adcHandle, &cfg) != ESP_OK) return false;
  return adc_continuous_start(adcHandle) == ESP_OK;
}

// ---------------- Core 1: amostragem ----------------
void pedirConfig(const ConfigScope& c) {
  portENTER_CRITICAL(&muxCfg);
  cfgPedida = c;
  cfgNova = true;
  portEXIT_CRITICAL(&muxCfg);
}

ConfigScope configAtual() {
  portENTER_CRITICAL(&muxCfg);
  ConfigScope c = cfgPedida;
  portEXIT_CRITICAL(&muxCfg);
  return c;
}

void publicarQuadro(const PlanoTimebase& plano, const ConfigScope& cfg) {
  portENTER_CRITICAL(&muxPP);
  const int i = pingpong.pegaEscrita();
  portEXIT_CRITICAL(&muxPP);
  if (i < 0) return;
  Quadro& q = quadros[i];
  captura.copiaPara(q.a);
  q.n        = captura.total();
  q.idxTrig  = captura.indiceTrigger();
  q.disparou = captura.disparou();
  q.dtNs     = plano.dtNs;
  q.tdivIdx  = cfg.tdivIdx;
  q.trig     = cfg.trig;
  q.modo     = cfg.modo;
  portENTER_CRITICAL(&muxPP);
  pingpong.publica(i);
  portEXIT_CRITICAL(&muxPP);
}

void tarefaAmostragem(void*) {
  static uint8_t  dma[ADC_FRAME_BYTES];
  static uint16_t sinal[ADC_FRAME_BYTES / 2];
  Decimador     dec;
  PlanoTimebase plano{};
  ConfigScope   cfg;
  uint32_t contagem = 0, t0 = micros();

  for (;;) {
    if (cfgNova) {
      portENTER_CRITICAL(&muxCfg);
      cfg = cfgPedida;
      cfgNova = false;
      portEXIT_CRITICAL(&muxCfg);
      plano = planejaTimebase(TB_TDIV_US[cfg.tdivIdx], FS_NOMINAL_HZ, PONTOS_POR_DIV, DIVISOES_H, CAPTURA_MAX);
      dec.configura(plano.decimacao);
      ConfigCaptura cc;
      cc.total      = plano.totalPontos;
      cc.preTrigger = plano.totalPontos / 5;  // 2 divisões antes da borda
      cc.modo       = cfg.modo;
      // Auto: espera ~2 telas ou 50 ms (o que for maior) antes de forçar um quadro.
      const uint32_t t50ms = 50000000UL / (plano.dtNs ? plano.dtNs : 1);
      cc.autoTimeout = max<uint32_t>(2u * plano.totalPontos, t50ms);
      captura.configura(cc, cfg.trig);
    }

    uint32_t lidos = 0;
    if (adc_continuous_read(adcHandle, dma, sizeof dma, &lidos, 100) != ESP_OK) continue;
    uint16_t pot = potRaw;
    const size_t n = demuxTipo1(dma, lidos, CANAL_SINAL, sinal, sizeof sinal / 2, CANAL_POT, &pot);
    potRaw = pot;

    contagem += n;
    const uint32_t agora = micros();
    if (agora - t0 >= 1000000UL) {
      fsMedido = (uint32_t)((uint64_t)contagem * 1000000ULL / (agora - t0));
      contagem = 0;
      t0 = agora;
    }
    if (!rodando) continue;

    for (size_t k = 0; k < n; k++) {
      uint16_t s;
      if (!dec.alimenta(sinal[k], s)) continue;
      if (!captura.alimenta(s)) continue;
      publicarQuadro(plano, cfg);
      if (cfg.modo == ModoTrigger::Unico) { rodando = false; break; }
      captura.inicia();
    }
  }
}

// ---------------- Core 0: rede ----------------
uint32_t ultimaTentativaWiFi = 0;
uint32_t ultimoEnvio = 0;
uint32_t seqQuadro = 0;
bool     modoAP = false;

void garantirWiFi() {
  if (modoAP || WiFi.status() == WL_CONNECTED) return;
  if (ultimaTentativaWiFi != 0 && millis() - ultimaTentativaWiFi < WIFI_RETRY_MS) return;
  ultimaTentativaWiFi = millis();
  WiFi.disconnect();
  WiFi.begin(WIFI_SSID, WIFI_SENHA);
}

void ajustarGerador(uint32_t hz) {
  freqGerador = hz;
  if (hz == 0) {
    ledcWrite(PIN_TESTE, 0);
    return;
  }
  ledcChangeFrequency(PIN_TESTE, hz, 8);
  ledcWrite(PIN_TESTE, 128);  // 50 %
}

void enviarEstado(int cliente) {
  const ConfigScope c = configAtual();
  char json[200];
  snprintf(json, sizeof json,
           "{\"tdiv\":%u,\"nivel\":%u,\"hist\":%u,\"borda\":%u,\"modo\":%u,\"run\":%u,\"ger\":%lu,\"fs\":%lu}",
           c.tdivIdx, c.trig.nivel, c.trig.histerese, (unsigned)c.trig.borda, (unsigned)c.modo,
           rodando ? 1u : 0u, (unsigned long)freqGerador, (unsigned long)fsMedido);
  if (cliente < 0) ws.broadcastTXT(json);
  else ws.sendTXT((uint8_t)cliente, json);
}

void aplicarComando(const Comando& cmd) {
  ConfigScope c = configAtual();
  switch (cmd.tipo) {
    case TipoComando::Timebase:  c.tdivIdx = (uint8_t)cmd.valor; break;
    case TipoComando::Nivel:     c.trig.nivel = (uint16_t)cmd.valor; break;
    case TipoComando::Histerese: c.trig.histerese = (uint16_t)cmd.valor; break;
    case TipoComando::Borda:     c.trig.borda = cmd.valor ? Borda::Descida : Borda::Subida; break;
    case TipoComando::Modo:      c.modo = (ModoTrigger)cmd.valor; break;
    case TipoComando::Rodar:     rodando = cmd.valor != 0; break;  // reconfigura = recomeça a captura
    case TipoComando::Gerador:   ajustarGerador((uint32_t)cmd.valor); return;
    default: return;
  }
  pedirConfig(c);
}

void eventoWs(uint8_t num, WStype_t tipo, uint8_t* payload, size_t len) {
  if (tipo == WStype_CONNECTED) {
    enviarEstado(num);
  } else if (tipo == WStype_TEXT) {
    const Comando cmd = parseComando((const char*)payload, len);
    if (cmd.tipo == TipoComando::Invalido) return;
    aplicarComando(cmd);
    enviarEstado(-1);
  }
}

void processarQuadro() {
  if (millis() - ultimoEnvio < ENVIO_MS) return;
  portENTER_CRITICAL(&muxPP);
  const int i = pingpong.pegaLeitura();
  portEXIT_CRITICAL(&muxPP);
  if (i < 0) return;
  ultimoEnvio = millis();
  const Quadro& q = quadros[i];
  const Medicao m = medir(q.a, q.n, q.dtNs);

  if (ws.connectedClients() > 0) {
    static uint8_t tx[tamanhoFrame(CAPTURA_MAX)];
    CabecalhoFrame c;
    c.flags = (q.disparou ? FLAG_DISPAROU : FLAG_FORCADO) | (rodando ? FLAG_RODANDO : 0) |
              (q.trig.borda == Borda::Descida ? FLAG_DESCIDA : 0) | (m.freqValida ? FLAG_FREQ_VALIDA : 0);
    c.n             = q.n;
    c.indiceTrigger = q.disparou ? q.idxTrig : FRAME_SEM_TRIGGER;
    c.dtNs          = q.dtNs;
    c.tdivUs        = TB_TDIV_US[q.tdivIdx];
    c.nivelTrigger  = q.trig.nivel;
    c.vminMv        = (int16_t)rawParaMvEntrada(m.minimo, escala);
    c.vmaxMv        = (int16_t)rawParaMvEntrada(m.maximo, escala);
    c.tdivIndice    = q.tdivIdx;
    c.modo          = (uint8_t)q.modo;
    c.freqMilliHz   = m.freqValida ? m.freqMilliHz : 0;
    c.seq           = seqQuadro++;
    c.uvPorLsb      = escala.uvPorLsb;
    c.offsetUv      = escala.offsetUv;
    const size_t len = empacotaFrame(c, q.a, tx, sizeof tx);
    if (len) ws.broadcastBIN(tx, len);
  }

  // Traço reduzido para a OLED (área de 48 px abaixo da faixa de texto).
  static InfoOled novo;
  reduzTraco(q.a, q.n, OLED_LARGURA, 16, 48, 0, 4095, novo.sup, novo.inf);
  novo.valido      = true;
  novo.disparou    = q.disparou;
  novo.freqValida  = m.freqValida;
  novo.freqMilliHz = m.freqMilliHz;
  novo.vppMv       = rawParaMvEntrada(m.maximo, escala) - rawParaMvEntrada(m.minimo, escala);
  portENTER_CRITICAL(&muxOled);
  infoOled = novo;
  portEXIT_CRITICAL(&muxOled);

  portENTER_CRITICAL(&muxPP);
  pingpong.liberaLeitura(i);
  portEXIT_CRITICAL(&muxPP);
}

void tarefaRede(void*) {
  if (sizeof(WIFI_SSID) <= 1) {  // SSID vazio: o ESP32 cria a própria rede
    modoAP = true;
    WiFi.mode(WIFI_AP);
    WiFi.softAP(AP_SSID, AP_SENHA);
  } else {
    WiFi.mode(WIFI_STA);
    WiFi.setSleep(false);  // menos latência no WebSocket
  }
  servidor.on("/", []() { servidor.send(200, "text/html; charset=utf-8", PAGINA_HTML); });
  servidor.onNotFound([]() { servidor.send(404, "text/plain", "nao encontrado"); });
  servidor.begin();
  ws.begin();
  ws.onEvent(eventoWs);

  for (;;) {
    garantirWiFi();
    servidor.handleClient();
    ws.loop();
    processarQuadro();
    vTaskDelay(1);
  }
}

// ---------------- OLED (loop, Core 1) ----------------
void desenharOled() {
  static InfoOled info;
  portENTER_CRITICAL(&muxOled);
  info = infoOled;
  portEXIT_CRITICAL(&muxOled);
  const ConfigScope c = configAtual();

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(WHITE);
  char tdiv[10], freq[12], vpp[10];
  formataTdiv(TB_TDIV_US[c.tdivIdx], tdiv, sizeof tdiv);
  formataFreq(info.freqMilliHz, info.freqValida, freq, sizeof freq);
  formataMv(info.vppMv, vpp, sizeof vpp);

  display.setCursor(0, 0);
  display.printf("%s/d %s", tdiv, freq);
  display.setCursor(0, 8);
  if (modoAP) display.printf("AP %s", WiFi.softAPIP().toString().c_str());
  else if (WiFi.status() == WL_CONNECTED) display.printf("%s", WiFi.localIP().toString().c_str());
  else display.print("Wi-Fi...");
  display.setCursor(92, 8);
  display.print(rodando ? (info.disparou ? "TRIG" : "AUTO") : "STOP");

  // Grade pontilhada: centro e divisões a cada 16 px.
  for (int x = 0; x < OLED_LARGURA; x += 4) display.drawPixel(x, 39, WHITE);
  for (int x = 16; x < OLED_LARGURA; x += 16)
    for (int y = 16; y < 64; y += 4) display.drawPixel(x, y, WHITE);

  if (info.valido) {
    for (int x = 0; x < OLED_LARGURA; x++) display.drawFastVLine(x, info.sup[x], info.inf[x] - info.sup[x] + 1, WHITE);
    display.setCursor(0, 56);
    display.fillRect(0, 56, 6 * (strlen(vpp) + 4), 8, BLACK);
    display.printf("Vpp %s", vpp);
  }
  display.display();
}

// ---------------- setup / loop ----------------
uint32_t ultimoOled = 0;
uint8_t  idxPot = 255;

void setup() {
  Serial.begin(115200);
  pinMode(PIN_BOTAO, INPUT_PULLUP);

  Wire.begin(PIN_SDA, PIN_SCL);
  Wire.setClock(400000);
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ENDERECO)) {
    Serial.println(F("OLED nao encontrada (confira fios e endereco)."));
  }
  display.clearDisplay();
  display.display();

  ledcAttach(PIN_TESTE, freqGerador, 8);
  ajustarGerador(freqGerador);

  escala = combinaEscala(lerCalibracao(), frontEndDeResistores(R_SERIE, R_TOPO, R_BASE, VCC_MV));
  Serial.printf("Escala: %ld uV/LSB, offset %ld uV\n", (long)escala.uvPorLsb, (long)escala.offsetUv);

  if (!iniciarAdc()) {
    Serial.println(F("Falha ao iniciar o ADC continuo."));
    for (;;) delay(1000);
  }

  // Core 1: amostragem com prioridade alta. Core 0: rede (junto com a pilha Wi-Fi).
  xTaskCreatePinnedToCore(tarefaAmostragem, "amostragem", 4096, nullptr, 5, nullptr, 1);
  xTaskCreatePinnedToCore(tarefaRede, "rede", 8192, nullptr, 2, nullptr, 0);
}

void loop() {
  // Botão RUN/STOP.
  botao.atualiza(digitalRead(PIN_BOTAO), millis());
  if (botao.pressionou()) {
    rodando = !rodando;
    pedirConfig(configAtual());  // recomeça a captura do zero
  }

  // Potenciômetro -> time/div (só aplica quando o índice do pot muda,
  // para não brigar com o time/div escolhido no navegador).
  const uint8_t novoIdx = potParaIndice(potRaw, idxPot, TB_QTD, HISTERESE_POT);
  if (novoIdx != idxPot) {
    const bool primeiraLeitura = idxPot == 255;
    idxPot = novoIdx;
    if (!primeiraLeitura || potRaw != 0) {
      ConfigScope c = configAtual();
      c.tdivIdx = novoIdx;
      pedirConfig(c);
    }
  }

  if (millis() - ultimoOled >= OLED_MS) {
    ultimoOled = millis();
    desenharOled();
  }
  vTaskDelay(1);  // cede a CPU para a task IDLE do Core 1
}
