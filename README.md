<div align="center">

# 📟 ESP32 Oscilloscope Stream

**Osciloscópio de 1 canal com ESP32: amostra por DMA num núcleo, transmite a forma de onda por WebSocket no outro e desenha ao vivo no navegador e numa OLED**

[![Arduino](https://img.shields.io/badge/Arduino-ESP32-00979D?style=for-the-badge&logo=Arduino&logoColor=white)](https://www.arduino.cc/)
[![C++](https://img.shields.io/badge/C%2B%2B-00599C?style=for-the-badge&logo=c%2B%2B&logoColor=white)](https://isocpp.org/)
[![CI](https://github.com/Grolla05/ESP32-Oscilloscope-Stream/actions/workflows/ci.yml/badge.svg)](https://github.com/Grolla05/ESP32-Oscilloscope-Stream/actions/workflows/ci.yml)
[![MIT License](https://img.shields.io/badge/License-MIT-green.svg?style=for-the-badge)](LICENSE)

</div>

---

> **Status:** 🟡 software pronto. O firmware, a página web, o esquemático simulado no LTspice e os **72 testes automatizados** da lógica estão prontos, e o CI compila o firmware para ESP32 a cada push. **Falta** montar o front-end com base no esquemático e testar na placa. Os pontos a conferir estão em [Limites reais](#-limites-reais).

## 📋 Descrição

O **ESP32 Oscilloscope Stream** transforma um ESP32 num osciloscópio de bancada simples, acessado pelo navegador. É a evolução do [Mini-Oscilloscope](https://github.com/Grolla05/Mini-Oscilloscope), que fiz com Arduino Uno: agora a amostragem roda por **DMA** a 100 mil amostras por segundo e a forma de onda chega a qualquer celular ou PC da rede.

O projeto aproveita os **dois núcleos** do ESP32:

- **Core 1** só amostra: lê o ADC em modo contínuo (`adc_continuous` do ESP-IDF 5), decima, procura a borda de trigger e monta quadros com pré-trigger num **double buffer**.
- **Core 0** cuida da rede: Wi-Fi, servidor HTTP com a página embutida e **WebSocket** com quadros binários de `uint16_t` (nada de JSON no caminho rápido).

Um potenciômetro ajusta o time/div, um botão faz RUN/STOP, a OLED mostra um traço reduzido com frequência e Vpp, e o próprio ESP32 gera um **sinal de teste PWM** para validar tudo sem gerador de funções.

---

## ✨ Destaques

- Amostragem contínua por DMA a **100 kSPS** em ADC1, isolada num núcleo só para ela
- **Trigger por borda** em software (subida/descida, nível ajustável, histerese) com modos Auto, Normal e Único
- **11 bases de tempo** (50 µs/div a 100 ms/div), com decimação por média nas mais lentas
- Medições automáticas: **frequência** (com interpolação entre amostras), período, Vpp, Vmín/Vmáx, Vmédio e Vrms
- Front-end analógico com **acoplamento AC, offset de 1,65 V e clamp por diodos**, simulado no LTspice
- Página web sem dependências externas (canvas puro), servida pelo próprio ESP32
- Toda a lógica em C++ puro, com **72 testes Unity** e CI no GitHub Actions

---

## ⚙️ Componentes Utilizados

| Quantidade | Componente | Especificação |
|:---:|---|---|
| 1x | ESP32 DevKit | ESP32-WROOM-32, Wi-Fi 2,4 GHz |
| 1x | Display OLED SSD1306 | 128×64, I2C (GPIO21 = SDA, GPIO22 = SCL), endereço `0x3C` |
| 1x | Potenciômetro 10 kΩ | Time/div (GPIO35) |
| 1x | Push button | RUN/STOP (GPIO4) |
| 1x | Resistor 33 kΩ (R1) | Série da entrada (atenuação e limite de corrente) |
| 2x | Resistores 22 kΩ (R2, R3) | Polarização em 1,65 V |
| 1x | Resistor 1 kΩ (R5) | Série até o pino do ADC |
| 1x | Resistor 1 kΩ (R4) | RC do sinal de teste |
| 1x | Capacitor 1 µF (C1) | Acoplamento AC (cerâmico ou filme) |
| 1x | Capacitor 470 pF (C2) | Anti-aliasing / reservatório do ADC |
| 1x | Capacitor 100 nF (C3) | RC do sinal de teste |
| 2x | Diodos Schottky (D1, D2) | 1N5819 ou BAT54S (1N4148 na falta) — clamp em 0–3,3 V |
| — | Jumpers, protoboard, cabo USB | — |

---

## 🔌 Pinagem

```
ESP32 DevKit
├── GPIO34 (ADC1_CH6) ← saída do front-end (nó ADC34)
├── GPIO35 (ADC1_CH7) ← cursor do potenciômetro (extremos em 3V3 e GND)
├── GPIO26            → sinal de teste PWM 1 kHz → R4 1k → C3 100n → nó TESTE
├── GPIO4             ← botão RUN/STOP  [INPUT_PULLUP, outro terminal em GND]
├── GPIO21 ↔ SDA da OLED     GPIO22 → SCL da OLED
├── 3V3    → front-end (R2, D1), potenciômetro e VCC da OLED
├── GND    → GND comum (inclusive o GND do circuito medido!)
└── USB    → alimentação 5 V
```

> Só o **ADC1** (GPIO32–39) funciona com o Wi-Fi ligado, e GPIO34/35 são apenas entrada. Por isso sinal e potenciômetro ficam nesses dois pinos.

---

## 🖼️ Esquemático e Simulação

O arquivo `Esquemático/oscilloscope_stream.asc` abre no **LTspice** e traz o esquema em quatro módulos (front-end, ESP32, alimentação/pot/botão, OLED/sinal de teste), ligados por rótulos de rede (`IN`, `SIG`, `ADC34`, `V33`...: mesmo nome = mesmo fio), com uma legenda "COMO MONTAR" na folha. Mantenha os `.asy` e o `modelos_simulacao.lib` na mesma pasta.

### Front-end da entrada

```
 Vin ──C1 1µ──R1 33k──┬────────R5 1k────┬──► GPIO34
                      │ SIG             │ ADC34
          3V3 ─R2 22k─┤                 C2 470p
          GND ─R3 22k─┤                 │
          3V3 ◄─D1────┤                GND
          GND ──D2───►┘   (D1/D2 Schottky: clamp em -0,3…3,6 V)
```

- **C1** bloqueia o nível DC do sinal (acoplamento AC).
- **R2/R3** colocam o nó `SIG` em **1,65 V**, o meio da faixa do ADC; junto com **R1** formam um divisor de **0,25** (Vsig = 1,65 V + Vin/4).
- **D1/D2** só conduzem se `SIG` sair de 0–3,3 V; **R1** limita essa corrente.
- **R5 + C2** formam o filtro anti-aliasing e guardam carga para o capacitor de amostragem do ADC.

> **Correção da ideia original:** a primeira versão do roadmap protegia a entrada com um **transistor**. Isso não funciona: um transistor não limita a tensão no pino do ADC. A proteção correta é **resistor série + diodos de clamp** para os trilhos, que é o que está no esquemático.

### Resultado da simulação (`.step` na amplitude da senoide de 1 kHz)

| Amplitude de entrada | V(ADC34) mín | V(ADC34) máx | Corrente máx. em D1 | Situação |
|:---:|:---:|:---:|:---:|---|
| ±1 V | 1,40 V | 1,90 V | — | linear |
| ±3 V | 0,90 V | 2,39 V | — | linear |
| ±5 V | 0,40 V | 2,89 V | — | linear |
| ±5,8 V | 0,20 V | 3,09 V | — | **limite útil** do ADC |
| ±8 V | −0,01 V | 3,31 V | 9 µA | clamp começando (onda achatada) |
| ±12 V | −0,06 V | 3,36 V | 0,12 mA | clamp |
| ±24 V | −0,10 V | 3,40 V | 0,48 mA | clamp, pino protegido |

**Resposta em frequência (`.ac`):** ganho de −12,06 dB (0,25) na banda, **−3 dB em 3,6 Hz e em 28 kHz**, e −18,2 dB em 50 kHz (Nyquist). O polo alto ficou abaixo dos 37 kHz calculados porque a capacitância dos 1N5819 soma com C2. O sinal de teste (PWM 1 kHz → R4/C3) chega com 3,25 Vpp no nó `TESTE`.

Coloque fotos da montagem e capturas da simulação em `circuit_images/`.

---

## 💻 Como Funciona

### Dual-core

```
           Core 1 (prioridade 5)                       Core 0 (prioridade 2)
 ADC1 ─DMA─► adc_continuous_read ─► demux ─► decimador ─► trigger/captura ─┐
 (sinal + pot alternados, 200 kHz)                                         │ PingPong
                                                                           ▼ (double buffer)
 navegador ◄── WebSocket :81 (frame binário) ◄── medir + empacotar ◄── quadro pronto
 navegador ◄── HTTP :80 (página embutida)              │
                                                       └─► traço reduzido ─► OLED (loop)
```

O padrão do ADC alterna **sinal (GPIO34)** e **potenciômetro (GPIO35)** no mesmo DMA, porque o ADC1 não pode rodar contínuo e "one-shot" ao mesmo tempo. Com 200 kHz no total, o sinal fica com **100 kSPS**. A task de amostragem também mede a taxa real e a mostra na página.

O **double buffer** (`pingpong.h`) garante que o Core 1 nunca escreve no quadro que o Core 0 está enviando: se a rede atrasar, o quadro pronto mais antigo é descartado e o mais novo toma o lugar.

### Captura com pré-trigger

Os pontos (já decimados) entram num buffer circular. Depois de juntar **2 divisões de pré-trigger**, a captura espera a borda: na subida, o detector arma quando o sinal desce abaixo de `nível − histerese` e dispara na primeira amostra `≥ nível`. A histerese impede que o ruído em cima do nível gere disparos em série. No modo **Auto**, sem borda em ~2 telas (ou 50 ms), um quadro é forçado, como num osciloscópio de bancada.

### Frame binário (WebSocket, little-endian)

| Offset | Tamanho | Campo |
|:---:|:---:|---|
| 0 | 2 | Assinatura `'O','S'` |
| 2 | 1 | Versão (1) |
| 3 | 1 | Flags: disparou, rodando, forçado, borda de descida, frequência válida |
| 4 | 2 | `n` amostras |
| 6 | 2 | Índice do trigger (`0xFFFF` = forçado) |
| 8 | 4 | Intervalo entre amostras (ns) |
| 12 | 4 | Time/div (µs) |
| 16 | 2 | Nível do trigger (LSB) |
| 18 / 20 | 2 + 2 | Vmín / Vmáx (mV na entrada) |
| 22 / 23 | 1 + 1 | Índice do time/div / modo do trigger |
| 24 | 4 | Frequência medida (mHz) |
| 28 | 4 | Número de sequência |
| 32 / 36 | 4 + 4 | Escala: mV = (raw × µV/LSB + offset µV) / 1000 |
| 40 | 2·n | Amostras cruas do ADC (`uint16_t`) |

Com 500 pontos, cada quadro tem ~1 KB; a ~25 quadros/s isso dá ~25 KB/s, folgado para o Wi-Fi. A escala vem no próprio frame (calibração eFuse do ADC + divisor do front-end), então a página converte para volts sem conhecer o hardware.

### Comandos (texto, navegador → ESP32)

`tdiv=<0..10>` · `nivel=<0..4095>` · `hist=<1..500>` · `borda=sub|desc` · `modo=auto|normal|unico` · `run=0|1` · `ger=<0..40000>` (Hz do sinal de teste; 0 desliga)

### Interface

- **Navegador:** grade 10×8, time/div, V/div, posição vertical, nível de trigger (campo ou clique no gráfico), borda, modo, RUN/STOP, painel de medições e frequência do sinal de teste.
- **OLED:** time/div e frequência na primeira linha, IP e estado (TRIG/AUTO/STOP) na segunda, e o traço reduzido (mín/máx por coluna, para picos estreitos não sumirem) com o Vpp.
- **Potenciômetro:** troca o time/div só quando o índice dele muda, para não brigar com o que foi escolhido na página.

---

## 📏 Limites Reais

Isto é um osciloscópio de estudo, não um instrumento de medida. Os números abaixo vêm do datasheet do ESP32, da simulação e das escolhas do firmware; **precisam ser conferidos na bancada**.

| Item | Valor | Por quê |
|---|---|---|
| Taxa de amostragem | 100 kSPS (200 kHz total) | Sinal alterna com o pot no DMA |
| Banda analógica | 3,6 Hz – 28 kHz (−3 dB, simulado) | C1 em baixo; R5/C2 + diodos em cima |
| Banda útil na tela | senoides até ~10 kHz (10 pontos/período), quadradas até ~2–5 kHz | Sem interpolação sin(x)/x |
| Resolução | 12 bits nominais, **~9–10 bits efetivos** | Ruído e não linearidade do ADC do ESP32 |
| LSB na entrada | ~3,2 mV (ruído típico de dezenas de mV) | Atenuação de 0,25 |
| Faixa de entrada | ~−6,0 V a +5,8 V (linear) | ADC útil ~0,15–3,1 V com atenuação de 12 dB |
| Proteção | até ±24 V simulados (0,48 mA no clamp) | R1 33k + Schottky |
| Impedância de entrada | ~44 kΩ | Bem abaixo de 1 MΩ de um osciloscópio real: carrega circuitos de alta impedância |
| Acoplamento | só AC | Um jumper sobre C1 dá acoplamento DC com a mesma faixa |
| Base de tempo mais rápida | 50 µs/div = 5 pontos/div | Jitter do trigger de 1 amostra (10 µs) |
| Taxa de quadros | ≤ 25 quadros/s | Limite proposital do envio; a 100 ms/div cada quadro leva 1 s |

Outros cuidados:

* **GND comum:** o GND do circuito medido precisa ir no GND do ESP32. Nunca meça rede elétrica (127/220 V) nem circuitos sem isolação.
* **Não linearidade:** a calibração usa uma reta por dois pontos (500 e 3500 LSB) tirada do eFuse; perto de 0 V e acima de ~3,1 V no pino o erro cresce.
* **Taxa real:** confira o valor de "Amostragem" na página. Com o sinal de teste de 1 kHz ligado, a frequência medida deve dar 1,000 kHz.
* **Diodos:** o modelo do 1N5819 tem fuga de dezenas de µA (se cancela entre D1 e D2); BAT54S tem menos fuga e capacitância.

---

## 🧪 Testes e CI

Toda a lógica está fora do `.ino`, em C++ puro e sem `Arduino.h`, e roda no PC com o framework **Unity** (vendorizado em `tests/vendor/`), usando sinais sintéticos (senoides e quadradas com ruído determinístico):

```bash
make -C tests            # Linux / macOS / CI
mingw32-make -C tests    # Windows (MSYS2 UCRT64)
```

| Arquivo | Testes | O que cobre |
|---|:---:|---|
| `tests/test_trigger.cpp` | 8 | Bordas de subida e descida, histerese contra ruído no nível, um disparo por período em senoide ruidosa, níveis nos extremos |
| `tests/test_captura.cpp` | 10 | Trigger sempre na posição de pré-trigger, quadro linear contínuo, Normal sem borda, Auto forçando quadro, reinício, decimador por média reduzindo ruído |
| `tests/test_timebase.cpp` | 11 | Decimação e pontos/div para cada faixa, decimação não inteira preservando o time/div, limite de pontos, potenciômetro com histerese |
| `tests/test_conversao.cpp` | 7 | Calibração por dois pontos, divisor do front-end, escala combinada, mV → nível de trigger, demux do DMA (formato TYPE1) |
| `tests/test_medicao.cpp` | 8 | Frequência de senoide e quadrada, período não inteiro com interpolação, ruído, DC, amplitude pequena |
| `tests/test_frame.cpp` | 6 | Ida e volta do frame, layout little-endian que a página lê, buffer pequeno, frame truncado ou inválido, quadro de 1024 pontos |
| `tests/test_comando.cpp` | 5 | Comandos válidos, fora da faixa, malformados e sem terminador nulo (payload do WebSocket) |
| `tests/test_pingpong.cpp` | 4 | Double buffer: leitor lento, descarte do quadro antigo, índices inválidos |
| `tests/test_oled_traco.cpp` | 4 | Mapeamento para pixels, pico estreito preservado, saturação |
| `tests/test_formata.cpp` | 4 | Textos da OLED (time/div, frequência, tensão) |
| `tests/test_debounce.cpp` | 5 | Debounce do botão |

O **GitHub Actions** (`.github/workflows/ci.yml`) roda a suíte e compila o firmware com `arduino-cli compile --profile ci` (core ESP32 3.1.1 e bibliotecas com versão fixa em `sketch_oscilloscope_stream/sketch.yaml`) em todo push e pull request.

---

## 🗂️ Estrutura dos Arquivos

```
oscilloscope_stream/
├── README.md · LICENSE · post_linkedin.txt
├── .github/  (workflows/ci.yml, PULL_REQUEST_TEMPLATE.md)
├── Esquemático/
│   ├── oscilloscope_stream.asc        # Esquema + simulação (LTspice)
│   ├── ESP32_OSC.asy, OLED_I2C.asy, BTN.asy
│   └── modelos_simulacao.lib          # Modelos simplificados p/ simulação
├── sketch_oscilloscope_stream/
│   ├── sketch_oscilloscope_stream.ino # Hardware, tasks, rede e OLED
│   ├── pagina_web.h                   # Página (HTML/CSS/JS) embutida
│   ├── trigger.h/.cpp                 # Detector de borda com histerese
│   ├── captura.h/.cpp                 # Captura com pré-trigger + decimador
│   ├── timebase.h/.cpp                # Time/div, decimação, pot
│   ├── conversao.h/.cpp               # ADC → mV, front-end, demux do DMA
│   ├── medicao.h/.cpp                 # Frequência, período, mín/máx/média
│   ├── frame.h/.cpp                   # Frame binário do WebSocket
│   ├── comando.h/.cpp                 # Comandos de texto
│   ├── pingpong.h/.cpp                # Double buffer entre os núcleos
│   ├── oled_traco.h/.cpp, formata.h/.cpp, debounce.h/.cpp
│   ├── sketch.yaml                    # Core e bibliotecas fixados (CI)
│   └── secrets_example.h              # Modelo das credenciais (secrets.h não é versionado)
├── tests/                             # Unity + 11 suítes
└── circuit_images/                    # Fotos e capturas da montagem
```

---

## 🚀 Como Usar

1. **Instale o suporte ao ESP32** na Arduino IDE (Gerenciador de Placas → `esp32` da Espressif, versão 3.x).
2. **Instale as bibliotecas:** `Adafruit GFX Library`, `Adafruit SSD1306`, `Adafruit BusIO` e `WebSockets` (Markus Sattler). As versões testadas estão em `sketch_oscilloscope_stream/sketch.yaml`.
3. **Monte o circuito** pelo esquemático. Com a entrada em aberto, confira **~1,65 V** no nó `SIG` antes de ligar qualquer sinal.
4. **Credenciais:** copie `secrets_example.h` para `secrets.h` e preencha o Wi-Fi 2,4 GHz. Deixe `WIFI_SSID` vazio para o ESP32 criar a própria rede (`ESP32-Osciloscopio`, página em `http://192.168.4.1`).
5. **Upload:** `Tools → Board → ESP32 Dev Module`, porta COM, `Ctrl+U`.
6. **Primeiro teste:** ligue o nó `TESTE` na entrada `IN`, abra o IP mostrado na OLED no navegador e procure uma quadrada de 1 kHz com a frequência medida em 1,000 kHz. Gire o pot para trocar o time/div.

---

## 🔧 Personalização

* **Taxa do ADC:** `ADC_FREQ_TOTAL_HZ` (o sinal recebe metade).
* **Front-end:** se trocar resistores, atualize `R_SERIE`, `R_TOPO`, `R_BASE` no `.ino` (a escala é recalculada).
* **Pontos por divisão:** `PONTOS_POR_DIV` (máx. `CAPTURA_MAX` = 1024 pontos por quadro).
* **Quadros por segundo:** `ENVIO_MS`.
* **Pinos:** `CANAL_SINAL`, `CANAL_POT`, `PIN_TESTE`, `PIN_BOTAO`, `PIN_SDA`, `PIN_SCL`.
* Depois de mexer na lógica, rode `make -C tests`.
* **Próximos passos:** segundo canal (GPIO32/33), acoplamento AC/DC por chave, FFT (base do projeto de analisador de espectro) e exportar quadro em CSV.

*Desenvolvido por Felipe Grolla*
