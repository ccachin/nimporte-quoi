#include <Arduino.h>
#include <SPI.h>
#include <GxEPD2_BW.h>
#include <U8g2_for_Adafruit_GFX.h>
#include <vector>
#include <Adafruit_GFX.h>
#include <esp_attr.h>
#include <cstring>
#include "renderer.h"

using EPD = GxEPD2_213_B72;
static GxEPD2_BW<EPD, EPD::HEIGHT> display(EPD(5,17,16,4));
static U8G2_FOR_ADAFRUIT_GFX fonts;

// 128 bits (122 visibles + padding) x 250 lignes = 4000 octets.
// La mémoire RTC ESP32 conserve la dernière image pendant le deep sleep.
static constexpr size_t FRAME_BYTES = EPD::WIDTH * EPD::HEIGHT / 8;
static constexpr uint32_t FRAME_MAGIC = 0x4E514636;
static constexpr bool ENABLE_FAST_REFRESH = true;
static constexpr uint8_t MAX_PARTIAL_REFRESHES = 9;
static constexpr bool DEBUG_REFRESH = false;

RTC_DATA_ATTR static uint8_t previousFrame[FRAME_BYTES];
RTC_DATA_ATTR static uint32_t frameMagic = 0;
RTC_DATA_ATTR static uint32_t frameChecksum = 0;
RTC_DATA_ATTR static uint8_t partialCount = 0;

// Le contrôleur adresse 128 bits par ligne, dont 122 pixels visibles.
// Le canvas doit utiliser la largeur VISIBLE pour la rotation : la largeur
// de son tampon est automatiquement arrondie à 16 octets par ligne.
// Utiliser 128 en logique décalait les pixels de six colonnes sur la dalle.
static_assert(((EPD::WIDTH_VISIBLE + 7) / 8) * EPD::HEIGHT == FRAME_BYTES,
              "Taille du tampon canvas incompatible avec le B72");
static GFXcanvas1 canvas(EPD::WIDTH_VISIBLE, EPD::HEIGHT);

static uint32_t checksum(const uint8_t* buffer) {
    uint32_t h=2166136261u;
    for (size_t i=0; i<FRAME_BYTES; ++i) {
        h ^= buffer[i];
        h *= 16777619u;
    }
    return h;
}

static void pushFrame() {
    const uint8_t* next=canvas.getBuffer();
    if (!next) { frameMagic=0; return; }
    bool known=frameMagic==FRAME_MAGIC &&
               frameChecksum==checksum(previousFrame);
    // Une image parfaitement identique ne nécessite aucune mise à jour.
    if (known && std::memcmp(next,previousFrame,FRAME_BYTES)==0) return;
    bool partial=ENABLE_FAST_REFRESH && known &&
                 partialCount<MAX_PARTIAL_REFRESHES;
    // Si le réveil est interrompu pendant l'affichage, ne pas considérer
    // l'ancien tampon comme valable au prochain démarrage.
    frameMagic=0;
    SPI.begin(18,-1,23,5);
    // initial=false seulement lorsque l'image précédente est connue.
    display.init(0,!partial);
    if (partial) {
        // B72 : reconstituer les deux plans RAM (ancien 0x26, nouveau 0x24).
        display.epd2.writeImageToPrevious(previousFrame,0,0,EPD::WIDTH,EPD::HEIGHT,
                                          false,false,false);
        display.epd2.writeImage(next,0,0,EPD::WIDTH,EPD::HEIGHT,
                                false,false,false);
        display.epd2.refresh(true);
    } else {
        display.epd2.writeImageForFullRefresh(next,0,0,EPD::WIDTH,EPD::HEIGHT,
                                              false,false,false);
        display.epd2.refresh(false);
    }
    display.hibernate();
    SPI.end();
    std::memcpy(previousFrame,next,FRAME_BYTES);
    frameChecksum=checksum(previousFrame);
    partialCount=partial ? partialCount+1 : 0;
    frameMagic=FRAME_MAGIC;
    if (DEBUG_REFRESH) Serial.printf("EPD %s | partiels=%u\n",
                                     partial ? "PARTIEL" : "COMPLET",
                                     unsigned(partialCount));
}

static const uint8_t* const serif[] = {
    u8g2_font_ncenB24_tf, u8g2_font_ncenB18_tf,
    u8g2_font_ncenB14_tf, u8g2_font_ncenB12_tf, u8g2_font_helvB12_tf, u8g2_font_helvR10_tf
};
static const uint8_t* const sans[] = {
    u8g2_font_fub30_tf, u8g2_font_helvB24_tf, u8g2_font_helvB18_tf,
    u8g2_font_helvB14_tf, u8g2_font_helvB12_tf, u8g2_font_helvR10_tf
};
static const uint8_t* const typewriter[] = {
    u8g2_font_courB24_tf, u8g2_font_courB18_tf, u8g2_font_courB14_tf,
    u8g2_font_courB12_tf, u8g2_font_courR10_tf, u8g2_font_helvR10_tf
};
static const uint8_t* const classic[] = {
    u8g2_font_timR24_tf, u8g2_font_timR18_tf,
    u8g2_font_timR14_tf, u8g2_font_timR12_tf, u8g2_font_helvB12_tf, u8g2_font_helvR10_tf
};

