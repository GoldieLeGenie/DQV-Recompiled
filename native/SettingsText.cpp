#include "Settings.hpp"
#include <algorithm>
#include <string_view>
#include <unordered_map>

namespace pc {
namespace {
// Japanese texts, found by their English text.
const char* japanese(const char* en) {
    static const std::unordered_map<std::string_view, const char*> texts = {
        {"16:9 fills the screen; DS screens keeps the original layout.",
         "16:9は がめんいっぱい、DSのがめんは もとのならび。"},
        {"3D quality", "3Dのひんしつ"},
        {"3D supersampling; Auto adapts to the graphics card.",
         "3Dのスーパーサンプリング。オートは グラフィックカードにあわせる。"},
        {"A (confirm)", "A (けってい)"},
        {"Auto", "オート"},
        {"Avoids tearing.", "がめんの ずれを ふせぐ。"},
        {"B (cancel)", "B (キャンセル)"},
        {"Back", "もどる"},
        {"Battle messages", "せんとうメッセージ"},
        {"Battle speed", "せんとうの はやさ"},
        {"Camera zoom", "カメラズーム"},
        {"DS screens", "DSのがめん"},
        {"Battle display", "せんとうの がめん"},
        {"Battle zoom", "せんとうの ズーム"},
        {"Monsters closer or farther in battle (mouse wheel).",
         "せんとうの モンスターを ちかく、とおくに みせる (マウスホイール)。"},
        {"Large", "おおきく"},
        {"Panorama", "パノラマ"},
        {"Large: monsters fill the battle area; Panorama: the whole picture.",
         "おおきく: モンスターを おおきく みせる、パノラマ: がめん ぜんたい。"},
        {"Default controls", "しょきせっていに もどす"},
        {"Display", "がめん"},
        {"Down", "した"},
        {"Fast", "はやい"},
        {"Fills the window instead of keeping proportions.",
         "たてよこの ひりつを かえて ウィンドウに あわせる。"},
        {"Smoothed 3D textures (No: the original DS pixels).",
         "3Dテクスチャを なめらかにする (いいえ: DSの ドットのまま)。"},
        {"Frame rate", "フレームレート"},
        {"Frames per second, top left.", "1びょうあたりの フレームすう (ひだりうえ)。"},
        {"Full screen", "フルスクリーン"},
        {"Game", "ゲーム"},
        {"Gamepad", "コントローラー"},
        {"How fast dialogue text appears.", "メッセージの でる はやさ。"},
        {"Instant", "いっしゅん"},
        {"Keyboard", "キーボード"},
        {"L/R: page", "L/R: ページ"},
        {"Language", "ことば"},
        {"Language of the game's texts.", "ゲームの ことば。"},
        {"Left", "ひだり"},
        {"Music", "おんがく"},
        {"No", "いいえ"},
        {"Normal", "ふつう"},
        {"Overall volume.", "ぜんたいの おんりょう。"},
        {"Picture", "がめんの かたち"},
        {"Press...", "ボタンを おしてください..."},
        {"Right", "みぎ"},
        {"Settings", "せってい"},
        {"Show FPS", "FPSを ひょうじ"},
        {"Size in windowed mode.", "ウィンドウモードの おおきさ。"},
        {"Slow", "おそい"},
        {"Smooth textures", "なめらかな テクスチャ"},
        {"Smooth characters", "なめらかな キャラ"},
        {"Characters in towns and on the map smoothed like the scenery (No: their original pixels, crisp).",
         "まちや フィールドの キャラを なめらかにする (いいえ: DSの ドットのまま)。"},
        {"Sound effects", "こうかおん"},
        {"Stretch picture", "がめんを ひきのばす"},
        {"Text speed", "メッセージの はやさ"},
        {"Unlimited", "むせいげん"},
        {"Up", "うえ"},
        {"Vertical sync", "すいちょくどうき"},
        {"Very fast", "とても はやい"},
        {"Volume", "おんりょう"},
        {"Wait for a key", "ボタンを まつ"},
        {"Window size", "ウィンドウの おおきさ"},
        {"Japanese", "日本語"},
        {"Sound", "サウンド"},
        {"Music and sounds: smartphone recordings or the DS synthesizer.",
         "おんがくと こうかおん: スマホばんの ろくおん か DSの おと。"},
        {"Party chat", "なかまと はなす"},
        {"X (menu)", "X (メニュー)"},
        {"Yes", "はい"},
    };
    const auto found = texts.find(en);
    return found != texts.end() ? found->second : en;
}

// Texts per game language: Japanese, English, French, German, Italian, Spanish.
const char* pick(int language, const char* en, const char* fr, const char* de, const char* it,
                 const char* es) {
    switch (language) {
        case 0:
            return japanese(en);
        case 2:
            return fr;
        case 3:
            return de;
        case 4:
            return it;
        case 5:
            return es;
        default:
            return en;
    }
}

const char* yesNo(bool value, int language) {
    return value ? pick(language, "Yes", "Oui", "Ja", "Sì", "Sí")
                 : pick(language, "No", "Non", "Nein", "No", "No");
}
} // namespace

const char* settingsTitle(int language) {
    return pick(language, "Settings", "Paramètres", "Einstellungen", "Impostazioni", "Ajustes");
}

const char* pageTitle(int page, int language) {
    switch (page) {
        case pageKeyboard:
            return pick(language, "Keyboard", "Clavier", "Tastatur", "Tastiera", "Teclado");
        case pageGamepad:
            return pick(language, "Gamepad", "Manette", "Controller", "Controller", "Mando");
        case pageDisplay:
            return pick(language, "Display", "Affichage", "Anzeige", "Schermo", "Pantalla");
    }
    return pick(language, "Game", "Jeu", "Spiel", "Gioco", "Juego");
}

const char* controlName(int action, int language) {
    switch (action) {
        case 0:
            return pick(language, "A (confirm)", "A (valider)", "A (bestätigen)", "A (conferma)",
                        "A (aceptar)");
        case 1:
            return pick(language, "B (cancel)", "B (annuler)", "B (abbrechen)", "B (annulla)",
                        "B (cancelar)");
        case 2:
            return pick(language, "X (menu)", "X (menu)", "X (Menü)", "X (menu)", "X (menú)");
        case 3:
            return "Y";
        case 4:
            return "L";
        case 5:
            return "R";
        case 6:
            return "Start";
        case 7:
            return "Select";
        case 8:
            return pick(language, "Up", "Haut", "Oben", "Su", "Arriba");
        case 9:
            return pick(language, "Down", "Bas", "Unten", "Giù", "Abajo");
        case 10:
            return pick(language, "Left", "Gauche", "Links", "Sinistra", "Izquierda");
        case 11:
            return pick(language, "Right", "Droite", "Rechts", "Destra", "Derecha");
        case controlPartyChat:
            return pick(language, "Party chat", "Parler au groupe", "Gruppengespräch", "Parla al gruppo",
                        "Hablar al grupo");
    }
    return "";
}

const char* rebindPrompt(int language) {
    return pick(language, "Press...", "Appuyez...",
                "Drü"
                "cken...",
                "Premi...", "Pulsa...");
}

const char* pageHint(int language) {
    return pick(language, "L/R: page", "L/R : page", "L/R: Seite", "L/R: pagina", "L/R: página");
}

const char* resetLabel(int language) {
    return pick(language, "Default controls",
                "Touches par dé"
                "faut",
                "Standardbelegung", "Comandi predefiniti", "Controles por defecto");
}

const char* settingsBack(int language) {
    return pick(language, "Back", "Retour", "Zurück", "Indietro", "Volver");
}

const char* settingLabel(int item, int language) {
    switch (item) {
        case settingLanguage:
            return pick(language, "Language", "Langue", "Sprache", "Lingua", "Idioma");
        case settingFps:
            return pick(language, "Show FPS", "Afficher les FPS", "FPS anzeigen", "Mostra FPS",
                        "Mostrar FPS");
        case settingFullscreen:
            return pick(language, "Full screen", "Plein écran", "Vollbild", "Schermo intero",
                        "Pantalla completa");
        case settingWindowSize:
            return pick(language, "Window size", "Taille de la fenêtre", "Fenstergröße",
                        "Dimensione finestra", "Tamaño de ventana");
        case settingPicture:
            return pick(language, "Picture", "Format de l'image", "Bildformat", "Formato immagine",
                        "Formato de imagen");
        case settingBattleView:
            return pick(language, "Battle display", "Affichage des combats", "Kampfanzeige",
                        "Schermata di battaglia", "Pantalla de combate");
        case settingBattleZoom:
            return pick(language, "Battle zoom", "Zoom des combats", "Kampf-Zoom", "Zoom battaglia",
                        "Zoom de combate");
        case settingStretch:
            return pick(language, "Stretch picture", "Étirer l'image", "Bild strecken", "Allarga immagine",
                        "Estirar imagen");
        case settingVsync:
            return pick(language, "Vertical sync", "Synchro verticale", "V-Sync", "Sincronia verticale",
                        "Sincronía vertical");
        case settingQuality:
            return pick(language, "3D quality", "Qualité 3D", "3D-Qualität", "Qualità 3D", "Calidad 3D");
        case settingTextures:
            return pick(language, "Smooth textures", "Textures lissées", "Glatte Texturen",
                        "Texture filtrate", "Texturas suaves");
        case settingSprites:
            return pick(language, "Smooth characters", "Personnages lissés", "Geglättete Figuren",
                        "Personaggi levigati", "Personajes suaves");
        case settingVolume:
            return pick(language, "Volume", "Volume général", "Gesamtlautstärke", "Volume generale",
                        "Volumen general");
        case settingTextSpeed:
            return pick(language, "Text speed", "Vitesse du texte", "Textgeschwindigkeit",
                        "Velocità del testo", "Velocidad del texto");
        case settingFrameRate:
            return pick(language, "Frame rate", "Images par seconde", "Bildrate", "Fotogrammi al secondo",
                        "Imágenes por segundo");
        case settingBattleBoost:
            return pick(language, "Battle speed", "Vitesse des combats", "Kampftempo", "Velocità battaglie",
                        "Velocidad de combate");
        case settingCameraZoom:
            return pick(language, "Camera zoom", "Zoom caméra", "Kamerazoom", "Zoom telecamera",
                        "Zoom de cámara");
        case settingMobileSound:
            return pick(language, "Sound", "Son", "Sound", "Audio", "Sonido");
    }
    return "";
}

std::string settingValue(int item, int language) {
    const auto& s = gameSettings();
    switch (item) {
        case settingLanguage: {
            static const char* names[] = {"", "English", "Français", "Deutsch", "Italiano", "Español"};
            // The menu font of the other languages has no kanji.
            if (s.language == 0) {
                return pick(language, "Japanese", "Japonais", "Japanisch", "Giapponese", "Japonés");
            }
            return names[std::clamp(s.language, 1, 5)];
        }
        case settingFps:
            return yesNo(s.showFps, language);
        case settingFullscreen:
            return yesNo(s.fullscreen, language);
        case settingWindowSize:
            return std::to_string(windowSizes[s.windowSize][0]) + "x" +
                   std::to_string(windowSizes[s.windowSize][1]);
        case settingPicture:
            return s.wide ? "16:9"
                          : pick(language, "DS screens", "Écrans DS", "DS-Bildschirme", "Schermi DS",
                                 "Pantallas DS");
        case settingBattleView:
            if (s.battleLayout == battleLarge) {
                return pick(language, "Large", "Grand", "Groß", "Grande", "Grande");
            }
            if (s.battleLayout == battlePanorama) {
                return pick(language, "Panorama", "Panorama", "Panorama", "Panorama", "Panorama");
            }
            return pick(language, "DS screens", "Écrans DS", "DS-Bildschirme", "Schermi DS", "Pantallas DS");
        case settingBattleZoom:
            return std::to_string(s.battleZoom) + "%";
        case settingStretch:
            return yesNo(s.stretch, language);
        case settingVsync:
            return yesNo(s.vsync, language);
        case settingQuality:
            if (s.quality == 0) {
                return pick(language, "Auto", "Auto", "Auto", "Auto", "Auto");
            }
            return std::to_string(s.quality) + "x";
        case settingTextures:
            return yesNo(s.smoothTextures, language);
        case settingSprites:
            return yesNo(s.smoothSprites, language);
        case settingVolume:
            return std::to_string(s.volume) + "%";
        case settingTextSpeed:
            switch (s.textSpeed) {
                case textSlow:
                    return pick(language, "Slow", "Lente", "Langsam", "Lenta", "Lenta");
                case textFast:
                    return pick(language, "Fast", "Rapide", "Schnell", "Veloce", "Rápida");
                case textInstant:
                    return pick(language, "Instant", "Instantanée", "Sofort", "Istantanea", "Instantánea");
            }
            return pick(language, "Normal", "Normale", "Normal", "Normale", "Normal");
        case settingFrameRate:
            if (!frameRates[s.frameRate]) {
                return pick(language, "Unlimited", "Illimité", "Unbegrenzt", "Illimitati", "Ilimitadas");
            }
            return std::to_string(frameRates[s.frameRate]);
        case settingBattleBoost:
            return "x" + std::to_string(s.battleBoost + 1);
        case settingCameraZoom:
            return std::to_string(s.cameraZoom) + "%";
        case settingMobileSound:
            return s.mobileSound ? "HD" : "DS";
    }
    return {};
}

const char* settingHint(int item, int language) {
    switch (item) {
        case settingLanguage:
            return pick(language, "Language of the game's texts.", "Langue des textes du jeu.",
                        "Sprache der Spieltexte.", "Lingua dei testi del gioco.",
                        "Idioma de los textos del juego.");
        case settingFps:
            return pick(language, "Frames per second, top left.", "Images par seconde, en haut à gauche.",
                        "Bilder pro Sekunde, oben links.", "Fotogrammi al secondo, in alto a sinistra.",
                        "Imágenes por segundo, arriba a la izquierda.");
        case settingWindowSize:
            return pick(language, "Size in windowed mode.", "Taille en mode fenêtré.",
                        "Größe im Fenstermodus.", "Dimensione in modalità finestra.",
                        "Tamaño en modo ventana.");
        case settingBattleZoom:
            return pick(language, "Monsters closer or farther in battle (mouse wheel).",
                        "Monstres plus près ou plus loin en combat (molette).",
                        "Monster im Kampf näher oder ferner (Mausrad).",
                        "Mostri più vicini o lontani in battaglia (rotellina).",
                        "Monstruos más cerca o más lejos en combate (rueda).");
        case settingBattleView:
            return pick(
                language, "Large: monsters fill the battle area; Panorama: the whole picture.",
                "Grand : les monstres remplissent la zone de combat ; Panorama : toute l'image.",
                "Groß: Monster füllen den Kampfbereich; Panorama: das ganze Bild.",
                "Grande: i mostri riempiono l'area di battaglia; Panorama: tutta l'immagine.",
                "Grande: los monstruos llenan la zona de combate; Panorama: toda la imagen.");
        case settingPicture:
            return pick(language, "16:9 fills the screen; DS screens keeps the original layout.",
                        "16:9 remplit l'écran ; Écrans DS garde la disposition d'origine.",
                        "16:9 füllt den Bildschirm; DS-Bildschirme: Original.",
                        "16:9 riempie lo schermo; Schermi DS: disposizione originale.",
                        "16:9 llena la pantalla; Pantallas DS: disposición original.");
        case settingStretch:
            return pick(language, "Fills the window instead of keeping proportions.",
                        "Remplit la fenêtre au lieu de garder les proportions.",
                        "Füllt das Fenster statt die Proportionen zu halten.",
                        "Riempie la finestra invece di mantenere le proporzioni.",
                        "Llena la ventana en lugar de mantener las proporciones.");
        case settingVsync:
            return pick(language, "Avoids tearing.", "Évite les déchirures de l'image.",
                        "Verhindert Bildrisse.", "Evita lo strappo dell'immagine.",
                        "Evita el desgarro de la imagen.");
        case settingQuality:
            return pick(language, "3D supersampling; Auto adapts to the graphics card.",
                        "Suréchantillonnage 3D ; Auto s'adapte à la carte graphique.",
                        "3D-Supersampling; Auto passt sich der Grafikkarte an.",
                        "Supersampling 3D; Auto si adatta alla scheda video.",
                        "Supermuestreo 3D; Auto se adapta a la tarjeta gráfica.");
        case settingTextures:
            return pick(language, "Smoothed 3D textures (No: the original DS pixels).",
                        "Textures 3D lissées (Non : les pixels d'origine de la DS).",
                        "Geglättete 3D-Texturen (Nein: die originalen DS-Pixel).",
                        "Texture 3D levigate (No: i pixel originali del DS).",
                        "Texturas 3D suavizadas (No: los píxeles originales de DS).");
        case settingSprites:
            return pick(
                language,
                "Characters in towns and on the map smoothed like the scenery (No: their original pixels, crisp).",
                "Personnages des villes et de la carte lissés comme le décor (Non : leurs pixels d'origine, nets).",
                "Figuren in Städten und auf der Karte wie die Umgebung geglättet (Nein: ihre originalen Pixel, scharf).",
                "Personaggi di città e mappa levigati come lo scenario (No: i loro pixel originali, nitidi).",
                "Personajes de pueblos y mapa suavizados como el escenario (No: sus píxeles originales, nítidos).");
        case settingVolume:
            return pick(language, "Overall volume.", "Volume général.", "Gesamtlautstärke.",
                        "Volume generale.", "Volumen general.");
        case settingMobileSound:
            return pick(language, "Music and sounds: smartphone recordings or the DS synthesizer.",
                        "Musiques et bruitages : enregistrements de la version mobile ou synthé de la DS.",
                        "Musik und Klänge: Aufnahmen der Smartphone-Version oder DS-Synthesizer.",
                        "Musica e suoni: registrazioni della versione mobile o sintetizzatore DS.",
                        "Música y sonidos: grabaciones de la versión móvil o sintetizador de DS.");
        case settingTextSpeed:
            return pick(language, "How fast dialogue text appears.", "Vitesse d'affichage des dialogues.",
                        "Wie schnell Dialogtext erscheint.", "Velocità di comparsa dei dialoghi.",
                        "Velocidad de aparición de los diálogos.");
    }
    return "";
}

const char* battleSpeedLabel(int language) {
    return pick(language, "Battle messages", "Messages de combat", "Kampfnachrichten",
                "Messaggi di battaglia", "Mensajes de combate");
}

const char* battleSpeedValue(int speed, int language) {
    switch (speed) {
        case 0:
            return pick(language, "Very fast", "Très rapide", "Sehr schnell", "Molto veloce", "Muy rápida");
        case 1:
            return pick(language, "Fast", "Rapide", "Schnell", "Veloce", "Rápida");
        case 3:
            return pick(language, "Slow", "Lente", "Langsam", "Lenta", "Lenta");
        case 4:
            return pick(language, "Wait for a key", "Attendre une touche", "Auf Taste warten",
                        "Attendi un tasto", "Esperar una tecla");
    }
    return pick(language, "Normal", "Normale", "Normal", "Normale", "Normal");
}

const char* musicLabel(int language) {
    return pick(language, "Music", "Musique", "Musik", "Musica", "Música");
}

const char* soundsLabel(int language) {
    return pick(language, "Sound effects", "Effets sonores", "Soundeffekte", "Effetti sonori",
                "Efectos de sonido");
}
} // namespace pc
