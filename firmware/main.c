// Monitor de consumo de energia com BitDogLab (Raspberry Pi Pico W)
//
// Lê a corrente no ADC0 (GPIO26), calcula a potência aparente e envia os dois
// valores ao ThingSpeak por HTTP a cada 20 s, pelo Wi-Fi do Pico W.
//
// Dois modos de medição (ver MODO_SIMULACAO abaixo):
//   1 = simulação: um potenciômetro (ou o eixo do joystick da BitDogLab) no ADC0
//       representa a corrente de 0 a CORRENTE_MAX_SIM_A. Serve para testar a
//       cadeia inteira sem mexer em rede elétrica.
//   0 = sensor de corrente não invasivo tipo SCT-013 (saída em tensão), com
//       polarização em meia escala. O firmware calcula o valor RMS.
//
// Credenciais ficam em secrets.h (não vai para o Git). Copie secrets.example.h.

#include <stdio.h>
#include <string.h>
#include <math.h>

#include "pico/stdlib.h"
#include "pico/cyw43_arch.h"
#include "hardware/adc.h"
#include "lwip/apps/http_client.h"

#include "secrets.h"   // WIFI_SSID, WIFI_PASSWORD, THINGSPEAK_WRITE_KEY

// ---------------- configuração ----------------
#define MODO_SIMULACAO       1        // 1 = potenciômetro/joystick; 0 = SCT-013
#define PINO_SENSOR          26       // ADC0
#define CANAL_ADC            0
#define INTERVALO_ENVIO_MS   20000    // ThingSpeak gratuito aceita no máximo 1 escrita a cada 15 s
#define TENSAO_REDE_V        127.0f   // tensão nominal usada para estimar a potência
#define CORRENTE_MAX_SIM_A   5.0f     // fundo de escala no modo simulação
#define SCT_AMPERE_POR_VOLT  30.0f    // SCT-013-030: 30 A eficazes -> 1 V eficaz
#define AMOSTRAS_RMS         2000     // ~100 ms de amostragem: cerca de 6 ciclos de 60 Hz
#define VREF_ADC             3.3f
#define ESCALA_ADC           4095.0f

#define THINGSPEAK_HOST      "api.thingspeak.com"

// ---------------- medição ----------------
static float ler_corrente_a(void) {
#if MODO_SIMULACAO
    // média de 32 leituras para tirar ruído do potenciômetro
    uint32_t soma = 0;
    for (int i = 0; i < 32; i++) soma += adc_read();
    return (soma / 32.0f) / ESCALA_ADC * CORRENTE_MAX_SIM_A;
#else
    // RMS com remoção do nível DC (o sensor é polarizado em meia escala)
    static uint16_t amostras[AMOSTRAS_RMS];
    float media = 0.0f;
    for (int i = 0; i < AMOSTRAS_RMS; i++) {
        amostras[i] = adc_read();
        media += amostras[i];
        sleep_us(48);
    }
    media /= AMOSTRAS_RMS;
    float soma_quad = 0.0f;
    for (int i = 0; i < AMOSTRAS_RMS; i++) {
        float v = (amostras[i] - media) * VREF_ADC / ESCALA_ADC;
        soma_quad += v * v;
    }
    float v_rms = sqrtf(soma_quad / AMOSTRAS_RMS);
    return v_rms * SCT_AMPERE_POR_VOLT;
#endif
}

// ---------------- LED de status (LED da placa Pico W) ----------------
static void led(bool ligado) { cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN, ligado); }

// ---------------- Wi-Fi ----------------
static bool wifi_conectado(void) {
    return cyw43_tcpip_link_status(&cyw43_state, CYW43_ITF_STA) == CYW43_LINK_UP;   // associado e com IP
}

static bool conectar_wifi(void) {
    printf("Conectando a %s...\n", WIFI_SSID);
    int r = cyw43_arch_wifi_connect_timeout_ms(WIFI_SSID, WIFI_PASSWORD,
                                               CYW43_AUTH_WPA2_AES_PSK, 30000);
    printf(r == 0 ? "Wi-Fi conectado.\n" : "Falha no Wi-Fi (%d).\n", r);
    return r == 0;
}

// ---------------- envio ao ThingSpeak ----------------
static volatile bool envio_em_andamento = false;
static char resposta[32];

// corpo da resposta: número da entrada gravada, ou "0" se o ThingSpeak recusou
static err_t ao_receber(void *arg, struct altcp_pcb *conn, struct pbuf *p, err_t err) {
    (void)arg;
    if (p) {
        size_t n = p->tot_len < sizeof(resposta) - 1 ? p->tot_len : sizeof(resposta) - 1;
        pbuf_copy_partial(p, resposta, n, 0);
        resposta[n] = '\0';
        altcp_recved(conn, p->tot_len);
        pbuf_free(p);
    }
    return ERR_OK;
}

static void ao_terminar(void *arg, httpc_result_t resultado, u32_t tamanho, u32_t status_http, err_t err) {
    (void)arg; (void)tamanho; (void)err;
    if (resultado == HTTPC_RESULT_OK && status_http == 200 && strcmp(resposta, "0") != 0)
        printf("ThingSpeak gravou a entrada %s\n", resposta);
    else
        printf("Envio falhou (resultado %d, HTTP %lu, resposta '%s')\n",
               (int)resultado, (unsigned long)status_http, resposta);
    envio_em_andamento = false;
}

static void enviar_thingspeak(float corrente_a, float potencia_va) {
    static char uri[160];
    static httpc_connection_t ajustes;
    httpc_state_t *conexao;

    snprintf(uri, sizeof(uri), "/update?api_key=%s&field1=%.3f&field2=%.1f",
             THINGSPEAK_WRITE_KEY, corrente_a, potencia_va);
    memset(&ajustes, 0, sizeof(ajustes));
    ajustes.result_fn = ao_terminar;
    resposta[0] = '\0';
    envio_em_andamento = true;

    cyw43_arch_lwip_begin();
    err_t e = httpc_get_file_dns(THINGSPEAK_HOST, 80, uri, &ajustes, ao_receber, NULL, &conexao);
    cyw43_arch_lwip_end();

    if (e != ERR_OK) {
        printf("Não foi possível iniciar o envio (%d)\n", e);
        envio_em_andamento = false;
    }
}

// ---------------- programa principal ----------------
int main(void) {
    stdio_init_all();
    adc_init();
    adc_gpio_init(PINO_SENSOR);
    adc_select_input(CANAL_ADC);

    if (cyw43_arch_init()) {
        printf("Falha ao iniciar o chip de Wi-Fi.\n");
        return 1;
    }
    cyw43_arch_enable_sta_mode();
    conectar_wifi();

    absolute_time_t proximo_envio = get_absolute_time();
    while (true) {
        if (time_reached(proximo_envio) && !envio_em_andamento) {
            proximo_envio = make_timeout_time_ms(INTERVALO_ENVIO_MS);

            float i_a = ler_corrente_a();
            float s_va = i_a * TENSAO_REDE_V;
            printf("Corrente %.3f A | potência aparente %.1f VA\n", i_a, s_va);

            if (!wifi_conectado()) conectar_wifi();
            if (wifi_conectado()) {
                led(true);
                enviar_thingspeak(i_a, s_va);
            }
        }
        if (!envio_em_andamento) led(false);
        sleep_ms(50);
    }
}