static int textWidth(const std::string& s) {
    return fonts.getUTF8Width(s.c_str());
}

static void centered(const std::string& s, int x, int w, int y) {
    fonts.setCursor(x + (w - textWidth(s))/2, y);
    fonts.print(s.c_str());
}

static bool wrap(const std::string& text, int maxWidth,
                 std::vector<std::string>& lines) {
    lines.clear();
    std::string line, word;
    for (size_t pos=0; pos<=text.size(); ++pos) {
        char ch = pos == text.size() ? '\n' : text[pos];
        if (ch != ' ' && ch != '\n') {
            word += ch;
            continue;
        }
        if (!word.empty()) {
            if (textWidth(word) > maxWidth) return false;
            std::string candidate = line.empty() ? word : line + " " + word;
            if (textWidth(candidate) > maxWidth) {
                lines.push_back(line);
                line = word;
            } else {
                line = candidate;
            }
            word.clear();
        }
        if (ch == '\n' && !line.empty()) {
            lines.push_back(line);
            line.clear();
        }
    }
    return !lines.empty();
}

static bool fit(const std::string& text, const uint8_t* const* family,
                int w, int h, std::vector<std::string>& lines,
                const uint8_t*& selected, int& ascent, int& step, int& total) {
    for (int i=0; i<6; ++i) {
        fonts.setFont(family[i]);
        int a = fonts.getFontAscent();
        int lineH = a - fonts.getFontDescent();
        int gap = (i<2) ? 4 : 2;
        if (!wrap(text, w, lines)) continue;
        int all = lines.size()*lineH + (lines.size()-1)*gap;
        if (all <= h) {
            selected = family[i];
            ascent = a;
            step = lineH + gap;
            total = all;
            return true;
        }
    }
    return false;
}

void initDisplay(bool coldStart) {
    if (coldStart) {
        frameMagic=0;
        partialCount=0;
    }
    canvas.setRotation(1);
    fonts.begin(canvas);
    fonts.setFontDirection(0);
    fonts.setFontMode(1);
}

// Stable pseudorandom variation based on text; no impact on generator or button.
static unsigned variation(const std::string& body) {
    uint32_t hash = 2166136261u;
    for (unsigned char c : body) {
        hash ^= c;
        hash *= 16777619u;
    }
    return hash % 4;
}

struct TextLayout {
    std::vector<std::string> lines;
    const uint8_t* font = nullptr;
    int x=0, y=0, w=0, h=0;
    int ascent=0, step=0, total=0;
    bool centered=true;

    bool prepare(const std::string& text, const uint8_t* const* family) {
        return fit(text,family,w,h,lines,font,ascent,step,total);
    }
    void draw() const {
        fonts.setFont(font);
        int baseline = y+(h-total)/2+ascent;
        for (unsigned i=0; i<lines.size(); ++i) {
            int yy=baseline+int(i)*step;
            if (centered) ::centered(lines[i],x,w,yy);
            else {
                fonts.setCursor(x,yy);
                fonts.print(lines[i].c_str());
            }
        }
    }
};

