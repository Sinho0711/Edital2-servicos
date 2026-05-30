# Sistema de processo de pintura de blocos de madeira 

# Sobre o Projeto
O sistema simula um ambiente industrial, no processo de monitoramento em tempo real da pintura de blocos de madeira, utilizando ESP32, ESPNOW, Backend Python, InfluxDB e Grafana.

Este projeto foi desenvolvido para a disciplina **Práticas Integradas – Camada de Serviço** do SENAI CIMATEC.

O sistema simula um ambiente industrial de pintura de blocos de madeira, permitindo monitorar em tempo real:

- Nível do tanque de tinta
- Temperatura do ambiente
- Umidade relativa do ar
- Luminosidade
- Presença de operadores

Os dados são coletados por um ESP32 localizado no chão de fábrica, transmitidos via ESPNOW para um ESP32 de monitoramento e posteriormente armazenados em banco de dados para visualização através do Grafana.

## 🎯 Objetivos

- Implementar comunicação IoT utilizando ESPNOW.
- Desenvolver firmware para ESP32.
- Utilizar Python como backend.
- Persistir dados em banco de dados InfluxDB.
- Construir dashboards de monitoramento em Grafana.
- Utilizar Git e GitHub para versionamento.

# 🏗 Arquitetura do Sistema

                    ┌────────────────────────────┐
                    │ ESP32 Chão de Fábrica      │
                    │                            │
                    │ Ultrassônico              │
                    │ DHT11/DHT22               │
                    │ LDR                       │
                    │ PIR                       │
                    └───────────┬───────────────┘
                                │
              ┌─────────────────┴─────────────────┐
              │                                   │
              │ ESPNOW                            │ Wi-Fi
              ▼                                   ▼

┌────────────────────────────┐     ┌────────────────────────────┐
│ ESP32 Monitoramento        │     │ Supabase                   │
│                            │     │                            │
│ Matriz de LEDs             │     │ Banco de Dados             │
│ LEDs de Status             │     │ Histórico das Leituras     │
└────────────────────────────┘     └───────────┬────────────────┘
                                               │
                                               │
                                               ▼

                                 ┌────────────────────────────┐
                                 │ Grafana                    │
                                 │                            │
                                 │ Dashboards                 │
                                 │ Indicadores                │
                                 └────────────────────────────┘


O sistema é composto por dois ESP32 com funções distintas.

### ESP32 Chão de Fábrica

Responsável pela coleta das informações dos sensores:

- Sensor Ultrassônico
- Sensor de Temperatura e Umidade (DHT)
- Sensor de Luminosidade (LDR)
- Sensor de Presença (PIR)

Após a coleta dos dados, o dispositivo executa dois processos simultâneos:

1. Envia os dados em tempo real para o ESP32 de Monitoramento utilizando ESPNOW.
2. Armazena as leituras no Supabase através da rede Wi-Fi.

### ESP32 de Monitoramento

Recebe os dados enviados pelo ESP32 Chão de Fábrica via ESPNOW e apresenta as informações em uma matriz de LEDs, além de indicar o estado da comunicação por meio dos LEDs de status.

### Supabase

Responsável pelo armazenamento histórico das leituras realizadas pelos sensores.

Cada registro contém:

- Nível do tanque
- Temperatura
- Umidade
- Luminosidade
- Presença
- Timestamp da leitura

### Grafana

Conectado ao Supabase para construção dos dashboards e visualização dos dados históricos e em tempo real.
