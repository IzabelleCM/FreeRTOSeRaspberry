#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "pico/stdlib.h"
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "hardware/pwm.h"
#include "hardware/clocks.h"
#include "hardware/adc.h"
#include "hardware/i2c.h"
#include "ssd1306.h"

// Variáveis e definições globais
const uint led = 12;
const uint eixoX = 26;  // Pino de leitura do eixo X do joystick (ADC0)
const uint eixoY = 27;  // Pino de leitura do eixo Y do joystick (ADC1)
uint16_t valorX, valorY;  // Variáveis para armazenar os valores do joystick
char posicaoJoy[10] = " "; // Posição inicial do joystick
const uint I2C_SDA = 14;
const uint I2C_SCL = 15;
float temperatura = 0.0f; // Temperatura em graus Celsius

// Buffer de exibição e área de renderização (globais)
uint8_t ssd[ssd1306_buffer_length];
struct render_area frame_area = {
    .start_column = 0,
    .end_column = ssd1306_width - 1,
    .start_page = 0,
    .end_page = ssd1306_n_pages - 1
};

// Mutex para proteger acesso ao display OLED
SemaphoreHandle_t xMutexDisplay;

// Função de inicialização
void setup(void)
{
    stdio_init_all();
    adc_init();  // Inicializa o ADC do RP2040
    gpio_init(led);
    gpio_set_dir(led, GPIO_OUT);
    adc_gpio_init(4);       // Pino de leitura da temperatura interna
    adc_gpio_init(eixoX);   // Eixo X do joystick
    adc_gpio_init(eixoY);   // Eixo Y do joystick

    // Inicializa I2C e pinos para o OLED
    i2c_init(i2c1, ssd1306_i2c_clock * 1000);
    gpio_set_function(I2C_SDA, GPIO_FUNC_I2C);
    gpio_set_function(I2C_SCL, GPIO_FUNC_I2C);
    gpio_pull_up(I2C_SDA);
    gpio_pull_up(I2C_SCL);

    // Inicializa o display OLED
    ssd1306_init();
    calculate_render_area_buffer_length(&frame_area);
    memset(ssd, 0, ssd1306_buffer_length);
    render_on_display(ssd, &frame_area);

    // Configura o ADC para ler a temperatura interna
    adc_set_temp_sensor_enabled(true);

    // Cria o mutex para proteger acesso ao display
    xMutexDisplay = xSemaphoreCreateMutex();
}

// Função para exibir informações no OLED 
void displayOLED()
{
    if (xSemaphoreTake(xMutexDisplay, portMAX_DELAY))
    {
        memset(ssd, 0, ssd1306_buffer_length);

        char tempStr[30];
        char joyStr[30];

        sprintf(tempStr, "Temperatura: %.2f C", temperatura);
        sprintf(joyStr, "Joy: %s", posicaoJoy);

        ssd1306_draw_string(ssd, 0, 10, tempStr);
        ssd1306_draw_string(ssd, 0, 30, joyStr);

        render_on_display(ssd, &frame_area);

        xSemaphoreGive(xMutexDisplay);
    }
}

// Tarefa: Piscar LED 
void vBlinkTask(void *pvParameters)
{
    while (true)
    {
        gpio_put(led, 1);
        vTaskDelay(50 / portTICK_PERIOD_MS);
        gpio_put(led, 0);
        vTaskDelay(950 / portTICK_PERIOD_MS);
    }
}

// Tarefa: Leitura da Temperatura Interna 
void vTemperaturaTask(void *pvParameters)
{
    while (true)
    {
        adc_select_input(4); // Seleciona o canal do sensor interno
        uint16_t leitura_bruta = adc_read();
        const float fator_conversao = 3.3f / (1 << 12);
        float tensao = leitura_bruta * fator_conversao;
        temperatura = 27.0f - (tensao - 0.706f) / 0.001721f;

        displayOLED(); // Atualiza OLED com nova temperatura e posição do joystick
        vTaskDelay(2000 / portTICK_PERIOD_MS);
    }
}

// Tarefa: Leitura do Joystick 
void vJoyTask(void *pvParameters)
{
    while (true)
    {
        adc_select_input(0);  // Canal do eixo X
        valorX = adc_read();
        adc_select_input(1);  // Canal do eixo Y
        valorY = adc_read();

        if (valorY > 2800 && valorX > 1000 && valorX < 3000)
        {
            strcpy(posicaoJoy, "DIREITA");
        }
        else if (valorY < 1200 && valorX > 1000 && valorX < 3000)
        {
            strcpy(posicaoJoy, "ESQUERDA");
        }
        else if (valorX > 2800 && valorY > 1000 && valorY < 3000)
        {
            strcpy(posicaoJoy, "CIMA");
        }
        else if (valorX < 1200 && valorY > 1000 && valorY < 3000)
        {
            strcpy(posicaoJoy, "BAIXO");
        }
        else
        {
            strcpy(posicaoJoy, "");
        }

        displayOLED(); // Atualiza OLED com a nova posição do joystick
        vTaskDelay(100 / portTICK_PERIOD_MS);
    }
}

// Função principal
int main()
{
    setup();

    xTaskCreate(vBlinkTask, "Blink Task", 96, NULL, 1, NULL);
    xTaskCreate(vTemperaturaTask, "Temperatura Task", 160, NULL, 1, NULL);
    xTaskCreate(vJoyTask, "Joystick Task", 160, NULL, 1, NULL);

    vTaskStartScheduler();

    while (true) {}
}