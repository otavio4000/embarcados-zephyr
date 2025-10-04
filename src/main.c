#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(main_app, CONFIG_LOG_DEFAULT_LEVEL);

#define REAL_DELAY_SECONDS 5  // 5 SEGUNDOS REAIS
#define MAX_MESSAGES 20

static volatile uint32_t counter = 0;

int main(void)
{
    LOG_INF("🎯 Hello World - PAUSADO");
    LOG_INF("⏰ 5 segundos REAIS entre mensagens");
    LOG_INF("💡 Use 'Ctrl+C' no TERMINAL DO LINUX (não no QEMU) para parar");
    
    int64_t last_time = k_uptime_get();
    
    while (counter < MAX_MESSAGES) {
        // Calcula tempo atual
        int64_t current_time = k_uptime_get();
        int64_t elapsed = current_time - last_time;
        
        // Só executa a cada 5 segundos REAIS
        if (elapsed >= (REAL_DELAY_SECONDS * 1000)) {
            counter++;
            
            switch(counter % 4) {
                case 0: LOG_INF("⏰ Mensagem %d - 5s real passaram", counter); break;
                case 1: LOG_DBG("⏰ Mensagem %d - 5s real passaram", counter); break;
                case 2: LOG_WRN("⏰ Mensagem %d - 5s real passaram", counter); break;
                case 3: LOG_ERR("⏰ Mensagem %d - 5s real passaram", counter); break;
            }
            
            last_time = current_time;
            
            if (counter % 5 == 0) {
                LOG_INF("📊 Progresso: %d/20 (aguardando 5s...)", counter);
            }
        }
        
        // Pequena pausa para não consumir CPU
        k_msleep(100);
    }
    
    LOG_INF("🎉 CONCLUÍDO! 20 mensagens com intervalos de 5s");
    LOG_INF("🛑 Feche o QEMU com 'Ctrl+A, X'");
    
    while (1) {
        k_msleep(1000);
    }
    
    return 0;
}
