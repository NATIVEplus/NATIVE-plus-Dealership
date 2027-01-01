// What the mod says while it is played, in each of the game's languages, and how the language is told: by what the game itself calls
// a few things, for its own number of the language is not proven. No game in here. The card's words are in bake/words.json.
#pragma once
#include <cstdint>
#include <string>

enum class Lang { ru, en, fr, de, it, es, mx, pt, pl, ja, ko, tc, sc };
constexpr int LANGS = 13;
constexpr const char* LANG_CODES[LANGS] = {"ru", "en", "fr", "de", "it", "es", "mx", "pt", "pl", "ja", "ko", "tc", "sc"};

enum class Words { closed, waiting, stuck, noMoney, noPlace, notPaid, unsure, givenBack, notGivenBack, noScript, registered, notDone, half, wait, away, broken, wrongGame, price, onMap, room };
constexpr const char* SAID[][LANGS] = {
    {  // closed
        "Автосалон закрыт: не удаётся понять, идёт ли миссия",
        "Dealership closed: can't tell whether a mission is on",
        "Concession fermée : impossible de savoir si une mission est en cours",
        "Autohaus geschlossen: Es ist unklar, ob eine Mission läuft",
        "Concessionaria chiusa: impossibile capire se è in corso una missione",
        "Concesionario cerrado: no se sabe si hay una misión en curso",
        "Concesionaria cerrada: no se sabe si hay una misión en curso",
        "Concessionária fechada: não dá para saber se há uma missão em andamento",
        "Salon zamknięty: nie wiadomo, czy trwa misja",
        "ディーラーは閉店中です。ミッション中かどうか確認できません",
        "대리점 이용 불가: 임무 진행 여부를 확인할 수 없습니다",
        "車行已關閉：無法確認是否正在進行任務",
        "车行已关闭：无法确认是否正在进行任务",
    },
    {  // waiting
        "Машина ждёт вас у дороги. Она отмечена на карте.",
        "Your car is waiting by the road. It is marked on the map.",
        "Votre véhicule vous attend au bord de la route. Il est indiqué sur la carte.",
        "Dein Fahrzeug steht an der Straße. Es ist auf der Karte markiert.",
        "Il tuo veicolo ti aspetta a bordo strada. È segnato sulla mappa.",
        "Tu vehículo te espera junto a la carretera. Está marcado en el mapa.",
        "Tu vehículo te espera junto a la calle. Está marcado en el mapa.",
        "Seu veículo está esperando na beira da rua. Ele está marcado no mapa.",
        "Twój pojazd czeka przy drodze. Jest zaznaczony na mapie.",
        "車両は道路脇に停めてあります。マップに表示されています。",
        "차량이 도로 옆에 있습니다. 지도에 표시되어 있습니다.",
        "您的車輛停在路邊，已標示在地圖上。",
        "您的车辆停在路边，已标记在地图上。",
    },
    {  // stuck
        "Машину не удалось перенести к дороге. Она осталась на прежнем месте.",
        "The car could not be brought to the road. It is still where it was.",
        "Impossible d'amener le véhicule sur la route. Il est resté à sa place.",
        "Das Fahrzeug konnte nicht zur Straße gebracht werden. Es steht noch am selben Platz.",
        "Impossibile portare il veicolo in strada. È rimasto dov'era.",
        "No se ha podido llevar el vehículo a la carretera. Sigue donde estaba.",
        "No se pudo llevar el vehículo a la calle. Sigue donde estaba.",
        "Não foi possível levar o veículo até a rua. Ele continua onde estava.",
        "Nie udało się przenieść pojazdu na drogę. Stoi tam, gdzie stał.",
        "車両を道路に移動できませんでした。元の場所に残っています。",
        "차량을 도로로 옮길 수 없습니다. 원래 자리에 그대로 있습니다.",
        "無法將車輛移到路邊，車輛仍在原處。",
        "无法将车辆移到路边，车辆仍在原处。",
    },
    {  // noMoney
        "Не хватает денег. Ничего не списано.",
        "Not enough money. Nothing was charged.",
        "Fonds insuffisants. Rien n'a été débité.",
        "Nicht genug Geld. Es wurde nichts abgebucht.",
        "Denaro insufficiente. Non è stato addebitato nulla.",
        "No tienes suficiente dinero. No se ha cobrado nada.",
        "No tienes suficiente dinero. No se cobró nada.",
        "Dinheiro insuficiente. Nada foi cobrado.",
        "Za mało pieniędzy. Nic nie pobrano.",
        "お金が足りません。請求はされていません。",
        "돈이 부족합니다. 청구된 금액은 없습니다.",
        "金錢不足。未扣款。",
        "资金不足。未扣款。",
    },
    {  // noPlace
        "На дороге рядом нет места для машины. Ничего не списано.",
        "No free spot for the car on the road nearby. Nothing was charged.",
        "Pas de place pour le véhicule sur la route à proximité. Rien n'a été débité.",
        "Kein Platz für das Fahrzeug an der Straße. Es wurde nichts abgebucht.",
        "Non c'è posto per il veicolo in strada. Non è stato addebitato nulla.",
        "No hay sitio para el vehículo en la carretera. No se ha cobrado nada.",
        "No hay lugar para el vehículo en la calle. No se cobró nada.",
        "Não há espaço para o veículo na rua. Nada foi cobrado.",
        "Na drodze nie ma miejsca na pojazd. Nic nie pobrano.",
        "近くの道路に車両を置く場所がありません。請求はされていません。",
        "근처 도로에 차량을 둘 자리가 없습니다. 청구된 금액은 없습니다.",
        "附近路邊沒有停放車輛的空位。未扣款。",
        "附近路边没有停放车辆的空位。未扣款。",
    },
    {  // notPaid
        "Оплата не прошла. Ничего не списано.",
        "The payment failed. Nothing was charged.",
        "Le paiement a échoué. Rien n'a été débité.",
        "Die Zahlung ist fehlgeschlagen. Es wurde nichts abgebucht.",
        "Pagamento non riuscito. Non è stato addebitato nulla.",
        "El pago ha fallado. No se ha cobrado nada.",
        "El pago falló. No se cobró nada.",
        "O pagamento falhou. Nada foi cobrado.",
        "Płatność nie powiodła się. Nic nie pobrano.",
        "支払いに失敗しました。請求はされていません。",
        "결제에 실패했습니다. 청구된 금액은 없습니다.",
        "付款失敗。未扣款。",
        "付款失败。未扣款。",
    },
    {  // unsure
        "Оплата не подтвердилась. Проверьте счёт.",
        "The payment could not be confirmed. Check your balance.",
        "Le paiement n'a pas pu être confirmé. Vérifiez votre solde.",
        "Die Zahlung konnte nicht bestätigt werden. Prüfe dein Guthaben.",
        "Impossibile confermare il pagamento. Controlla il saldo.",
        "No se ha podido confirmar el pago. Comprueba tu saldo.",
        "No se pudo confirmar el pago. Revisa tu saldo.",
        "Não foi possível confirmar o pagamento. Confira seu saldo.",
        "Nie udało się potwierdzić płatności. Sprawdź saldo.",
        "支払いを確認できませんでした。残高を確認してください。",
        "결제를 확인할 수 없습니다. 잔액을 확인하세요.",
        "無法確認付款。請查看餘額。",
        "无法确认付款。请查看余额。",
    },
    {  // givenBack
        "Машина пропала. Деньги возвращены.",
        "The car is gone. Your money was returned.",
        "Le véhicule a disparu. Votre argent a été rendu.",
        "Das Fahrzeug ist weg. Dein Geld wurde zurückerstattet.",
        "Il veicolo è sparito. Il denaro è stato restituito.",
        "El vehículo ha desaparecido. Se te ha devuelto el dinero.",
        "El vehículo desapareció. Se te devolvió el dinero.",
        "O veículo sumiu. Seu dinheiro foi devolvido.",
        "Pojazd zniknął. Pieniądze zwrócono.",
        "車両がなくなりました。代金は返金されました。",
        "차량이 사라졌습니다. 돈이 환불되었습니다.",
        "車輛不見了。款項已退還。",
        "车辆不见了。款项已退还。",
    },
    {  // notGivenBack
        "Покупка сорвалась, а деньги вернуть не удалось. Загрузите сохранение.",
        "The purchase failed and the money could not be returned. Load a save.",
        "L'achat a échoué et l'argent n'a pas pu être rendu. Chargez une sauvegarde.",
        "Der Kauf ist fehlgeschlagen und das Geld konnte nicht erstattet werden. Lade einen Spielstand.",
        "Acquisto non riuscito e denaro non restituito. Carica un salvataggio.",
        "La compra ha fallado y no se ha podido devolver el dinero. Carga una partida.",
        "La compra falló y no se pudo devolver el dinero. Carga una partida.",
        "A compra falhou e o dinheiro não pôde ser devolvido. Carregue um jogo salvo.",
        "Zakup się nie powiódł, a pieniędzy nie udało się zwrócić. Wczytaj zapis gry.",
        "購入に失敗し、返金もできませんでした。セーブデータをロードしてください。",
        "구매에 실패했고 돈을 환불할 수 없습니다. 저장된 게임을 불러오세요.",
        "購買失敗，且無法退款。請載入存檔。",
        "购买失败，且无法退款。请载入存档。",
    },
    {  // noScript
        "Автосалон: не отвечает скрипт dealership_inspect. Нужен VISE.",
        "Dealership: the script dealership_inspect does not answer. It needs VISE.",
        "Concession : le script dealership_inspect ne répond pas. VISE est nécessaire.",
        "Autohaus: Das Skript dealership_inspect antwortet nicht. VISE wird benötigt.",
        "Concessionaria: lo script dealership_inspect non risponde. Serve VISE.",
        "Concesionario: el script dealership_inspect no responde. Se necesita VISE.",
        "Concesionaria: el script dealership_inspect no responde. Se necesita VISE.",
        "Concessionária: o script dealership_inspect não responde. É preciso ter o VISE.",
        "Salon: skrypt dealership_inspect nie odpowiada. Wymagany jest VISE.",
        "ディーラー：スクリプト dealership_inspect が応答しません。VISE が必要です。",
        "대리점: dealership_inspect 스크립트가 응답하지 않습니다. VISE가 필요합니다.",
        "車行：指令碼 dealership_inspect 沒有回應。需要 VISE。",
        "车行：脚本 dealership_inspect 没有响应。需要 VISE。",
    },
    {  // registered
        "Машина зарегистрирована. Её можно заказать в Scooter Bros.",
        "The car is registered. You can order it in Scooter Bros.",
        "Le véhicule est immatriculé. Vous pouvez le commander chez Scooter Bros.",
        "Das Fahrzeug ist zugelassen. Du kannst es bei Scooter Bros. bestellen.",
        "Il veicolo è immatricolato. Puoi richiederlo a Scooter Bros.",
        "El vehículo está matriculado. Puedes pedirlo en Scooter Bros.",
        "El vehículo está registrado. Puedes pedirlo en Scooter Bros.",
        "O veículo está registrado. Você pode pedi-lo na Scooter Bros.",
        "Pojazd jest zarejestrowany. Możesz go zamówić w Scooter Bros.",
        "車両が登録されました。Scooter Bros で呼び出せます。",
        "차량이 등록되었습니다. Scooter Bros에서 부를 수 있습니다.",
        "車輛已登記。您可以透過 Scooter Bros 叫車。",
        "车辆已登记。您可以通过 Scooter Bros 叫车。",
    },
    {  // notDone
        "Салон не смог зарегистрировать машину. Попробуйте в мастерской.",
        "The dealership could not register the car. Try a workshop.",
        "La concession n'a pas pu immatriculer le véhicule. Essayez dans un garage.",
        "Das Autohaus konnte das Fahrzeug nicht zulassen. Versuch es in einer Werkstatt.",
        "La concessionaria non è riuscita a immatricolare il veicolo. Prova in un'officina.",
        "El concesionario no ha podido matricular el vehículo. Prueba en un taller.",
        "La concesionaria no pudo registrar el vehículo. Prueba en un taller.",
        "A concessionária não conseguiu registrar o veículo. Tente em uma oficina.",
        "Salon nie mógł zarejestrować pojazdu. Spróbuj w warsztacie.",
        "ディーラーで車両を登録できませんでした。整備工場で試してください。",
        "대리점에서 차량을 등록하지 못했습니다. 정비소에서 시도하세요.",
        "車行無法登記這輛車。請到修車廠試試。",
        "车行无法登记这辆车。请到修车厂试试。",
    },
    {  // half
        "Регистрация сорвалась. Не сохраняйтесь, загрузите последнее сохранение. До этого игра сама не сохраняется.",
        "The registration failed. Don't save, load your last save. Until then the game doesn't save by itself.",
        "L'immatriculation a échoué. Ne sauvegardez pas, chargez votre dernière sauvegarde. D'ici là, pas de sauvegarde automatique.",
        "Die Zulassung ist fehlgeschlagen. Nicht speichern, lade den letzten Spielstand. Bis dahin speichert das Spiel nicht automatisch.",
        "Immatricolazione non riuscita. Non salvare, carica l'ultimo salvataggio. Fino ad allora il gioco non salva da solo.",
        "La matriculación ha fallado. No guardes, carga la última partida guardada. Hasta entonces el juego no guarda solo.",
        "El registro falló. No guardes, carga la última partida guardada. Hasta entonces el juego no guarda solo.",
        "O registro falhou. Não salve, carregue o último jogo salvo. Até lá o jogo não salva sozinho.",
        "Rejestracja się nie powiodła. Nie zapisuj, wczytaj ostatni zapis. Do tego czasu gra nie zapisuje się sama.",
        "登録に失敗しました。セーブせず、最後のセーブデータをロードしてください。それまでオートセーブは行われません。",
        "등록에 실패했습니다. 저장하지 말고 마지막 저장을 불러오세요. 그때까지 자동 저장되지 않습니다.",
        "登記失敗。請勿存檔，並載入最近一次的存檔。在此之前遊戲不會自動存檔。",
        "登记失败。请勿存档，并载入最近一次的存档。在此之前游戏不会自动存档。",
    },
    {  // wait
        "Машина ещё регистрируется. Пока не сохраняйтесь.",
        "The car is still being registered. Don't save yet.",
        "Immatriculation en cours. Ne sauvegardez pas encore.",
        "Das Fahrzeug wird noch zugelassen. Noch nicht speichern.",
        "Il veicolo è ancora in fase di immatricolazione. Non salvare ancora.",
        "El vehículo aún se está matriculando. No guardes todavía.",
        "El vehículo aún se está registrando. No guardes todavía.",
        "O veículo ainda está sendo registrado. Não salve ainda.",
        "Pojazd jest jeszcze rejestrowany. Na razie nie zapisuj.",
        "車両を登録中です。まだセーブしないでください。",
        "차량을 아직 등록하는 중입니다. 아직 저장하지 마세요.",
        "車輛仍在登記中。請先不要存檔。",
        "车辆仍在登记中。请先不要存档。",
    },
    {  // away
        "Вернитесь к прежнему персонажу, чтобы закончить регистрацию машины. До этого не сохраняйтесь: сама игра пока не сохраняется.",
        "Switch back to the character you were playing to finish registering the car. Don't save until then: the game doesn't save by itself for now.",
        "Revenez au personnage précédent pour terminer l'immatriculation. Ne sauvegardez pas avant : pas de sauvegarde automatique pour l'instant.",
        "Wechsle zurück zur vorherigen Figur, um die Zulassung abzuschließen. Bis dahin nicht speichern: Das Spiel speichert gerade nicht automatisch.",
        "Torna al personaggio precedente per completare l'immatricolazione. Non salvare prima: per ora il gioco non salva da solo.",
        "Vuelve al personaje anterior para terminar la matriculación. No guardes hasta entonces: por ahora el juego no guarda solo.",
        "Vuelve al personaje anterior para terminar el registro. No guardes hasta entonces: por ahora el juego no guarda solo.",
        "Volte para o personagem anterior para concluir o registro. Não salve até lá: por enquanto o jogo não salva sozinho.",
        "Wróć do poprzedniej postaci, aby dokończyć rejestrację. Do tego czasu nie zapisuj: gra na razie nie zapisuje się sama.",
        "登録を完了するには元のキャラクターに切り替えてください。それまでセーブしないでください。現在オートセーブは行われません。",
        "등록을 마치려면 이전 캐릭터로 전환하세요. 그때까지 저장하지 마세요. 지금은 자동 저장되지 않습니다.",
        "請切換回原本的角色以完成登記。在此之前請勿存檔：遊戲目前不會自動存檔。",
        "请切换回原来的角色以完成登记。在此之前请勿存档：游戏目前不会自动存档。",
    },
    {  // broken
        "Регистрация сорвалась. Не сохраняйтесь, перезапустите игру. До этого игра сама не сохраняется.",
        "The registration failed. Don't save, start the game again. Until then the game doesn't save by itself.",
        "L'immatriculation a échoué. Ne sauvegardez pas, relancez le jeu. D'ici là, pas de sauvegarde automatique.",
        "Die Zulassung ist fehlgeschlagen. Nicht speichern, starte das Spiel neu. Bis dahin speichert das Spiel nicht automatisch.",
        "Immatricolazione non riuscita. Non salvare, riavvia il gioco. Fino ad allora il gioco non salva da solo.",
        "La matriculación ha fallado. No guardes, reinicia el juego. Hasta entonces el juego no guarda solo.",
        "El registro falló. No guardes, reinicia el juego. Hasta entonces el juego no guarda solo.",
        "O registro falhou. Não salve, reinicie o jogo. Até lá o jogo não salva sozinho.",
        "Rejestracja się nie powiodła. Nie zapisuj, uruchom grę ponownie. Do tego czasu gra nie zapisuje się sama.",
        "登録に失敗しました。セーブせず、ゲームを再起動してください。それまでオートセーブは行われません。",
        "등록에 실패했습니다. 저장하지 말고 게임을 다시 시작하세요. 그때까지 자동 저장되지 않습니다.",
        "登記失敗。請勿存檔，並重新啟動遊戲。在此之前遊戲不會自動存檔。",
        "登记失败。请勿存档，并重新启动游戏。在此之前游戏不会自动存档。",
    },
    {  // wrongGame
        "Автосалон: в этой версии игры не хватает нужных функций",
        "Dealership: this game build lacks what it needs",
        "Concession : cette version du jeu ne convient pas",
        "Autohaus: Dieser Spielversion fehlen nötige Funktionen",
        "Concessionaria: a questa versione del gioco mancano le funzioni necessarie",
        "Concesionario: a esta versión del juego le faltan funciones necesarias",
        "Concesionaria: a esta versión del juego le faltan funciones necesarias",
        "Concessionária: faltam funções necessárias nesta versão do jogo",
        "Salon: w tej wersji gry brakuje potrzebnych funkcji",
        "ディーラー：このバージョンのゲームには必要な機能がありません",
        "대리점: 이 게임 버전에는 필요한 기능이 없습니다",
        "車行：此遊戲版本缺少所需功能",
        "车行：此游戏版本缺少所需功能",
    },
    {  // price
        "Стоимость в салоне",
        "Dealership price",
        "Prix en concession",
        "Preis im Autohaus",
        "Prezzo in concessionaria",
        "Precio de concesionario",
        "Precio de concesionaria",
        "Preço na concessionária",
        "Cena w salonie",
        "ディーラー価格",
        "대리점 가격",
        "車行售價",
        "车行售价",
    },
    {  // onMap
        "Автосалоны",
        "Dealerships",
        "Concessions",
        "Autohäuser",
        "Concessionarie",
        "Concesionarios",
        "Concesionarias",
        "Concessionárias",
        "Salony samochodowe",
        "ディーラー",
        "자동차 대리점",
        "車行",
        "车行",
    },
    {  // room
        "Автосалон {}",
        "{} dealership",
        "Concession {}",
        "Autohaus {}",
        "Concessionaria {}",
        "Concesionario {}",
        "Concesionaria {}",
        "Concessionária {}",
        "Salon {}",
        "{} ディーラー",
        "{} 대리점",
        "{} 車行",
        "{} 车行",
    },
};
inline std::string words(Words what, Lang lang, const std::string& name = "") {  // NAME goes where {} is
    std::string s = SAID[static_cast<int>(what)][static_cast<int>(lang)];
    const size_t at = s.find("{}");
    return at == std::string::npos ? s : s.replace(at, 2, name);
}

