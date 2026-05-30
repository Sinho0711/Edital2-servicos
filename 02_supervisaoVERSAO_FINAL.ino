/* ============================================================================
 * ETAPA 02 - ESP32-S3 SUPERVISAO / MONITORAMENTO
 * Placa: ESP32-S3 DevKit (precisa PSRAM habilitada)
 *
 * FUNCOES:
 *  - Receber pacotes ESPNOW do chao de fabrica
 *  - Exibir 5 telas alternadamente a cada 2s no modulo de matrizes (4x 8x8)
 *  - LEDs de status (verde=recebendo / vermelho=timeout 5s)
 *  - Capturar audio do INMP441 via I2S (com botao toggle)
 *  - Enviar audio ao Google Speech-to-Text via HTTPS
 *  - Decodificar comandos e enviar via ESPNOW ao chao de fabrica
 *
 * ARQUIVOS DESTE PROJETO (todos na mesma pasta, abrir em abas no Arduino IDE):
 *   - 02_supervisao.ino    (este arquivo - principal)
 *   - matrizes.ino         (atualizacao das matrizes MAX7219)
 *   - audio.ino            (captura I2S INMP441)
 *   - google_speech.ino    (POST HTTPS para Speech-to-Text)
 *   - comandos.ino         (interpretacao dos comandos de voz)
 * ============================================================================ */

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <esp_now.h>
#include <MD_Parola.h>
#include <MD_MAX72xx.h>
#include <SPI.h>
#include "driver/i2s_std.h"
#include "mbedtls/base64.h"

// ============== CONFIGURACOES DO USUARIO - PREENCHER ==============
const char* WIFI_SSID       = "Pedro's Galaxy M14 5G";
const char* WIFI_PASS       = "12345678";
const char* GOOGLE_API_KEY  = "AIzaSyBtCmXSJlMy7Oa_EuSNg6vVikJYF0dwCzE";

// MAC do ESP32 chao de fabrica (cole depois de subir o codigo do chao)
uint8_t macChaoFabrica[] = {0x28, 0x05, 0xA5, 0x31, 0x09, 0x60};
// ===================================================================

// ===== Pinos =====
#define BOTAO_PIN     2     // Botao toggle (pull-down externo OU interno)
#define LED_VERDE     38    // Status: recebendo dados
#define LED_VERMELHO  39    // Status: timeout / alerta
#define LED_REC       40    // Status: gravando audio

// Matrizes MAX7219 (4 displays encadeados - modulo FC-16 azul)
#define HARDWARE_TYPE MD_MAX72XX::FC16_HW
#define MAX_DEVICES   4
#define CS_PIN        10
#define DATA_PIN      11    // MOSI
#define CLK_PIN       12    // SCK

// INMP441 (I2S)
#define I2S_WS        5
#define I2S_SCK       6
#define I2S_SD        4
#define I2S_PORT      I2S_NUM_0

// Audio
#define SAMPLE_RATE       16000
#define MAX_RECORD_SEC    5           // limite p/ nao estourar memoria
#define AUDIO_BUFFER_SIZE (SAMPLE_RATE * MAX_RECORD_SEC * 2)  // 16-bit mono = 320KB
#define CHUNK_SIZE        2048         // chunk de leitura I2S

// ===== Estruturas (IDENTICAS as do chao de fabrica) =====
typedef struct PacoteDados {
  float temperatura;
  float umidade;
  int   luminosidade;
  float nivelTanque;
  bool  presenca;
  bool  alarmeGeral;
  uint32_t timestamp;
} PacoteDados;

typedef struct PacoteComando {
  uint8_t sensorId;  // 0=todos, 1=temp, 2=umid, 3=luz, 4=presenca, 5=nivel
  uint8_t acao;       // 1=ligar, 2=desligar
} PacoteComando;

// ===== Globais =====
MD_Parola display = MD_Parola(HARDWARE_TYPE, DATA_PIN, CLK_PIN, CS_PIN, MAX_DEVICES);

PacoteDados ultimoPacote = {0};
volatile bool novoPacote = false;
unsigned long ultimaRecepcao = 0;
const unsigned long TIMEOUT_RX = 5000;  // EDITAL: 5 segundos

// Controle de tela (EDITAL: 5 telas, 2s cada)
int telaAtual = 0;
unsigned long ultimaTroca = 0;

// Controle de gravacao (botao toggle por interrupcao)
volatile bool botaoPressionado = false;
volatile unsigned long ultimaIntr = 0;
bool gravando = false;
size_t bytesGravados = 0;
unsigned long inicioGravacao = 0;

uint8_t* audioBuffer = nullptr;
i2s_chan_handle_t rx_handle = nullptr;

// ===== ISR do botao (RISING porque pull-down: solto=LOW, pressionado=HIGH) =====
void IRAM_ATTR botaoISR() {
  unsigned long agora = millis();
  if (agora - ultimaIntr < 300) return;  // debounce 300ms
  ultimaIntr = agora;
  botaoPressionado = true;
}

// ===== Callback ESPNOW: recebe dados do chao =====
void onDataReceived(const esp_now_recv_info_t *info, const uint8_t *data, int len) {
  if (len == sizeof(PacoteDados)) {
    memcpy(&ultimoPacote, data, sizeof(PacoteDados));
    novoPacote = true;
    ultimaRecepcao = millis();
  }
}

