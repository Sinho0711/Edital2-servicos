/* ============================================================================
 * comandos.ino - Interpreta o texto reconhecido e envia comando ESPNOW
 * Pertence ao projeto 02_supervisao.ino
 *
 * Comandos suportados (qualquer variacao com a palavra chave):
 *   "liga/desliga TUDO" / "todos os sensores"
 *   "liga/desliga TEMPERATURA"
 *   "liga/desliga UMIDADE"
 *   "liga/desliga LUZ" / "luminosidade" / "fotorresistor"
 *   "liga/desliga PRESENCA" / "movimento" / "pir"
 *   "liga/desliga NIVEL" / "tanque" / "ultrassonico"
 *
 * IDs (devem bater com o chao de fabrica):
 *   0 = todos | 1 = temp | 2 = umid | 3 = luz | 4 = presenca | 5 = nivel
 *
 * Acoes: 1 = LIGAR | 2 = DESLIGAR
 * ============================================================================ */

void enviarComandoFabrica(uint8_t sensorId, uint8_t acao) {
  PacoteComando cmd;
  cmd.sensorId = sensorId;
  cmd.acao = acao;
  esp_err_t r = esp_now_send(macChaoFabrica, (uint8_t*)&cmd, sizeof(cmd));
  Serial.printf(">> Comando ESPNOW: sensor=%d acao=%d (%s)\n",
                sensorId, acao, r == ESP_OK ? "enviado" : "FALHA");
}

void processarTextoComando(String texto) {
  // IMPORTANTE: testa DESLIGAR antes de LIGAR
  // porque a palavra "desliga" contem "liga"
  bool ehDesligar = (texto.indexOf("desliga") >= 0) ||
                    (texto.indexOf("desativa") >= 0) ||
                    (texto.indexOf("para") >= 0) ||
                    (texto.indexOf("encerra") >= 0);

  bool ehLigar = (texto.indexOf("liga") >= 0) ||
                 (texto.indexOf("ativa") >= 0) ||
                 (texto.indexOf("inicia") >= 0) ||
                 (texto.indexOf("comeca") >= 0) ||
                 (texto.indexOf("começa") >= 0);

  if (!ehLigar && !ehDesligar) {
    display.displayClear();
    display.print("?");
    Serial.println(">> Sem acao (liga/desliga) reconhecida");
    delay(1500);
    return;
  }

  uint8_t acao = ehDesligar ? 2 : 1;
  const char* acaoNome = ehDesligar ? "OFF" : "ON";

  // Identifica qual sensor
  uint8_t sensorId = 255;
  char tela[20] = {0};

  if (texto.indexOf("tudo") >= 0 || texto.indexOf("todos") >= 0 ||
      texto.indexOf("sensores") >= 0) {
    sensorId = 0;
    snprintf(tela, sizeof(tela), "TUDO %s", acaoNome);
  }
  else if (texto.indexOf("temperatura") >= 0 || texto.indexOf("temp") >= 0) {
    sensorId = 1;
    snprintf(tela, sizeof(tela), "TMP %s", acaoNome);
  }
  else if (texto.indexOf("umidade") >= 0 || texto.indexOf("umid") >= 0) {
    sensorId = 2;
    snprintf(tela, sizeof(tela), "UMD %s", acaoNome);
  }
  else if (texto.indexOf("luminos") >= 0 || texto.indexOf("luz") >= 0 ||
           texto.indexOf("fotorresistor") >= 0 || texto.indexOf("fotoresistor") >= 0) {
    sensorId = 3;
    snprintf(tela, sizeof(tela), "LUX %s", acaoNome);
  }
  else if (texto.indexOf("presenc") >= 0 || texto.indexOf("presença") >= 0 ||
           texto.indexOf("movimento") >= 0 || texto.indexOf("pir") >= 0) {
    sensorId = 4;
    snprintf(tela, sizeof(tela), "PRS %s", acaoNome);
  }
  else if (texto.indexOf("nivel") >= 0 || texto.indexOf("nível") >= 0 ||
           texto.indexOf("tanque") >= 0 || texto.indexOf("ultrass") >= 0) {
    sensorId = 5;
    snprintf(tela, sizeof(tela), "NVL %s", acaoNome);
  }

  if (sensorId == 255) {
    display.displayClear();
    display.print("?");
    Serial.println(">> Sensor nao identificado");
    delay(1500);
    return;
  }

  enviarComandoFabrica(sensorId, acao);

  display.displayClear();
  display.print(tela);
  delay(1500);
}