constexpr uint32_t BEGIN_LABEL = 0x567063BB, SPEED_LABEL = 0x0968799F;  // "Begin" and "Speed"

// TEXTS: several of the game's own, one after another. SPEED: its word for speed. NUMBER: what it says of itself, -1 when unknown; counted
// as in the studio's earlier games, and believed only where the texts leave it open.
inline Lang languageOf(const std::string& texts, const std::string& speed, int number) {
    bool cyrillic = false, kana = false, hangul = false, han = false;
    for (size_t i = 0; i < texts.size();) {
        const auto at = [&](size_t k) { return k < texts.size() ? static_cast<unsigned char>(texts[k]) : 0u; };
        const unsigned c = at(i);
        const size_t n = c < 0xC0 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4;
        const unsigned code = n == 2 ? (c & 31) << 6 | (at(i + 1) & 63) : n == 3 ? (c & 15) << 12 | (at(i + 1) & 63) << 6 | (at(i + 2) & 63) : c;
        cyrillic = cyrillic || (code >= 0x400 && code < 0x530);
        kana = kana || (code >= 0x3040 && code < 0x3100);
        hangul = hangul || (code >= 0xAC00 && code < 0xD7B0);
        han = han || (code >= 0x4E00 && code < 0xA000);
        i += n;
    }
    const auto has = [&](const char* s) { return texts.find(s) != std::string::npos; };
    const auto fast = [&](const char* s) { return speed.find(s) != std::string::npos; };
    if (cyrillic) return Lang::ru;
    if (hangul) return Lang::ko;
    if (kana) return Lang::ja;
    if (han && !has("\u5F00") && (number == 10 || has("\u58F2") || has("\u4FA1"))) return Lang::ja;  // no kana in these texts, but letters only it has
    if (han) return has("\u5F00") ? Lang::sc : has("\u958B") || number == 9 ? Lang::tc : Lang::sc;  // the first letter of "begin"
    if (fast("itesse") || fast("ITESSE")) return Lang::fr;
    if (fast("eschwindigkeit") || fast("ESCHWINDIGKEIT") || fast("Tempo") || fast("TEMPO")) return Lang::de;
    if (fast("elocit") || fast("ELOCIT")) return Lang::it;
    if (fast("elocidade") || fast("ELOCIDADE")) return Lang::pt;
    if (fast("elocidad") || fast("ELOCIDAD")) return number == 11 ? Lang::mx : Lang::es;
    if (fast("dko\u015B") || fast("DKO\u015A") || fast("ybko\u015B") || fast("YBKO\u015A")) return Lang::pl;
    if (fast("peed") || fast("PEED")) return Lang::en;
    switch (number) {
        case 1: return Lang::fr;
        case 2: return Lang::de;
        case 3: return Lang::it;
        case 4: return Lang::es;
        case 5: return Lang::pt;
        case 6: return Lang::pl;
        case 11: return Lang::mx;
        default: return Lang::en;
    }
}
