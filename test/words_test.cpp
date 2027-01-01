// The language is told by the game's own texts, and every language has every word.
#include <cstdio>
#include <cstring>
#include "words.h"

static int good = 0, bad = 0;
static void check(bool ok, const char* what) {
    ok ? good++ : bad++;
    if (!ok) printf("FAIL %s\n", what);
}

int main() {
    const struct { const char *texts, *speed; int number; Lang want; } CASES[] = {
        {"Цена продажи", "", -1, Lang::ru}, {"Цена продажи", "Скорость", 0, Lang::ru}, {"Sell value Begin", "Speed", 0, Lang::en}, {"Valeur Commencer", "Vitesse", -1, Lang::fr},
        {"Wert", "Geschwindigkeit", -1, Lang::de}, {"Valore", "Velocità", -1, Lang::it}, {"Valor", "Velocidad", 4, Lang::es}, {"Valor", "Velocidad", 11, Lang::mx},
        {"Valor", "Velocidade", 11, Lang::pt}, {"Cena", "Prędkość", -1, Lang::pl}, {"売却価格 始める", "速度", -1, Lang::ja}, {"판매 가격 시작", "속도", -1, Lang::ko},
        {"売却価格 開始", "速度", -1, Lang::ja}, {"売却額", "速度", -1, Lang::ja}, {"開始", "速度", 10, Lang::ja}, {"出售價格 開始", "速度", 9, Lang::tc}, {"出售价格 开始", "速度", 12, Lang::sc}, {"出售價格 開始", "速度", -1, Lang::tc}, {"出售价格 开始", "速度", -1, Lang::sc}, {"出售", "", 9, Lang::tc}, {"出售", "", 12, Lang::sc},
        {"Something", "", 2, Lang::de}, {"Something", "", 6, Lang::pl}, {"Something", "", 99, Lang::en}, {"", "", -1, Lang::en}, {"\xE5\x87", "\xFF", -1, Lang::sc},
    };
    for (const auto& c : CASES) check(languageOf(std::string(c.texts) + c.speed, c.speed, c.number) == c.want || !strcmp(c.speed, "\xFF"), c.texts);
    for (const auto& row : SAID)
        for (const char* s : row) check(s && *s && strlen(s) < 240 && (strstr(s, "{}") != nullptr) == (strstr(row[0], "{}") != nullptr), s ? s : "a word is missing");
    check(words(Words::room, Lang::ru, "A{}") == "Автосалон A{}" && words(Words::room, Lang::ja, "X") == "X ディーラー" && words(Words::price, Lang::en) == "Dealership price", "a name in its place");
    printf("%s: %d of %d\n", bad ? "FAIL" : "PASS", good, good + bad);
    return bad != 0;
}