void render(const Message& m) {
    const int w=EPD::HEIGHT, h=EPD::WIDTH_VISIBLE;
    if (!canvas.getBuffer()) { frameMagic=0; return; }
    unsigned variant=variation(m.body);
    const uint8_t* const* family=sans;

    enum class Heading { None, Simple, Rule };
    Heading heading=Heading::Simple;
    bool frame=false, center=true;

    switch (m.category) {
        case Category::Proverbe:
            family = variant==0 ? serif : variant==1 ? sans :
                     variant==2 ? typewriter : classic;
            heading = variant==0 || variant==3 ? Heading::None : Heading::Simple;
            frame = variant==2;
            center = variant!=2;
            break;
        case Category::Philosophie:
            family=variant%2 ? classic : serif;
            heading=variant%2 ? Heading::None : Heading::Simple;
            frame=variant==0;
            center=true;
            break;
        case Category::Actualite:
            family=sans;
            heading=Heading::Rule;
            center=false;
            break;
        case Category::Conseil:
            family=variant%2 ? sans : typewriter;
            heading=variant==3 ? Heading::None : Heading::Simple;
            frame=variant==2;
            break;
        case Category::Statistique:
            family=sans;
            heading=Heading::Simple;
            break;
        case Category::Erreur:
            family=typewriter;
            center=false;
            break;
        case Category::Secret:
            family=variant%2 ? classic : sans;
            heading=Heading::Rule;
            break;
        default:
            break;
    }

    // Réserver une vraie marge pour les capitales accentuées et le
    // décalage physique éventuel du panneau. Utiliser les métriques réelles
    // de la police, et non une ligne de base fixe à y=12.
    const uint8_t* headerFont=u8g2_font_helvB08_tf;
    const int headerTop=7;
    fonts.setFont(headerFont);
    if (textWidth(m.title)>w-16) {
        headerFont=u8g2_font_6x10_tf;
        fonts.setFont(headerFont);
    }
    int headerBaseline=headerTop+fonts.getFontAscent();
    int headerBottom=headerBaseline-fonts.getFontDescent();
    int headerRule=headerBottom+3;
    int margin=frame ? 12 : 8;
    int top=heading==Heading::None ? margin : headerRule+5;
    int bottom=h-margin;

    TextLayout body;
    body.x=margin;
    body.y=top;
    body.w=w-2*margin;
    body.h=bottom-top;
    body.centered=center;

    std::string text=m.body;
    std::string number;
    bool stat=m.category==Category::Statistique;
    if (stat) {
        size_t percent=text.find(" % ");
        if (percent==std::string::npos) stat=false;
        else {
            number=text.substr(0,percent+2);
            text=text.substr(percent+3);
        }
    }

    // On privilégie la taille du corps puis la mise en page du chiffre.
    // Deux compositions : chiffre à gauche ou au-dessus du texte.
    bool side=false, statFit=false;
    int numberX=0, numberW=0, numberY=0, numberH=0;
    const uint8_t* numberFont=u8g2_font_fub35_tf;

    if (stat) {
        for (int attempt=0; attempt<2 && !statFit; ++attempt) {
            side=((variant%2)==0) != (attempt==1);
            body.x=margin; body.y=top;
            body.w=w-2*margin; body.h=bottom-top;
            body.centered=!side;
            if (side) {
                numberFont=u8g2_font_fub30_tf;
                fonts.setFont(numberFont);
                numberW=textWidth(number)+8;
                numberX=margin;
                numberY=top;
                numberH=bottom-top;
                body.x=numberX+numberW+8;
                body.w=w-margin-body.x;
            } else {
                numberFont=u8g2_font_fub35_tf;
                fonts.setFont(numberFont);
                numberW=w-2*margin;
                numberX=margin;
                numberY=top;
                numberH=fonts.getFontAscent()-fonts.getFontDescent()+3;
                body.y=numberY+numberH+3;
                body.h=bottom-body.y;
            }
            fonts.setFont(numberFont);
            statFit=body.w>0 && body.h>0 &&
                textWidth(number)<=numberW &&
                body.prepare(text,family);
        }
        if (!statFit) {
            stat=false;
            text=m.body;
            body.x=margin; body.y=top;
            body.w=w-2*margin; body.h=bottom-top;
            body.centered=true;
        }
    }

    if (!stat && !body.prepare(text,family)) {
        // Les longs messages peuvent prendre toute la surface.
        heading=Heading::None;
        frame=false;
        body.x=8; body.y=6; body.w=w-16; body.h=h-12;
        if (!body.prepare(text,family)) {
            if (!body.prepare("Trop de sagesse pour cet écran.",sans)) {
                frameMagic=0;
                return;
            }
        }
    }

    const uint16_t paper=GxEPD_WHITE;
    const uint16_t ink=GxEPD_BLACK;

    {
        canvas.fillScreen(paper);
        fonts.setBackgroundColor(paper);
        fonts.setForegroundColor(ink);

        if (heading!=Heading::None) {
            fonts.setFont(headerFont);
            if (textWidth(m.title)<=w-16)
                centered(m.title,8,w-16,headerBaseline);

            // Soulignement éditorial pour les actualités et messages secrets,
            // trait discret pour les autres styles. Pas d'aplat noir.
            if (heading==Heading::Rule)
                canvas.drawFastHLine(8,headerRule,w-16,ink);
            else
                canvas.drawFastHLine(w/2-14,headerRule,28,ink);
        }
        if (frame) {
            int fy=heading==Heading::None ? 4 : headerRule+2;
            canvas.drawRect(4,fy,w-8,h-fy-4,ink);
        }
        if (stat) {
            fonts.setFont(numberFont);
            int a=fonts.getFontAscent();
            int fh=a-fonts.getFontDescent();
            centered(number,numberX,numberW,numberY+(numberH-fh)/2+a);
            if (side) canvas.drawFastVLine(body.x-5,top+5,bottom-top-10,ink);
        }
        body.draw();
    }
    pushFrame();
}
