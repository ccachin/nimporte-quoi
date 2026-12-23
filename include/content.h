#pragma once
#include <stdint.h>
#include <string>

enum class Category : uint8_t {
    Proverbe, Philosophie, Actualite, Conseil, Statistique, Erreur,
    Secret, Automatique
};

struct Message {
    Category category;
    std::string title, body, footer;
    uint8_t mood;
};

const char* categoryName(Category c);
class Generator {
    uint32_t state;
    std::string previous;
    uint32_t next();
    Message make(Category c);
public:
    explicit Generator(uint32_t seed = 1) : state(seed ? seed : 1) {}
    void seed(uint32_t value) { state = value ? value : 1; }
    unsigned pick(unsigned n) { return n ? next() % n : 0; }
    Message draw(Category mode = Category::Automatique);
    Message special(const char* title, const char* body,
                    const char* footer, uint8_t mood);
};