// ===== Callback ESPNOW: confirmacao de envio de comando =====
void onCmdSent(const wifi_tx_info_t *info, esp_now_send_status_t st) {
  Serial.print("[ESPNOW TX] ");
  Serial.println(st == ESP_NOW_SEND_SUCCESS ? "Comando enviado OK" : "Falha no envio");
}

void setup() {
  Serial.begin(115200);
  delay(1500);
  Serial.println("\n=== ESP32-S3 SUPERVISAO ===");

  // GPIO
  pinMode(BOTAO_PIN, INPUT_PULLDOWN);
  pinMode(LED_VERDE, OUTPUT);
  pinMode(LED_VERMELHO, OUTPUT);
  pinMode(LED_REC, OUTPUT);
  digitalWrite(LED_VERMELHO, HIGH);  // comeca em alerta ate receber dados

  attachInterrupt(digitalPinToInterrupt(BOTAO_PIN), botaoISR, RISING);

  // Matrizes
  display.begin();
  // Brilho 1 (escala 0-15) - permite alimentacao pelo pino 5V do proprio S3.
  // Consumo total das 4 matrizes nesse brilho: ~200mA (cabe no USB do PC).
  // Se quiser mais brilho e tiver fonte externa, pode subir ate 5-7.
  display.setIntensity(1);
  display.displayClear();
  display.setTextAlignment(PA_CENTER);
  display.print("BOOT");
  delay(800);

  // Buffer de audio (tenta PSRAM primeiro)
  audioBuffer = (uint8_t*) ps_malloc(AUDIO_BUFFER_SIZE);
  if (!audioBuffer) {
    Serial.println("AVISO: sem PSRAM, tentando RAM normal");
    audioBuffer = (uint8_t*) malloc(AUDIO_BUFFER_SIZE);
  }
  if (!audioBuffer) {
    Serial.println("ERRO: sem memoria para audio. Habilite PSRAM em Tools.");
    display.print("ERR MEM");
    while(1) delay(1000);
  }
  Serial.printf("Buffer audio: %d KB alocado\n", AUDIO_BUFFER_SIZE / 1024);

  // I2S
  setupI2S();

  // WiFi
  WiFi.mode(WIFI_STA);
  Serial.print("MAC deste S3 (cole no chao de fabrica): ");
  Serial.println(WiFi.macAddress());

  Serial.print("Conectando WiFi");
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  int t = 0;
  while (WiFi.status() != WL_CONNECTED && t < 30) {
    delay(500);
    Serial.print(".");
    t++;
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("WiFi OK | IP: ");
    Serial.print(WiFi.localIP());
    Serial.print(" | Canal: ");
    Serial.println(WiFi.channel());
  } else {
    Serial.println("WiFi falhou - sem reconhecimento de voz");
  }

  // ESPNOW
  if (esp_now_init() != ESP_OK) {
    Serial.println("[ESPNOW] Falha ao iniciar");
  } else {
    esp_now_register_recv_cb(onDataReceived);
    esp_now_register_send_cb(onCmdSent);

    esp_now_peer_info_t peerInfo = {};
    memcpy(peerInfo.peer_addr, macChaoFabrica, 6);
    peerInfo.channel = WiFi.channel();
    peerInfo.encrypt = false;
    esp_now_add_peer(&peerInfo);
    Serial.println("[ESPNOW] Pronto");
  }

  display.displayClear();
  display.print("PRONTO");
  delay(800);
}

void loop() {
  unsigned long agora = millis();

  // ===== Status de comunicacao =====
  bool comOK = (ultimaRecepcao > 0) && (agora - ultimaRecepcao < TIMEOUT_RX);
  digitalWrite(LED_VERDE,    comOK ? HIGH : LOW);
  digitalWrite(LED_VERMELHO, comOK ? LOW  : HIGH);

  // ===== Log de recepcao =====
  if (novoPacote) {
    novoPacote = false;
    Serial.printf("RX: nivel=%.0f%% temp=%.1fC umd=%.0f%% lux=%d prs=%d %s\n",
      ultimoPacote.nivelTanque, ultimoPacote.temperatura,
      ultimoPacote.umidade, ultimoPacote.luminosidade,
      ultimoPacote.presenca ? 1 : 0,
      ultimoPacote.alarmeGeral ? "ALERTA" : "OK");
  }

  // ===== Botao (toggle gravacao) =====
  if (botaoPressionado) {
    botaoPressionado = false;
    if (!gravando) {
      iniciarGravacao();
    } else {
      finalizarGravacaoEProcessar();
    }
  }

  // ===== Gravando: le chunks I2S incrementais =====
  if (gravando) {
    lerChunkAudio();
    // Auto-stop se passou do limite
    if (bytesGravados >= AUDIO_BUFFER_SIZE) {
      Serial.println("Limite de gravacao atingido");
      finalizarGravacaoEProcessar();
    }
  }

  // ===== Atualiza matriz a cada 2s (EDITAL) =====
  if (!gravando && agora - ultimaTroca >= 2000) {
    ultimaTroca = agora;
    atualizarMatriz(comOK);
  }

  delay(5);
}
