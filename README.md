# Monitor de consumo de energia com BitDogLab

**Primeira vez por aqui?** Comece pelo [COMECE_AQUI.md](COMECE_AQUI.md). Em 15 minutos, com a placa e um cabo USB, você grava o firmware pronto e vê as leituras na tela.

[![firmware](https://github.com/MandyFreire/BitDogLab_Project/actions/workflows/firmware.yml/badge.svg)](https://github.com/MandyFreire/BitDogLab_Project/actions/workflows/firmware.yml)

Firmware em C para a placa educacional **BitDogLab** (Raspberry Pi Pico W) que mede corrente elétrica, estima a
potência e envia os dados pela internet para um painel no **ThingSpeak**, a cada 20 segundos.

## Como funciona

```
 sensor de corrente  ──►  BitDogLab (Pico W)  ──Wi-Fi / HTTP──►  ThingSpeak  ──►  gráficos no navegador
 (ou potenciômetro)       lê o ADC, calcula                      field1 = corrente [A]
                          corrente e potência                    field2 = potência aparente [VA]
```

O firmware tem dois modos de medição, escolhidos em `firmware/main.c`:

| `MODO_SIMULACAO` | Entrada no GPIO26 (ADC0) | Para quê |
|---|---|---|
| `1` (padrão) | potenciômetro ou eixo do joystick da BitDogLab | testar a cadeia inteira sem tocar na rede elétrica; a posição vira uma corrente de 0 a 5 A |
| `0` | sensor de corrente não invasivo tipo SCT-013, com saída em tensão e polarizado em meia escala | medir de verdade; o firmware calcula o valor eficaz (RMS) em cerca de 6 ciclos de 60 Hz |

A potência aparente é estimada como corrente × tensão nominal (127 V, ajustável em `TENSAO_REDE_V`). Sem medir a
tensão, não dá para calcular potência ativa nem fator de potência.

## O que está implementado e o que não está

| Item | Situação |
|---|---|
| Leitura do ADC, modo simulação | implementado |
| Cálculo de RMS para sensor SCT-013 | implementado, **não testado com sensor físico** |
| Wi-Fi do Pico W com reconexão automática | implementado |
| Envio ao ThingSpeak por HTTP, respeitando o limite de 15 s da conta gratuita | implementado |
| LED da placa piscando a cada envio | implementado |
| Compilação automática no GitHub (gera o `.uf2`) | implementado |
| Alertas de consumo elevado, MQTT, aprendizado de máquina | **planejado**, ver [escopo original](docs/escopo-original.md) |

## Montagem

**Modo simulação:** ligue um potenciômetro de 10 kΩ entre 3V3 e GND, com o cursor no GPIO26. Na BitDogLab, um dos
eixos do joystick já está ligado nesse pino.

**Modo sensor (SCT-013 com saída em tensão, ex.: SCT-013-030):** o sensor precisa de um divisor resistivo que
polarize a saída em 1,65 V (meia escala do ADC), com um capacitor de desacoplamento. Ajuste `SCT_AMPERE_POR_VOLT`
ao modelo do sensor. Use apenas sensores de **núcleo aberto, que abraçam o fio sem contato elétrico**; nunca ligue
nada diretamente à rede de 127/220 V.

Esquemático usado nos testes no simulador Wokwi (potenciômetro no lugar do sensor):

![esquemático de teste](https://github.com/user-attachments/assets/ddd0c737-7816-40a5-87a9-9d42c947729a)

## Como compilar e gravar

Pré-requisitos: [Pico SDK](https://github.com/raspberrypi/pico-sdk) 2.3 ou mais novo, CMake e o compilador `arm-none-eabi-gcc`.
O jeito mais simples no Windows é a extensão **Raspberry Pi Pico** do VS Code, que instala tudo.

1. Copie `firmware/secrets.example.h` para `firmware/secrets.h` e preencha a rede Wi-Fi e a **Write API Key** do seu
   canal no ThingSpeak. O `secrets.h` está no `.gitignore` e não vai para o GitHub.
2. Compile:
   ```bash
   cd firmware
   cmake -S . -B build        # com a variável PICO_SDK_PATH apontando para o SDK
   cmake --build build
   ```
3. Segure o botão **BOOTSEL** da Pico W, ligue o cabo USB e arraste `build/monitor_energia.uf2` para o drive que aparece.
4. Abra um monitor serial (115200) para acompanhar as leituras e a resposta do ThingSpeak.

Se não quiser instalar nada, baixe o `.uf2` pronto na aba **Actions** do repositório. Ele vem compilado com as
credenciais de exemplo, então serve só para conferir que grava; para enviar dados, compile com o seu `secrets.h`.

## Configurar o ThingSpeak

1. Crie uma conta gratuita e um canal com dois campos: **Corrente (A)** e **Potência aparente (VA)**.
2. Em **API Keys**, copie a **Write API Key** para o `secrets.h`.
3. A conta gratuita aceita no máximo uma escrita a cada 15 s. O firmware envia a cada 20 s.

## Estrutura

```
firmware/
  main.c               medição, Wi-Fi e envio ao ThingSpeak
  secrets.example.h    modelo do arquivo de credenciais
  lwipopts.h           configuração da pilha TCP/IP (lwIP)
  CMakeLists.txt       projeto para o Pico SDK
docs/escopo-original.md  proposta inicial do projeto, com objetivos e testes planejados
```

## Histórico

- **dez/2026:** firmware refeito. A versão anterior estava configurada para outra placa (ESP32-S3), chamava funções de
  Wi-Fi que não existem no Pico SDK, não compilava e enviava dados a cada 100 ms, bem abaixo do limite do ThingSpeak.
  A chave de API, que estava escrita no código, foi removida; as credenciais agora ficam fora do Git.
- **2025:** primeira versão e proposta do projeto.

## Referências

- [BitDogLab](https://github.com/Fruett/BitDogLab), projeto aberto da Unicamp.
- [Pico SDK](https://github.com/raspberrypi/pico-sdk) e exemplos de Wi-Fi em [pico-examples](https://github.com/raspberrypi/pico-examples).
- [ThingSpeak: limites da conta gratuita](https://thingspeak.mathworks.com/pages/license_faq).

## Autora

Amanda Freire · [LinkedIn](https://www.linkedin.com/in/amandafreireengineer)
