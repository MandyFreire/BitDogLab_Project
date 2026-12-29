# Comece aqui

Primeira vez por aqui? Calma, você não precisa entender o projeto inteiro para ver ele funcionando. São três níveis, e você para no que quiser.

| Nível | Tempo | Precisa de | O que você vê |
|---|---|---|---|
| 1. Gravar o firmware pronto | 15 min | BitDogLab ou Pico W, cabo USB de dados e conta no GitHub | As leituras no monitor serial, ainda sem internet |
| 2. Mandar para a internet | 1 h | O mesmo, mais o VS Code e uma conta no ThingSpeak | Os gráficos de corrente e potência no navegador |
| 3. Medir de verdade | Projeto à parte | Sensor SCT-013 e um divisor resistivo | A corrente real de um aparelho |

Não tem a placa? Leia o [README](README.md) e o [`firmware/main.c`](firmware/main.c), que é curto e comentado.

## Nível 1. Gravar o firmware pronto

Neste nível nada é ligado na tomada. O joystick da BitDogLab faz o papel do sensor.

1. Entre no GitHub, abra a aba [Actions](https://github.com/MandyFreire/BitDogLab_Project/actions/workflows/firmware.yml), clique na execução mais recente com sinal verde e baixe `monitor_energia-uf2`, no fim da página. Descompacte.
2. Segure o botão **BOOTSEL** da placa, conecte o cabo USB e solte. Aparece um drive novo no computador.
3. Arraste o arquivo `monitor_energia.uf2` para esse drive. A placa reinicia sozinha.
4. Abra um monitor serial em 115200. Serve o da Arduino IDE ou o do VS Code.

Aparecem linhas como `Corrente 2.500 A | potência aparente 317.5 VA`. Mexa o joystick e veja o valor mudar na leitura seguinte. A primeira pode demorar, porque a placa tenta o Wi-Fi antes.

**Vai aparecer falha no Wi-Fi, e é o esperado.** O arquivo pronto usa uma rede de exemplo, que não existe na sua casa.

## Nível 2. Mandar para a internet

1. Crie uma conta gratuita no [ThingSpeak](https://thingspeak.mathworks.com/) e um canal com dois campos: **Corrente (A)** e **Potência aparente (VA)**. Em **API Keys**, copie a **Write API Key**.
2. Baixe o projeto. Quem usa Git faz `git clone https://github.com/MandyFreire/BitDogLab_Project.git`. Quem não usa clica em **Code** e depois em **Download ZIP** aqui no GitHub, e descompacta.
3. Instale o [VS Code](https://code.visualstudio.com/) e, dentro dele, a extensão **Raspberry Pi Pico**, que traz o compilador e o SDK.
4. Copie `firmware/secrets.example.h` para `firmware/secrets.h` e preencha a rede, a senha do Wi-Fi e a chave. Esse arquivo fica fora do Git. Não publique.
5. Compile a pasta `firmware` e grave o novo `.uf2` como no nível 1. Os comandos estão em [Como compilar e gravar](README.md#como-compilar-e-gravar).

A cada 20 segundos o LED pisca, o monitor serial mostra `ThingSpeak gravou a entrada` e o gráfico do canal ganha um ponto.

## Nível 3. Medir de verdade

Use apenas sensor de **núcleo aberto, que abraça o fio sem contato elétrico**. Nunca ligue nada diretamente à rede de 127/220 V. A montagem está em [Montagem](README.md#montagem), e o cálculo com o sensor físico ainda não foi testado.

## Deu ruim?

| Sintoma | O que fazer |
|---|---|
| O drive da placa não aparece | O cabo pode ser só de carga. Troque por um de dados e segure o BOOTSEL antes de conectar |
| O monitor serial fica vazio | Confira a porta e a velocidade 115200, e espere a próxima leitura |
| Falha no Wi-Fi com a sua rede | O Pico W só usa redes de 2,4 GHz. Confira também maiúsculas e acentos no `secrets.h` |
| "Envio falhou" | Confira a Write API Key. A conta gratuita aceita uma escrita a cada 15 s |

## Por onde seguir

- [README.md](README.md), com o que está pronto e o que ainda é plano
- [`firmware/main.c`](firmware/main.c), o programa inteiro em um arquivo
- [Escopo original](docs/escopo-original.md), a proposta que deu origem ao projeto
