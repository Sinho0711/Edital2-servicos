/* ============================================================================
 * matrizes.ino - Atualizacao do modulo MAX7219 (4 displays 8x8)
 * Pertence ao projeto 02_supervisao.ino
 * ============================================================================ */

// Exibicao ciclica conforme EDITAL: 5 telas, 2s cada
//   Tela 1: NVL 75%
//   Tela 2: TMP 24C
//   Tela 3: UMD 55%
//   Tela 4: LUX 680
//   Tela 5: PRS ON/OFF

void atualizarMatriz(bool comOK) {
  char buffer[20];
  display.displayClear();

  // Sem comunicacao -> tela de alerta (EDITAL)
  if (!comOK) {
    display.print("SEM DADOS");
    Serial.println("Tela -> SEM DADOS (timeout)");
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

    case 3: // LUMINOSIDADE
      if (ultimoPacote.luminosidade < 0)
        snprintf(buffer, sizeof(buffer), "LUX OFF");
      else
        snprintf(buffer, sizeof(buffer), "LUX %d", ultimoPacote.luminosidade);
      Serial.println("Tela -> LUX");
      break;

    case 4: // PRESENCA
      snprintf(buffer, sizeof(buffer), "PRS %s", ultimoPacote.presenca ? "ON" : "OFF");
      Serial.println("Tela -> PRS");
      break;
  }

  display.print(buffer);
  telaAtual = (telaAtual + 1) % 5;
}
