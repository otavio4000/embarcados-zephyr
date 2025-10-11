#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/pwm.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(main, LOG_LEVEL_DBG);

/* Definições dos pinos - ajuste conforme sua placa */
#define LED_PIN_NODE DT_ALIAS(led0)
#define BUTTON_PIN_NODE DT_ALIAS(sw0)
#define PWM_LED_NODE DT_ALIAS(pwm_led0)

/* Verifica se os dispositivos estão disponíveis */
static const struct gpio_dt_spec led = GPIO_DT_SPEC_GET(LED_PIN_NODE, gpios);
static const struct gpio_dt_spec button = GPIO_DT_SPEC_GET(BUTTON_PIN_NODE, gpios);
static const struct pwm_dt_spec pwm_led = PWM_DT_SPEC_GET(PWM_LED_NODE);

/* Variáveis globais */
static bool button_pressed = false;
static volatile uint8_t current_mode = 0; // 0 = digital, 1 = PWM
static bool pwm_active = false;

/* Callback do botão */
void button_pressed_callback(const struct device *dev, struct gpio_callback *cb,
                            uint32_t pins)
{
    button_pressed = true;
}

static struct gpio_callback button_cb_data;

/* Função para configurar GPIOs */
int setup_gpios(void)
{
    int ret;

    /* Configura LED como saída */
    if (!device_is_ready(led.port)) {
        LOG_ERR("Dispositivo LED não está pronto");
        return -1;
    }

    ret = gpio_pin_configure_dt(&led, GPIO_OUTPUT_INACTIVE);
    if (ret < 0) {
        LOG_ERR("Erro ao configurar LED: %d", ret);
        return ret;
    }

    /* Configura botão como entrada */
    if (!device_is_ready(button.port)) {
        LOG_ERR("Dispositivo botão não está pronto");
        return -1;
    }

    ret = gpio_pin_configure_dt(&button, GPIO_INPUT);
    if (ret < 0) {
        LOG_ERR("Erro ao configurar botão: %d", ret);
        return ret;
    }

    /* Configura interrupção do botão */
    ret = gpio_pin_interrupt_configure_dt(&button, GPIO_INT_EDGE_TO_ACTIVE);
    if (ret < 0) {
        LOG_ERR("Erro ao configurar interrupção do botão: %d", ret);
        return ret;
    }

    gpio_init_callback(&button_cb_data, button_pressed_callback, BIT(button.pin));
    gpio_add_callback(button.port, &button_cb_data);

    LOG_INF("GPIOs configurados com sucesso");
    return 0;
}

/* Função para configurar PWM */
int setup_pwm(void)
{
    if (!device_is_ready(pwm_led.dev)) {
        LOG_ERR("Dispositivo PWM não está pronto");
        return -1;
    }

    LOG_INF("PWM configurado com sucesso");
    return 0;
}

/* Função para controle digital do LED */
void led_digital_control(void)
{
    static bool led_state = false;
    
    led_state = !led_state;
    gpio_pin_set_dt(&led, led_state);
    
    LOG_DBG("LED digital: %s", led_state ? "LIGADO" : "DESLIGADO");
}

/* Função para controle PWM do LED (fade in/out) */
void led_pwm_control(void)
{
    static bool fade_direction = true; // true = fade in, false = fade out
    static uint32_t duty_cycle = 0;
    const uint32_t step = 100; // Passo do duty cycle
    const uint32_t max_duty = PWM_USEC(2500); // Máximo duty cycle (ajuste conforme necessário)
    int ret;

    if (fade_direction) {
        // Fade in
        duty_cycle += step;
        if (duty_cycle >= max_duty) {
            duty_cycle = max_duty;
            fade_direction = false;
        }
    } else {
        // Fade out
        duty_cycle -= step;
        if (duty_cycle <= 0) {
            duty_cycle = 0;
            fade_direction = true;
        }
    }

    ret = pwm_set_pulse_dt(&pwm_led, duty_cycle);
    if (ret < 0) {
        LOG_ERR("Erro ao setar PWM: %d", ret);
        return;
    }

    LOG_DBG("PWM duty cycle: %lu", duty_cycle);
}

/* Thread principal */
void main_thread(void)
{
    uint64_t last_digital_time = 0;
    uint64_t last_pwm_time = 0;
    const uint32_t digital_delay_ms = 1000; // 1 segundo para modo digital
    const uint32_t pwm_delay_ms = 10;       // 10ms para modo PWM (fade suave)

    LOG_INF("Sistema iniciado - Modo: Digital");

    while (1) {
        uint64_t current_time = k_uptime_get();

        /* Verifica se botão foi pressionado */
        if (button_pressed) {
            button_pressed = false;
            current_mode = (current_mode + 1) % 2; // Alterna entre 0 e 1
            
            /* Desliga LED digital ao mudar para modo PWM */
            if (current_mode == 1) {
                gpio_pin_set_dt(&led, 0);
                pwm_active = true;
                LOG_INF("Modo alterado para PWM");
            } else {
                /* Para PWM ao mudar para modo digital */
                pwm_set_pulse_dt(&pwm_led, 0);
                pwm_active = false;
                LOG_INF("Modo alterado para Digital");
            }
        }

        /* Executa controle baseado no modo atual */
        if (current_mode == 0) {
            // Modo digital
            if (current_time - last_digital_time >= digital_delay_ms) {
                led_digital_control();
                last_digital_time = current_time;
            }
        } else {
            // Modo PWM
            if (current_time - last_pwm_time >= pwm_delay_ms) {
                led_pwm_control();
                last_pwm_time = current_time;
            }
        }

        k_msleep(5); // Pequeno delay para evitar uso excessivo da CPU
    }
}

/* Função principal */
int main(void)
{
    int ret;

    LOG_INF("Iniciando projeto Controle de Brilho LED");

    /* Configura GPIOs */
    ret = setup_gpios();
    if (ret < 0) {
        LOG_ERR("Falha na configuração GPIOs: %d", ret);
        return ret;
    }

    /* Configura PWM */
    ret = setup_pwm();
    if (ret < 0) {
        LOG_ERR("Falha na configuração PWM: %d", ret);
        return ret;
    }

    /* Inicia thread principal */
    main_thread();

    return 0;
}
