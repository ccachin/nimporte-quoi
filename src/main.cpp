#include <Arduino.h>
#include <esp_system.h>
#include <esp_sleep.h>
#include <esp32-hal-cpu.h>
#include <driver/gpio.h>
#include <driver/rtc_io.h>
#include <sys/time.h>
#include "button.h"
#include "content.h"
#include "renderer.h"

// Modifier REFRESH_SECONDS pour augmenter l'autonomie.
static constexpr uint32_t REFRESH_SECONDS = 60;
static constexpr bool DEBUG_LOGS = false;
static constexpr int BUTTON_PIN = 39;
static constexpr int ACTIVE_LEVEL = LOW;
static constexpr int LED_OFF_LEVEL = LOW; // GPIO19, LED active à HIGH
static constexpr uint64_t INTERVAL_US = uint64_t(REFRESH_SECONDS)*1000000ULL;
static constexpr uint64_t IDLE_US = 2ULL*60*60*1000000;
static constexpr uint64_t BURST_US = 45ULL*1000000;
static constexpr uint32_t RTC_MAGIC = 0x4E513531;

// Sorties laissées à un niveau défini pendant la veille.
// CS et RESET au repos haut; horloge, MOSI, DC à zéro.
struct Output { gpio_num_t pin; int level; };
static const Output outputs[] = {
    {GPIO_NUM_19, LED_OFF_LEVEL},
    {GPIO_NUM_5, 1}, {GPIO_NUM_16, 1},
    {GPIO_NUM_18, 0}, {GPIO_NUM_23, 0}, {GPIO_NUM_17, 0}
};

struct Persistent {
    uint32_t magic;
    uint32_t entropy;
    uint32_t lastHash;
    uint64_t deadline;
    uint64_t lastInteraction;
    uint64_t burstStart;
    uint8_t mode;
    uint8_t burstCount;
    bool idleShown;
    bool waitingRelease;
};
RTC_DATA_ATTR static Persistent saved = {};
static Generator generator;
static Button button;

static bool active() { return digitalRead(BUTTON_PIN) == ACTIVE_LEVEL; }
static uint64_t clockUs() {
    // Horloge système basée sur le RTC ESP32, conservée en deep sleep.
    struct timeval tv;
    gettimeofday(&tv, nullptr);
    // Évite de convertir un timestamp système négatif en durée géante.
    if (tv.tv_sec < 0) return 0;
    return uint64_t(tv.tv_sec)*1000000ULL + uint64_t(tv.tv_usec);
}

static uint32_t fingerprint(const std::string& s) {
    uint32_t h=2166136261u;
    for (unsigned char c : s) {
        h ^= c;
        h *= 16777619u;
    }
    return h;
}

static Category mode() { return static_cast<Category>(saved.mode); }

static Message uniqueMessage(Category c = Category::Automatique) {
    Message m = generator.draw(c);
    for (int i=0; i<20 && fingerprint(m.body)==saved.lastHash; ++i)
        m=generator.draw(c);
    return m;
}

// Les GPIO peuvent rester verrouillés par le deep sleep.
// Configurer le niveau voulu avant de lever le verrou évite un flash de LED.
static void unlockOutputs() {
    for (const auto& o : outputs) {
        gpio_set_level(o.pin, o.level);
        gpio_set_direction(o.pin, GPIO_MODE_OUTPUT);
        gpio_hold_dis(o.pin);
    }
    gpio_deep_sleep_hold_dis();
}

static void lockOutputs() {
    for (const auto& o : outputs) {
        gpio_set_level(o.pin, o.level);
        gpio_set_direction(o.pin, GPIO_MODE_OUTPUT);
        gpio_hold_en(o.pin);
    }
    gpio_deep_sleep_hold_en();
}

// Une sortie de veille due au bouton est comptabilisée même si le
// doigt a déjà été retiré. Les réveils périodiques évitent ce délai.
static Gesture readWakeGesture() {
    uint32_t started = millis();
    button.wakePress(active(), started);
    while (uint32_t(millis()-started) < 1800) {
        Gesture g=button.update(active(),millis());
        if (g!=Gesture::None) return g;
        delay(5);
    }
    return active() ? Gesture::Long : Gesture::Single;
}

static Message onGesture(Gesture g, uint64_t now) {
    saved.lastInteraction=now;
    saved.idleShown=false;
    if (g==Gesture::Long) {
        saved.burstCount=0;
        Category next = mode()==Category::Automatique ? Category::Proverbe :
            mode()==Category::Erreur ? Category::Automatique :
            static_cast<Category>(saved.mode+1);
        saved.mode=static_cast<uint8_t>(next);
        if (next==Category::Automatique)
            return generator.special("MODE AUTOMATIQUE","Le hasard reprend le contrôle.",
                                     "Toutes les catégories",1);
        return uniqueMessage(next);
    }
    if (g==Gesture::Triple) {
        saved.burstCount=0;
        return uniqueMessage(Category::Secret);
    }
    if (g==Gesture::Double) {
        saved.burstCount=0;
        return uniqueMessage(Category::Proverbe);
    }
    if (!saved.burstCount || now<saved.burstStart || now-saved.burstStart>BURST_US) {
        saved.burstStart=now;
        saved.burstCount=0;
    }
    if (++saved.burstCount>=8) {
        saved.burstCount=0;
        return generator.special("SURCHAUFFE SOCIALE",
            "Tu n'as vraiment rien d'autre à faire ?",
            "Laisse donc ce bouton tranquille.",0);
    }
    return uniqueMessage(mode());
}

