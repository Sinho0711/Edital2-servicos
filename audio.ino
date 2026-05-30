/* ============================================================================
 * audio.ino - Captura de audio do INMP441 via I2S
 * Pertence ao projeto 02_supervisao.ino
 *
 * Logica do botao toggle:
 *   1a pressao  -> iniciar gravacao (chunks incrementais)
 *   2a pressao  -> finalizar e processar
 *   auto-stop em MAX_RECORD_SEC segundos
 * ============================================================================ */

void setupI2S() {
  i2s_chan_config_t chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_PORT, I2S_ROLE_MASTER);
  i2s_new_channel(&chan_cfg, NULL, &rx_handle);

  i2s_std_config_t std_cfg = {
    .clk_cfg  = I2S_STD_CLK_DEFAULT_CONFIG(SAMPLE_RATE),
    .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT,
                                                    I2S_SLOT_MODE_MONO),
    .gpio_cfg = {
      .mclk = I2S_GPIO_UNUSED,
      .bclk = (gpio_num_t)I2S_SCK,
      .ws   = (gpio_num_t)I2S_WS,
      .dout = I2S_GPIO_UNUSED,
      .din  = (gpio_num_t)I2S_SD,
      .invert_flags = { .mclk_inv=false, .bclk_inv=false, .ws_inv=false },
    },
  };

  i2s_channel_init_std_mode(rx_handle, &std_cfg);
  i2s_channel_enable(rx_handle);
  Serial.println("I2S inicializado");
}

void iniciarGravacao() {
  gravando = true;
  bytesGravados = 0;
  inicioGravacao = millis();
  digitalWrite(LED_REC, HIGH);
  display.displayClear();
  display.print("FALE");
  Serial.println(">> Iniciando gravacao... fale agora");
}

void lerChunkAudio() {
  // Le um chunk pequeno do I2S sem bloquear o loop
  size_t bytesLidos = 0;
  size_t restante = AUDIO_BUFFER_SIZE - bytesGravados;
  size_t pedir = (restante < CHUNK_SIZE) ? restante : CHUNK_SIZE;

  if (pedir == 0) return;

  i2s_channel_read(rx_handle, audioBuffer + bytesGravados, pedir, &bytesLidos, 50);
  bytesGravados += bytesLidos;
}

void finalizarGravacaoEProcessar() {
  gravando = false;
  digitalWrite(LED_REC, LOW);

  unsigned long dur = millis() - inicioGravacao;
  Serial.printf(">> Gravacao finalizada: %.1fs (%d bytes)\n",
                dur / 1000.0, (int)bytesGravados);

  if (bytesGravados < SAMPLE_RATE) {  // < 0.5 segundos
    display.displayClear();
    display.print("CURTO");
    delay(5000);
    return;
  }

  // Aplica ganho (INMP441 entrega sinal baixo por padrao)
  amplificarAudio(8);  // ganho 8x

  display.displayClear();
  display.print("PROC");

// --- INICIO DO TESTE DE ÁUDIO ---
  int16_t* amostras = (int16_t*)audioBuffer;
  Serial.print(">> Amostras do microfone: ");
  // Lemos a partir da amostra 1000 para pular qualquer ruído de clique inicial do botão
  for (int i = 1000; i < 1015; i++) {
    Serial.print(amostras[i]);
    Serial.print(" ");
  }
  Serial.println();
  // --- FIM DO TESTE DE ÁUDIO ---

  // Envia ao Google Speech-to-Text e processa comando
  String texto = enviarParaGoogle();

  if (texto.length() == 0) {
    display.displayClear();
    display.print("?");
    Serial.println(">> Sem reconhecimento");
    delay(1500);
    return;
  }

  processarTextoComando(texto);
}

void amplificarAudio(int ganho) {
  int16_t* samples = (int16_t*)audioBuffer;
  int totalAmostras = bytesGravados / 2; // Total de amostras 16-bit lidas (Estéreo)
  int j = 0; // Índice para o novo buffer compactado (Mono)

  // Pula de 2 em 2 para ler apenas o canal Esquerdo (onde está o som)
  for (int i = 0; i < totalAmostras; i += 2) {
    int32_t amp = samples[i] * ganho;
    
    // Limita para não estourar os 16 bits
    if (amp > 32767)  amp = 32767;
    if (amp < -32768) amp = -32768;
    
    // Salva a amostra amplificada e compacta o array
    samples[j] = amp;
    j++;
  }
  
  // ATUALIZAÇÃO CRÍTICA: Cortamos os zeros pela metade, 
  // então o tamanho total do áudio também cai pela metade!
  bytesGravados = j * 2; 
}
