/* ============================================================================
 * matrizes.ino - Atualizacao do modulo MAX7219 (4 displays 8x8)
 * Pertence ao projeto 02_supervisao.ino
 *
 * Modo: scroll lateral (texto entra pela direita, sai pela esquerda)
 * Luminosidade: sempre exibida com no minimo 3 digitos (zero-padded)
 * ============================================================================ */

void atualizarMatriz(bool comOK) {
  static char buffer[20];   // static porque o ponteiro precisa sobreviver entre chamadas
  
  // Sem comunicacao -> tela de alerta (EDITAL)
  if (!comOK) {
    strncpy(buffer, "SEM DADOS", sizeof(buffer));
    Serial.println("Tela -> SEM DADOS (timeout)");
    display.displayClear();
    display.displayText(buffer, PA_CENTER, 150, 0, PA_SCROLL_LEFT, PA_SCROLL_LEFT);
    return;
  }

  // EDITAL: Telas alternam na ordem - NVL, TMP, UMD, LUX, PRS
  switch (telaAtual) {
    case 0: // NIVEL
      if (ultimoPacote.nivelTanque < 0)
        snprintf(buffer, sizeof(buffer), "NVL OFF");
      else
        snprintf(buffer, sizeof(buffer), "NVL %d%%", (int)ultimoPacote.nivelTanque);
      Serial.println("Tela -> NVL");
      break;

    case 1: // TEMPERATURA
      if (ultimoPacote.temperatura < -90)
        snprintf(buffer, sizeof(buffer), "TMP OFF");
      else
        snprintf(buffer, sizeof(buffer), "TMP %dC", (int)ultimoPacote.temperatura);
      Serial.println("Tela -> TMP");
      break;

    case 2: // UMIDADE
      if (ultimoPacote.umidade < 0)
        snprintf(buffer, sizeof(buffer), "UMD OFF");
      else
        snprintf(buffer, sizeof(buffer), "UMD %d%%", (int)ultimoPacote.umidade);
      Serial.println("Tela -> UMD");
      break;

    case 3: // LUMINOSIDADE (sempre 3 digitos, zero-padded)
      if (ultimoPacote.luminosidade < 0)
        snprintf(buffer, sizeof(buffer), "LUX OFF");
      else
        snprintf(buffer, sizeof(buffer), "LUX %03d", ultimoPacote.luminosidade);
      Serial.println("Tela -> LUX");
      break;

    case 4: // PRESENCA
      snprintf(buffer, sizeof(buffer), "PRS %s", ultimoPacote.presenca ? "ON" : "OFF");
      Serial.println("Tela -> PRS");
      break;
  }

  // Reseta a animacao com o novo texto rolando
  display.displayClear();
  display.displayText(buffer, PA_CENTER, 150, 0, PA_SCROLL_LEFT, PA_SCROLL_LEFT);
  
  telaAtual = (telaAtual + 1) % 5;
}
