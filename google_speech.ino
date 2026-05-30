/* ============================================================================
 * google_speech.ino - Envia audio gravado ao Google Speech-to-Text
 * Pertence ao projeto 02_supervisao.ino
 *
 * Fluxo:
 *  1. Converte buffer de audio (PCM 16-bit) para base64
 *  2. Monta JSON com config { encoding: LINEAR16, sampleRate: 16000, lang: pt-BR }
 *  3. POST HTTPS para https://speech.googleapis.com/v1/speech:recognize
 *  4. Parseia resposta e retorna texto reconhecido
 * ============================================================================ */

String enviarParaGoogle() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi desconectado");
    return "";
  }

  // 1) Calcula tamanho do base64 necessario
  size_t base64Len = 0;
  mbedtls_base64_encode(NULL, 0, &base64Len, audioBuffer, bytesGravados);

  // Aloca buffer base64 (preferencia PSRAM)
  char* base64Audio = (char*) ps_malloc(base64Len + 1);
  if (!base64Audio) base64Audio = (char*) malloc(base64Len + 1);
  if (!base64Audio) {
    Serial.println("Sem memoria para base64");
    return "";
  }

  size_t encodedLen = 0;
  mbedtls_base64_encode((unsigned char*)base64Audio, base64Len + 1,
                        &encodedLen, audioBuffer, bytesGravados);
  base64Audio[encodedLen] = '\0';

  // 2) Monta JSON
  String json = "{\"config\":{\"encoding\":\"LINEAR16\","
                "\"sampleRateHertz\":16000,"
                "\"languageCode\":\"pt-BR\"},"
                "\"audio\":{\"content\":\"";
  json += base64Audio;
  json += "\"}}";

  free(base64Audio);

  // 3) HTTPS POST
  WiFiClientSecure client;
  client.setInsecure();   // simplifica; em producao use cert root

  HTTPClient https;
  String url = "https://speech.googleapis.com/v1/speech:recognize?key=";
  url += GOOGLE_API_KEY;

  Serial.println(">> POST para Google Speech-to-Text...");
  https.begin(client, url);
  https.addHeader("Content-Type", "application/json");

  int httpCode = https.POST(json);
  String texto = "";

  if (httpCode == 200) {
    String body = https.getString();
    Serial.println("Resposta:");
    Serial.println(body);

    // 4) Parse JSON
    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, body);

    if (!err && doc["results"][0]["alternatives"][0]["transcript"].is<const char*>()) {
      texto = String((const char*)doc["results"][0]["alternatives"][0]["transcript"]);
      texto.toLowerCase();
      Serial.print(">> Texto reconhecido: '");
      Serial.print(texto);
      Serial.println("'");
    } else {
      Serial.println(">> Audio nao reconhecido pelo Google");
    }
  } else {
    Serial.printf(">> Erro HTTP: %d\n", httpCode);
    Serial.println(https.getString());
  }

  https.end();
  return texto;
}
