# Monitoramento inteligente de motor com ESP32, MQTT, n8n e IA

Prova de Recuperação – Desenvolvimento de Solução em Internet das Coisas (IoT)

**Autor:** Luiz Henrique Dos Reis Grabe (RM 556001)

## Visão geral

Protótipo que simula o monitoramento de um motor elétrico. Um ESP32 (simulado no Wokwi) lê três grandezas, publica por MQTT, e um workflow no n8n envia os dados a um agente de IA, que classifica o estado do motor como **Normal**, **Atenção** ou **Crítico** e manda o resultado por e-mail.

![Arquitetura da solução](docs/img/arquitetura.png)

## Links

- **Simulação no Wokwi:** https://wokwi.com/projects/482401083431241729
- **Documentação técnica:** [docs/Documentacao-Tecnica.pdf](docs/Documentacao-Tecnica.pdf) (versão editável em [.docx](docs/Documentacao-Tecnica.docx))
- **Vídeo de demonstração (até 3 min):** https://youtu.be/VR_fC6s7NbY
  
## Estrutura do repositório

```
.
├── README.md
├── wokwi/
│   ├── sketch.ino          código do ESP32
│   ├── diagram.json        circuito (ESP32, DHT22 e 2 potenciômetros)
│   └── libraries.txt       bibliotecas usadas no Wokwi
├── n8n/
│   └── workflow-monitoramento-motor.json   workflow exportado
└── docs/
    ├── Documentacao-Tecnica.pdf
    ├── Documentacao-Tecnica.docx
    └── img/                evidências (prints do Wokwi, MQTT, n8n e e-mails)
```

## Sensores e simulação

| Sensor / componente | Grandeza | Pino do ESP32 |
|---|---|---|
| DHT22 | Temperatura (°C) | GPIO15 |
| Potenciômetro 1 | Vibração simulada (0 a 10 mm/s) | GPIO34 |
| Potenciômetro 2 | Corrente ou carga simulada (0 a 20 A) | GPIO35 |

## Comunicação MQTT

- **Broker:** `broker.hivemq.com` (público), porta `1883`
- **Tópico:** `iot-rec-q4x7/motor01/telemetria`
- **Frequência:** uma mensagem a cada 5 segundos, QoS 0

Exemplo de mensagem:

```json
{
  "motor_id": "MOTOR_01",
  "temperatura": 78.3,
  "vibracao": 8.6,
  "corrente": 17.4,
  "timestamp": "2026-12-03T13:43:43"
}
```

## Workflow no n8n

`MQTT Trigger` → `Code in JavaScript` → `AI Agent` (modelo Mistral) → `Send a message` (Gmail)

O agente avalia cada variável por faixas de referência do protótipo e responde com equipamento, resumo dos valores, avaliação, classificação, possíveis causas e recomendações, sem afirmar que uma falha real foi comprovada.

| Variável | Normal | Atenção | Crítico |
|---|---|---|---|
| Temperatura (°C) | até 60 | 60 a 75 | acima de 75 |
| Vibração (mm/s) | até 4 | 4 a 7 | acima de 7 |
| Corrente (A) | até 12 | 12 a 16 | acima de 16 |

## Como executar

1. Abra o projeto no Wokwi pelo link acima (ou crie um projeto ESP32 e cole os arquivos da pasta `wokwi/`) e inicie a simulação. No Monitor Serial devem aparecer a conexão ao Wi-Fi e ao broker e as linhas `Publicado:`.
2. No n8n, use **Import from File** e escolha `n8n/workflow-monitoramento-motor.json`.
3. Crie as credenciais e selecione cada uma no nó correspondente:
   - **MQTT:** protocolo `mqtt`, host `broker.hivemq.com`, porta `1883`;
   - **Mistral Cloud:** sua chave de API;
   - **Gmail:** OAuth2.
4. No nó **Send a message**, troque `seu-email@exemplo.com` pelo seu e-mail.
5. Clique em **Execute workflow** e, no Wokwi, ajuste os sensores conforme a tabela abaixo. Em poucos segundos o e-mail chega.

> Não publique o workflow enquanto o Wokwi estiver enviando mensagens: seria enviado um e-mail a cada 5 segundos.

## Situações simuladas

| Situação | Temperatura (°C) | Vibração (mm/s) | Corrente (A) | Classificação da IA |
|---|---|---|---|---|
| 1. Normal | 40.0 | 2.5 | 6.5 | Normal |
| 2. Alteração moderada | 60.4 | 4.6 | 14.3 | Atenção |
| 3. Alteração severa | 78.3 | 8.6 | 17.4 | Crítico |

<p>
  <img src="docs/img/wokwi-situacao-3-critico.png" alt="Wokwi na situação 3" width="520"><br>
  <img src="docs/img/email-situacao-3-critico.png" alt="E-mail da situação 3" width="260">
</p>

Todas as evidências estão em [`docs/img`](docs/img) e na documentação técnica.

## Tecnologias

Wokwi, ESP32, C++ (Arduino) com PubSubClient e DHTesp, MQTT (HiveMQ), n8n, Mistral AI e Gmail.

## Limitações

- Broker público e sem autenticação; em produção, usar broker próprio com TLS.
- Vibração e corrente são simuladas, e as faixas de classificação são de referência do protótipo.
- A dashboard de monitoramento (recomendada, não obrigatória) não foi implementada.