static Message onTimer(uint64_t now) {
    if (!saved.idleShown && now>=saved.lastInteraction &&
            now-saved.lastInteraction>=IDLE_US) {
        saved.idleShown=true;
        return generator.special("SIGNAL DE VIE","Ah. Tu m'avais oublié.",
                                 "Je vais très bien, merci.",0);
    }
    return uniqueMessage(mode());
}

static void sleepUntilDeadline() {
    // Si le bouton est encore enfoncé, attendre son relâchement en
    // deep sleep (et non CPU éveillé ou boucle de réveils immédiats).
    saved.waitingRelease = active();
    bool wakeOnHigh = saved.waitingRelease ?
                      ACTIVE_LEVEL==LOW : ACTIVE_LEVEL==HIGH;
    esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL);
    esp_err_t ext=esp_sleep_enable_ext1_wakeup(1ULL<<BUTTON_PIN,
        wakeOnHigh ? ESP_EXT1_WAKEUP_ANY_HIGH : ESP_EXT1_WAKEUP_ALL_LOW);
    // EXT1 et résistance externe : RTC_PERIPH peut rester en AUTO.
    uint64_t now=clockUs();
    uint64_t remaining=saved.deadline>now ? saved.deadline-now : 1000000ULL;
    // Sécurité si l'horloge RTC a été réinitialisée.
    if (remaining>INTERVAL_US) remaining=INTERVAL_US;
    esp_err_t timer=esp_sleep_enable_timer_wakeup(remaining);
    if (DEBUG_LOGS) {
        Serial.printf("Veille : %llu ms | EXT1=%d timer=%d | release=%d\n",
            (unsigned long long)(remaining/1000),int(ext),int(timer),
            int(saved.waitingRelease));
        Serial.flush();
    }
    lockOutputs();
    // Le timer est la source de secours si EXT1 n'a pas été armé.
    if (timer!=ESP_OK) {
        delay(1000);
        esp_restart();
    }
    esp_deep_sleep_start();
}

void setup() {
    const esp_sleep_wakeup_cause_t cause=esp_sleep_get_wakeup_cause();
    // GPIO39 était un RTC GPIO, le remettre en entrée numérique.
    rtc_gpio_deinit(GPIO_NUM_39);
    pinMode(BUTTON_PIN, INPUT);
    unlockOutputs();
    setCpuFrequencyMhz(80);
    if (DEBUG_LOGS) Serial.begin(115200);

    uint64_t now=clockUs();
    bool cold = cause==ESP_SLEEP_WAKEUP_UNDEFINED ||
                saved.magic!=RTC_MAGIC;
    if (cold) {
        saved={};
        saved.magic=RTC_MAGIC;
        saved.mode=static_cast<uint8_t>(Category::Automatique);
        saved.lastInteraction=now;
        saved.entropy=esp_random();
    }

    // Ne jamais répéter la même phrase au réveil : empreinte conservée.
    saved.entropy ^= esp_random() ^ uint32_t(now) ^ uint32_t(now>>32);
    if (!saved.entropy) saved.entropy=0x9E3779B9u;
    generator.seed(saved.entropy);
    // Faire évoluer la graine conservée même au réveil d'un relâchement.
    saved.entropy ^= saved.entropy<<13;
    saved.entropy ^= saved.entropy>>17;
    saved.entropy ^= saved.entropy<<5;

    // Réveil sur relâchement : réarmer seulement, sans allumer la dalle.
    if (!cold && cause==ESP_SLEEP_WAKEUP_EXT1 && saved.waitingRelease &&
        now<saved.deadline && saved.deadline-now<=INTERVAL_US) {
        sleepUntilDeadline();
        return;
    }

    bool buttonWake=!cold &&
        ((cause==ESP_SLEEP_WAKEUP_EXT1 && !saved.waitingRelease) ||
          (active() && !saved.waitingRelease));

    Message m = buttonWake ? onGesture(readWakeGesture(),clockUs()) :
                cold ? uniqueMessage(mode()) : onTimer(now);

    if (DEBUG_LOGS) {
        Serial.printf("N'importe Quoi v0.5.1 | cause=%d | %s\n",
                      int(cause),m.body.c_str());
    }

    // Nouveau cycle de 60 secondes, temps de rafraîchissement compris.
    saved.deadline=clockUs()+INTERVAL_US;
    initDisplay(cold);
    render(m);
    saved.lastHash=fingerprint(m.body);
    // render() envoie la dalle en hibernation, SPI plus nécessaire.
    sleepUntilDeadline();
}

// setup() ne retourne pas en fonctionnement normal.
void loop() { delay(1000); }
