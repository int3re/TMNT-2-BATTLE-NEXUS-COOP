// The launcher's picture: every screen of the design, drawn from the model. Sizes and colours are the
// design's (a 960 x 600 window: header 48, body 508, footer 44). The news sheet with its bandana is the
// one of the first game's launcher, in this one's colours.
#include "common/language.h"
#include <algorithm>
#include <cmath>

#include "launcher/gameset.h"
#include "launcher/launcher.h"

namespace lz {
namespace view {
namespace {

using gfx::Canvas;
using gfx::Font;
using gfx::Matrix;
using gfx::TextOpt;

const uint32_t BAR = 0x07060F, PANEL = 0x161230, LINE = 0x30275A, EDGE = 0x6F60B0, PAPER = 0xF2EFE2, TEXT2 = 0xD4CFEA,
               MUTED = 0xA9A2CC, GREEN = 0x8BE836, INK = 0x07100A, PINK = 0x0E0B1C, VIOLET = 0x5B3FD0, DEEP = 0x2B1F6B,
               WAIT = 0xF2C94C, RED = 0xEF5A5A, RED_TEXT = 0xFF8A8A, RED_EDGE = 0xC24A4A, BLACK = 0x000000,
               FIELD = 0x0C0A18, TRACK = 0x1F1840, DIM = 0x6F6996;
const uint32_t kBandana[4] = {0x4C9AF0, 0xEF5A5A, 0xA77BF5, 0xF7941D};

Font D(float size, float spacing = 0) { return {gfx::Display, size, 400, spacing}; }
Font T(float size, int weight = 400, float spacing = 0) { return {gfx::Text, size, weight, spacing}; }
Font Mo(float size, int weight = 500) { return {gfx::Mono, size, weight, 0}; }

// icons, in a 24 x 24 box
const char kSliders[] = "M4 6h8M18 6h2M4 12h2M12 12h8M4 18h10";
const char kMin[] = "M6 17h12";
const char kClose[] = "M6 6l12 12M18 6L6 18";
const char kArrow[] = "M3 12h17M14 6l6 6-6 6";
const char kEqual[] = "M5 9h14M5 15h14";
const char kCheck[] = "M5 12.5l4.5 4.5L19 7.5";
const char kWarn[] = "M12 4l9 16H3ZM12 10v5M12 17.6v0.4";
const char kSpin[] = "M12 4a8 8 0 1 0 8 8";
const char kDownload[] = "M12 4v11M7 11l5 5 5-5M5 20h14";
const char kPlay[] = "M8 5l11 7-11 7Z";
const char kFolder[] = "M3 7a2 2 0 0 1 2-2h4l2 2h8a2 2 0 0 1 2 2v8a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2Z";
const char kExternal[] = "M13 5h6v6M19 5l-9 9M10 7H5v12h12v-5";
const char kCopy[] = "M9 9h11v11H9ZM5 15H4V4h11v1";
const char kBack[] = "M20 12H5M11 6l-6 6 6 6";
const char kPrev[] = "M14 6l-6 6 6 6";
const char kNext[] = "M10 6l6 6-6 6";
const char kMinus[] = "M6 12h12";
const char kPlus[] = "M6 12h12M12 6v12";
const char kNote[] = "M12 11v6M12 7.4v0.4";  // in a ring of 9 around 12, 12
const char kKatana[] = "M4 20l3-3M7 17L20 4M6 14l4 4";
const char kSai[] = "M12 3v18M7 8c0 4 2 6 5 6c3 0 5-2 5-6M9 18h6";
const char kBo[] = "M4 20L20 4M8 13l3 3M13 8l3 3";
const char kNunchaku[] = "M5 20l3-9M19 20l-3-9M8 11c0-6 8-6 8 0";
// the shell mark, in a 28 x 28 box
const char kShellOuter[] = "M14 2l10.4 6v12L14 26 3.6 20V8Z";
const char kShellInner[] = "M14 8.5l4.8 2.75v5.5L14 19.5l-4.8-2.75v-5.5Z";
const char kShellLines[] = "M14 8.5V2M18.8 11.25L24.4 8M18.8 16.75L24.4 20M14 19.5V26M9.2 16.75L3.6 20M9.2 11.25L3.6 8";
// a bandana's two loose ends, in a 56 x 32 box: they fly off to the right of the knot at 2, 12
const char kBandanaLow[] = "M2 10L44 20l-7 3 6 7L2 17Z";
const char kBandanaHigh[] = "M2 6l48-4-6 7 9 6L2 14Z";
// the arena under the window's bottom edge, in a 960 x 110 box
const char kPavilionRoof[] = "M18 34Q26 41 34 38Q40 35 43 28H81Q84 35 90 38Q98 41 106 34V37Q98 44 90 42H34Q26 44 18 37Z";
const char kTorii[] = "M164 30Q200 24 236 30L234 37H166Z";
const char kPagoda1[] = "M494 36Q502 43 510 40Q516 37 519 30H561Q564 37 570 40Q578 43 586 36V39Q578 46 570 44H510Q502 46 494 39Z";
const char kPagoda2[] = "M505 18Q512 25 520 22Q525 19 528 13H552Q555 19 560 22Q568 25 575 18V21Q568 28 560 26H520Q512 28 505 21Z";
const char kPagoda3[] = "M518 7Q526 12 532 8Q536 5 540 0Q544 5 548 8Q554 12 562 7V10Q554 15 548 12H532Q526 15 518 10Z";
const char kHallRoof[] = "M632 36Q640 43 648 40Q654 37 657 30H893Q896 37 902 40Q910 43 918 36V39Q910 46 902 44H648Q640 46 632 39Z";

struct Ctx {
  Canvas& c;
  const Model& m;
  std::vector<Hit>* hits;
  uint32_t accent;
};

void hit(Ctx& x, int id, float l, float t, float w, float h) {
  if (!x.hits) return;
  Matrix inv = x.c.current();
  if (!inv.Invert()) return;
  x.hits->push_back({id, D2D1::RectF(l, t, l + w, t + h), inv});
}

float clamp01(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }

std::wstring megabytes(uint64_t bytes) {
  wchar_t buf[32];
  swprintf(buf, 32, L"%.1f", bytes / 1000000.0);
  for (wchar_t* p = buf; *p; ++p)
    if (*p == L'.') *p = L',';
  return buf;
}

// --- what a screen says --------------------------------------------------------------------------

struct Vals {
  bool offer = false, arrow = false, equal = false, has_new = false;
  std::wstring installed, installed_note, latest, latest_note, latest_label;
  uint32_t latest_border = LINE;
  int compat = 0;  // 1 warning (accent), 2 fine (green), 3 waiting, 4 bad (red), 5 plain
  std::wstring compat_text;
  bool notice = false, notice_bad = false;
  std::wstring notice_title, notice_text;
  std::wstring primary, secondary, hint;
  int icon = 0;  // 1 download, 2 play, 3 folder
  bool primary_on = true;
  std::wstring tab, meta, title, link, link_url;
  std::vector<std::wstring> items;
  bool copy = false;
  std::wstring net;
  int net_state = 0;
  std::wstring path;
};

std::wstring proto_note(int protocol) { return protocol ? i18n::tr(L"протокол ", L"protocol ") + std::to_wstring(protocol) : L""; }

void news(const Release& r, Vals& v, const wchar_t* tab) {
  v.tab = tab;
  const auto& date = i18n::english ? r.date_iso : r.date;
  v.meta = r.version + (date.empty() ? L"" : L" · " + date);
  v.title = i18n::english ? r.title_en : r.title;
  v.items = i18n::english ? r.notes_en : r.notes;
  if (v.items.empty()) {  // (a release without its description: an old one)
    v.title = i18n::tr(L"Версия ", L"Version ") + r.version;
    v.items = {i18n::tr(L"Что в ней изменилось — на странице релиза на GitHub.", L"See the release page on GitHub for details.")};
  }
  v.link = i18n::tr(L"Все изменения на GitHub", L"Full changelog on GitHub");
  v.link_url = std::wstring(kRepoUrl) + L"/releases";
}

void how_it_works(Vals& v) {
  v.tab = i18n::tr(L"КАК ЭТО РАБОТАЕТ", L"HOW IT WORKS");
  v.meta = L"tmnt2net";
  v.title = i18n::tr(L"Лаунчер мода", L"Mod launcher");
  v.items = {i18n::tr(L"Мод лежит внутри лаунчера: ставится в папку игры одной кнопкой.", L"The mod is built in. Install it in your game folder with one click."),
             i18n::tr(L"При запуске лаунчер спрашивает у GitHub, не вышла ли версия новее.", L"The launcher checks GitHub for updates on startup."),
             i18n::tr(L"Игра по сети — пункт СЕТЕВАЯ ИГРА в главном меню игры.", L"Select NETWORK GAME in the main menu to play online.")};
  v.link = i18n::tr(L"Страница мода на GitHub", L"Project on GitHub");
  v.link_url = kRepoUrl;
}

// The notes of the version that is installed: GitHub's or this launcher's if they are of that version,
// else the ones kept from the day it was installed.
void installed_news(const Model& m, Vals& v) {
  if (m.inst.present && m.rel.known && m.rel.version == m.inst.version && !m.rel.notes.empty()) {
    news(m.rel, v, i18n::tr(L"В ЭТОЙ ВЕРСИИ", L"IN THIS VERSION"));
  } else if (m.inst.present && m.pack.known && m.pack.version == m.inst.version && !m.pack.notes.empty()) {
    news(m.pack, v, i18n::tr(L"В ЭТОЙ ВЕРСИИ", L"IN THIS VERSION"));
  } else if (!i18n::english && m.inst.present && !m.set.notes.empty() && m.set.notes_version == m.inst.version) {
    v.tab = i18n::tr(L"В ЭТОЙ ВЕРСИИ", L"IN THIS VERSION");
    v.meta = m.inst.version + i18n::tr(L" · установлена", L" · installed");
    v.title = m.set.notes_title;
    v.items = m.set.notes;
    v.link = i18n::tr(L"Все изменения на GitHub", L"Full changelog on GitHub");
    v.link_url = std::wstring(kRepoUrl) + L"/releases";
  } else {
    how_it_works(v);
  }
}

// What there is to install: GitHub's version when it is newer than the one inside this launcher and its
// file can be had (it is downloaded then), else the one inside.
bool from_github(const Model& m) {
  return m.rel.known && !m.assets_blocked && (!m.pack.known || core::compare_versions(m.rel.version, m.pack.version) > 0);
}
const Release& offer(const Model& m) { return from_github(m) ? m.rel : m.pack; }

Vals vals(const Model& m) {
  Vals v;
  Screen s = m.screen == Screen::Settings ? m.back : m.screen;
  const uint32_t accent = kBandana[m.set.accent & 3];
  const Release& t = offer(m);
  const bool download = from_github(m);
  std::wstring have = m.inst.version.empty() ? L"" : m.inst.version;
  std::wstring play_on = have.empty() ? i18n::tr(L"ИГРАТЬ", L"PLAY") : i18n::tr(L"ИГРАТЬ НА ", L"PLAY ") + have;
  v.installed = !m.inst.present ? i18n::tr(L"нет", L"none") : have.empty() ? L"?" : have;
  v.installed_note = !m.inst.present ? i18n::tr(L"мод не установлен", L"mod not installed") : have.empty() ? i18n::tr(L"версия неизвестна", L"unknown version") : proto_note(m.inst.protocol);
  v.latest_label = i18n::tr(L"НА GITHUB", L"ON GITHUB");
  v.latest = m.rel.known ? m.rel.version : L"—";
  v.latest_note = m.rel.known ? proto_note(m.rel.protocol) : i18n::tr(L"нет ответа", L"no response");
  v.path = m.has_game ? m.set.game_dir : i18n::tr(L"(папка не выбрана)", L"(no folder selected)");
  std::wstring how = download ? (t.pkg_size ? megabytes(t.pkg_size) + i18n::tr(L" МБ с GitHub", L" MB from GitHub") : std::wstring(i18n::tr(L"Файл с GitHub", L"File from GitHub"))) +
                                    (t.pkg_sha256.empty() ? i18n::tr(L" · в релизе нет контрольной суммы", L" · no checksum provided") : i18n::tr(L" · после загрузки сверяется SHA-256", L" · SHA-256 verified after download"))
                              : i18n::tr(L"Версия ", L"Version ") + t.version + i18n::tr(L" уже внутри лаунчера: скачивать ничего не нужно.", L" is built in. No download needed.");
  std::wstring checked = m.checked_at.empty() ? i18n::tr(L"GitHub: проверено только что", L"GitHub checked just now")
                                             : i18n::tr(L"GitHub: проверено в ", L"GitHub checked at ") + m.checked_at + (m.via.empty() ? L"" : L", " + m.via);
  // The footer's line where an answer of GitHub is not what the screen is about.
  auto github = [&]() {
    if (m.rechecking) {
      v.net = i18n::tr(L"GitHub: проверяю", L"Checking GitHub");
      v.net_state = 1;
    } else if (m.unchecked && !m.rel.known) {
      v.net = i18n::tr(L"GitHub: не проверялось", L"GitHub not checked");
      v.net_state = 1;
    } else if (m.rel.known && !m.assets_blocked) {
      v.net = checked;
    } else {
      v.net = m.assets_blocked ? i18n::tr(L"GitHub: файлы не скачиваются", L"GitHub download unavailable") : i18n::tr(L"GitHub: нет ответа", L"GitHub unavailable");
      v.net_state = 2;
    }
  };
  // The right box, when the version to install is the one inside this launcher.
  auto inside = [&]() {
    if (download || (m.rel.known && m.rel.version == t.version)) return;
    v.latest_label = i18n::tr(L"В ЭТОМ ЛАУНЧЕРЕ", L"BUILT IN");
    v.latest = t.version;
    v.latest_note = proto_note(t.protocol);
  };
  switch (s) {
    case Screen::Checking:
      v.offer = v.arrow = true;
      v.latest = L"· · ·";
      v.latest_note = i18n::tr(L"жду ответа", L"waiting");
      v.latest_border = EDGE;
      v.compat = 3;
      v.compat_text = i18n::tr(L"Спрашиваю у GitHub, какая версия последняя.", L"Checking GitHub for the latest version.");
      v.primary = play_on;
      v.icon = 2;
      v.primary_on = m.inst.present;
      v.hint = i18n::tr(L"Играть можно сразу: проверка идёт в фоне и запуск не задерживает.", L"You can play while the launcher checks for updates.");
      installed_news(m, v);
      v.net = i18n::tr(L"GitHub: проверяю", L"Checking GitHub");
      v.net_state = 1;
      break;
    case Screen::Update:
      v.offer = v.arrow = v.has_new = true;
      v.latest_border = accent;
      inside();
      if (m.inst.protocol && t.protocol && m.inst.protocol != t.protocol) {
        v.compat = 1;
        v.compat_text = i18n::tr(L"Протокол новый: с ", L"New protocol. Players on ") + have + i18n::tr(L" по сети не соединяется. Обновитесь всей командой.", L" cannot join. Everyone needs to update.");
      } else if (m.inst.protocol && m.inst.protocol == t.protocol) {
        v.compat = 2;
        v.compat_text = i18n::tr(L"Протокол тот же: с друзьями на ", L"Same protocol. Friends on ") + have + i18n::tr(L" играть можно.", L" can join.");
      } else {
        v.compat = 5;
        v.compat_text = i18n::tr(L"Есть версия мода новее установленной.", L"A newer version of the mod is available.");
      }
      v.primary = i18n::tr(L"ОБНОВИТЬ ДО ", L"UPDATE TO ") + t.version;
      v.icon = 1;
      v.secondary = play_on;
      v.hint = how;
      news(t, v, i18n::tr(L"ЧТО НОВОГО", L"WHAT'S NEW"));
      v.copy = true;
      github();
      break;
    case Screen::Install:
      v.offer = v.arrow = v.has_new = true;
      v.latest_border = accent;
      inside();
      v.compat = 2;
      v.compat_text = i18n::tr(L"Файлы игры не меняются: мод ставится рядом и убирается одной кнопкой.", L"One click installs or removes the mod. Original game files stay intact.");
      v.primary = i18n::tr(L"УСТАНОВИТЬ МОД ", L"INSTALL MOD ") + t.version;
      v.icon = 1;
      v.hint = how;
      news(t, v, i18n::tr(L"ЧТО НОВОГО", L"WHAT'S NEW"));
      github();
      break;
    case Screen::Downloading:
      if (m.pending == Pending::Uninstall) installed_news(m, v);
      else news(m.pending == Pending::Launcher ? m.rel : t, v, i18n::tr(L"ЧТО НОВОГО", L"WHAT'S NEW"));
      v.copy = m.rel.known;
      v.net = !m.total ? i18n::tr(L"Мод: из этого лаунчера", L"Using built-in mod") : m.stage == 0 ? i18n::tr(L"GitHub: идёт загрузка", L"Downloading from GitHub") : i18n::tr(L"GitHub: файл получен", L"Downloaded from GitHub");
      if (m.pending == Pending::Uninstall) v.net = i18n::tr(L"Мод убирается из папки игры", L"Removing the mod from the game folder");
      break;
    case Screen::Ready:
      v.offer = true;
      if (m.unchecked) {
        v.arrow = true;
        v.latest_note = i18n::tr(L"не проверялось", L"not checked");
        v.latest_border = EDGE;
        v.compat = 5;
        v.compat_text = i18n::tr(L"Проверка при запуске выключена в настройках.", L"Automatic update checks are off in Settings.");
        v.net = i18n::tr(L"GitHub: не проверялось", L"GitHub not checked");
        v.net_state = 1;
      } else {
        v.equal = true;
        v.compat = 2;
        v.compat_text = i18n::tr(L"У вас последняя версия. Новее на GitHub нет.", L"You have the latest version.");
        v.net = checked;
      }
      v.primary = m.launching ? i18n::tr(L"ИГРА ЗАПУСКАЕТСЯ", L"STARTING GAME") : i18n::tr(L"ИГРАТЬ", L"PLAY");
      v.icon = 2;
      v.secondary = m.rechecking ? i18n::tr(L"ПРОВЕРЯЮ GITHUB", L"CHECKING GITHUB") : i18n::tr(L"ПРОВЕРИТЬ ОБНОВЛЕНИЯ", L"CHECK FOR UPDATES");
      v.hint = i18n::tr(L"Игра по сети — пункт СЕТЕВАЯ ИГРА в главном меню игры.", L"Select NETWORK GAME in the main menu to play online.");
      installed_news(m, v);
      v.copy = m.rel.known;
      if (m.rechecking) {
        v.net = i18n::tr(L"GitHub: проверяю", L"Checking GitHub");
        v.net_state = 1;
      }
      break;
    case Screen::Offline:
      v.offer = v.arrow = true;
      v.latest_border = EDGE;
      v.compat = 4;
      if (m.assets_blocked) {
        v.latest_note = i18n::tr(L"файл недоступен", L"file unavailable");
        v.compat_text = i18n::tr(L"GitHub отвечает, но файлы релиза не отдаёт. Включите прокси в настройках.", L"GitHub is online, but downloads failed. Try a proxy in Settings.");
      } else {
        v.compat_text = i18n::tr(L"GitHub не отвечает. Какая версия последняя — неизвестно.", L"GitHub is unavailable. Could not check the latest version.");
      }
      v.primary = play_on;
      v.icon = 2;
      v.secondary = i18n::tr(L"ПОВТОРИТЬ ПРОВЕРКУ", L"TRY AGAIN");
      v.hint = i18n::tr(L"Проверка обновлений игре не нужна: мод работает как раньше.", L"You can still play without checking for updates.");
      v.tab = i18n::tr(L"НЕТ СВЯЗИ", L"OFFLINE");
      v.meta = m.assets_blocked ? i18n::tr(L"файлы GitHub не скачиваются", L"GitHub download failed") : i18n::tr(L"github.com не отвечает", L"github.com unavailable");
      v.title = i18n::tr(L"Что можно сделать", L"What you can do");
      v.items = {i18n::tr(L"Повторить позже: лаунчер проверяет обновления при каждом запуске.", L"Try again later. Updates are checked on startup."),
                 i18n::tr(L"Включить прокси в настройках — автоматически или свой.", L"Choose Auto or Custom proxy in Settings."),
                 i18n::tr(L"Скачать новый лаунчер в браузере: мод уже внутри него.", L"Download the new launcher in a browser. It includes the mod.")};
      v.link = i18n::tr(L"Страница релиза в браузере", L"Open release page in browser");
      v.link_url = std::wstring(kRepoUrl) + L"/releases/latest";
      v.net = m.assets_blocked ? i18n::tr(L"GitHub: файлы не скачиваются", L"GitHub download unavailable") : i18n::tr(L"GitHub: нет ответа", L"GitHub unavailable");
      v.net_state = 2;
      break;
    case Screen::NoGame:
      v.notice = true;
      v.notice_title = i18n::tr(L"Игра не найдена", L"Game not found");
      v.notice_text = i18n::tr(L"Лаунчер не нашёл игру на этом компьютере. Укажите папку, где лежит TMNT2.exe.", L"Select the folder containing TMNT2.exe.");
      v.primary = i18n::tr(L"ВЫБРАТЬ ПАПКУ ИГРЫ", L"CHOOSE GAME FOLDER");
      v.icon = 3;
      v.hint = i18n::tr(L"Нужна своя копия игры: файлы игры в мод не входят.", L"You need your own copy of the game.");
      v.tab = i18n::tr(L"ТРИ ШАГА", L"THREE STEPS");
      v.meta = i18n::tr(L"первый запуск", L"first launch");
      v.title = i18n::tr(L"Как это работает", L"Getting started");
      v.items = {i18n::tr(L"Укажите папку игры.", L"Select the game folder."), i18n::tr(L"Лаунчер поставит мод: он уже внутри. Если на GitHub есть новее — скачает.", L"Install the built-in mod or download a newer one if available."),
                 i18n::tr(L"Запустите игру: в главном меню появится СЕТЕВАЯ ИГРА.", L"Start the game and select NETWORK GAME in the main menu.")};
      v.link = i18n::tr(L"Инструкция на GitHub", L"Instructions on GitHub");
      v.link_url = kRepoUrl;
      github();
      if (m.rel.known && !m.rechecking) v.net = i18n::tr(L"GitHub: последняя версия ", L"Latest version on GitHub: ") + m.rel.version;
      break;
    case Screen::Running:
      v.notice = true;
      v.notice_title = i18n::tr(L"Игра сейчас открыта", L"Game is running");
      if (m.pending == Pending::Uninstall) {
        v.notice_text = i18n::tr(L"Пока игра открыта, мод из её папки не убрать. Закройте игру — удаление начнётся само.", L"Close the game to automatically remove the mod.");
        v.primary = i18n::tr(L"ЗАКРЫТЬ ИГРУ И УДАЛИТЬ МОД", L"CLOSE GAME AND REMOVE MOD");
        v.net = i18n::tr(L"Мод ждёт, пока игра закроется", L"Waiting for the game to close");
        v.net_state = 1;
      } else {
        v.notice_text = i18n::tr(L"Версия ", L"Version ") + t.version + (m.total ? i18n::tr(L" скачана и проверена", L" downloaded and verified") : i18n::tr(L" готова к установке", L" ready to install")) +
                        i18n::tr(L". Закройте игру — установка начнётся сама.", L". Close the game to install automatically.");
        v.primary = i18n::tr(L"ЗАКРЫТЬ ИГРУ И ОБНОВИТЬ", L"CLOSE GAME AND UPDATE");
        v.icon = 1;
        v.net = m.total ? L"GitHub: " + t.version + i18n::tr(L" скачана и проверена", L" downloaded and verified") : i18n::tr(L"Мод ", L"Mod ") + t.version + i18n::tr(L" ждёт, пока игра закроется", L" is waiting for the game to close");
      }
      v.secondary = i18n::tr(L"ПОЗЖЕ", L"LATER");
      v.hint = i18n::tr(L"В сетевой игре остальные останутся без вас: сначала предупредите команду.", L"Tell your teammates before leaving an online game.");
      v.tab = i18n::tr(L"ПОЧЕМУ ТАК", L"WHY WAIT?");
      v.meta = i18n::tr(L"TMNT2.exe открыт", L"TMNT2.exe running");
      v.title = i18n::tr(L"Мод занят игрой", L"Mod files in use");
      v.items = {i18n::tr(L"Пока игра открыта, файлы мода в её папке нельзя заменить.", L"The mod files can only be replaced when the game is closed."),
                 i18n::tr(L"Скачивать заново не придётся: осталась только установка.", L"The download is complete. Only installation remains."), i18n::tr(L"Настройки, клавиши и сохранения останутся.", L"Your settings, key bindings and saves will stay in place.")};
      v.link = i18n::tr(L"Все изменения на GitHub", L"Full changelog on GitHub");
      v.link_url = std::wstring(kRepoUrl) + L"/releases";
      break;
    case Screen::Problem:
    default:
      v.notice = v.notice_bad = true;
      v.notice_title = m.problem_title;
      v.notice_text = m.problem_text;
      v.primary = m.problem_primary;
      v.secondary = m.problem_secondary;
      v.hint = i18n::tr(L"Игра и её файлы не тронуты: мод либо стоит прежний, либо не стоит вовсе.", L"Game files are unchanged. Any previous mod installation is still in place.");
      if (t.known) news(t, v, i18n::tr(L"ЧТО НОВОГО", L"WHAT'S NEW"));
      else how_it_works(v);
      v.net = i18n::tr(L"Не получилось", L"Something went wrong");
      v.net_state = 2;
      break;
  }
  if (!m.net.empty()) {
    v.net = m.net;
    v.net_state = m.net_state;
  }
  if (m.has_game && !m.exe_ok && (s == Screen::Update || s == Screen::Install || s == Screen::Ready || s == Screen::Checking))
    v.hint = i18n::tr(L"TMNT2.exe в этой папке другого издания: мод работает только с exe американского издания 2004 года.", L"Unsupported TMNT2.exe. The mod only works with a verified build. See the installation guide.");
  return v;
}

// --- parts ---------------------------------------------------------------------------------------

void stripes(Canvas& c, float x, float cy, float w, float h, float gap) {
  for (int i = 0; i < 4; ++i) {
    float sx = x + i * (w + gap);
    c.push(Matrix::Skew(-24, 0, D2D1::Point2F(sx + w / 2, cy)));
    c.fill(sx, cy - h / 2, w, h, kBandana[i]);
    c.pop();
  }
}

void background(Canvas& c) {
  const uint32_t rgb[3] = {0x0C0A18, 0x100D22, 0x1A1438};
  const float pos[3] = {0, 0.55f, 1};
  c.gradient_v(0, 0, kW, kH, rgb, pos, 3);
  // the gate of the Nexus behind the banner: a disc with rings, dots thickening to its lower right
  const float cx = 830, cy = 280, r = 240;
  c.ellipse(cx, cy, r, r, 0x150F30);
  for (int j = 0; j < 48; ++j)
    for (int i = 0; i < 48; ++i) {
      float px = cx - r + 5 + 10 * i, py = cy - r + 5 + 10 * j;
      float dx = px - cx, dy = py - cy;
      if (dx * dx + dy * dy > (r - 1) * (r - 1)) continue;
      float p = (dx * 0.70711f + dy * 0.70711f) / 678.8f + 0.5f;
      float a = clamp01((p - 0.25f) / 0.70f);
      if (a > 0.01f) c.ellipse(px, py, 1.9f, 1.9f, 0x3B2D80, a);
    }
  c.ring(cx, cy, 219, 2, 0x33276E);
  c.ring(cx, cy, 196.5f, 3, 0x4A3A9A, 9, 7);
  c.ellipse(cx, cy, 148, 148, 0x33276E);
  c.ellipse(cx, cy, 146, 146, 0x1B1440);
  // dots fading from the upper left corner
  for (int j = 0; j < 32; ++j)
    for (int i = 0; i < 40; ++i) {
      float px = 4.5f + 9 * i, py = 4.5f + 9 * j;
      float d = std::sqrt((px / 509.0f) * (px / 509.0f) + (py / 396.0f) * (py / 396.0f));
      float a = clamp01(1 - d / 0.7f);
      if (a > 0.01f) c.ellipse(px, 48 + py, 1.7f, 1.7f, 0x7C5CFF, 0.26f * a);
    }
  // the arena: a pavilion, a gate, the four teams' flags, the pagoda, the long hall
  c.push(Matrix::Translation(0, kH - 44 - 110));
  const uint32_t dark = 0x06050D;
  c.fill(0, 56, kW, 54, dark);
  c.fill(36, 40, 52, 16, dark);
  c.fill_path(kPavilionRoof, dark);
  c.fill_path(kTorii, dark);
  c.fill(178, 36, 7, 20, dark);
  c.fill(215, 36, 7, 20, dark);
  c.fill(172, 42, 56, 4, dark);
  for (int i = 0; i < 4; ++i) {
    c.fill(300.0f + 32 * i, 28, 2, 28, dark);
    c.fill(302.0f + 32 * i, 30, 10, 20, kBandana[i]);
  }
  c.fill(512, 42, 56, 14, dark);
  c.fill_path(kPagoda1, dark);
  c.fill(523, 24, 34, 8, dark);
  c.fill_path(kPagoda2, dark);
  c.fill(532, 10, 16, 4, dark);
  c.fill_path(kPagoda3, dark);
  c.fill(650, 42, 250, 14, dark);
  c.fill_path(kHallRoof, dark);
  const float green[][2] = {{56, 45}, {520, 46}, {554, 46}, {668, 47}, {720, 47}, {772, 47}, {824, 47}, {876, 47}};
  const float yellow[][2] = {{70, 45}, {537, 46}, {694, 47}, {746, 47}, {798, 47}, {850, 47}};
  for (auto& g : green) c.fill(g[0], g[1], 5, 6, GREEN, 0.6f);
  for (auto& y : yellow) c.fill(y[0], y[1], 5, 6, 0xF2E08A, 0.55f);
  c.pop();
}

void header_button(Ctx& x, int id, float bx, const char* icon, uint32_t rgb, bool danger = false) {
  Canvas& c = x.c;
  bool hover = x.m.hover == id, down = x.m.pressed == id;
  if (hover || down) c.fill(bx, 1, 44, 44, danger ? RED_EDGE : PAPER, danger ? (down ? 1.0f : 0.85f) : (down ? 0.16f : 0.09f));
  c.icon(icon, bx + 12, 13, 20, danger && hover ? PAPER : rgb, 2.2f);
  if (id == H_Settings) {
    const float dots[3][2] = {{15, 6}, {9, 12}, {17, 18}};
    c.push(Matrix::Scale(20.0f / 24, 20.0f / 24) * Matrix::Translation(bx + 12, 13));
    for (auto& d : dots) c.ring(d[0], d[1], 2.4f, 2.2f, rgb);
    c.pop();
  }
  hit(x, id, bx, 1, 44, 44);
}

void header(Ctx& x) {
  Canvas& c = x.c;
  c.fill(0, 0, kW, 48, BAR);
  c.fill(0, 46, kW, 2, BLACK);
  c.push(Matrix::Scale(26.0f / 28, 26.0f / 28) * Matrix::Translation(16, 10));
  c.fill_path(kShellOuter, GREEN);
  c.stroke_path(kShellOuter, 2, BLACK);
  c.stroke_path(kShellLines, 1.6f, BLACK, false);
  c.fill_path(kShellInner, VIOLET);
  c.stroke_path(kShellInner, 1.6f, BLACK);
  c.pop();
  float tx = 52;
  Font name = D(15, 0.04f);
  c.text_mid(L"TMNT2NET", name, tx, 23, PAPER);
  tx += c.measure(L"TMNT2NET", name).width + 10;
  c.text_mid(i18n::tr(L"ЛАУНЧЕР", L"LAUNCHER"), T(11, 600, 0.16f), tx, 23, MUTED);
  if (x.m.hover == H_Language) c.fill(776, 1, 48, 44, PAPER, x.m.pressed == H_Language ? 0.16f : 0.09f);
  c.text_mid(i18n::tr(L"EN", L"RU"), T(14, 700), 790, 23, TEXT2);
  hit(x, H_Language, 776, 1, 48, 44);
  header_button(x, H_Settings, 824, kSliders, x.m.screen == Screen::Settings ? x.accent : TEXT2);
  header_button(x, H_Min, 868, kMin, TEXT2);
  header_button(x, H_Close, 912, kClose, TEXT2, true);
}

void footer(Ctx& x, const Vals& v) {
  Canvas& c = x.c;
  const Model& m = x.m;
  const float top = kH - 44.0f, cy = top + 2 + 21;
  c.fill(0, top, kW, 44, BAR);
  c.fill(0, top, kW, 2, BLACK);
  bool flash = !m.flash.empty();
  const uint32_t dot[3] = {GREEN, WAIT, RED};
  c.ellipse(20, cy, 4, 4, dot[v.net_state % 3]);
  Font f = T(12);
  const std::wstring& line = flash ? m.flash : v.net;
  // the right end: the four bandanas, before them a line of small print
  const float sx = kW - 16 - (4 * 16 + 3 * 3);
  stripes(c, sx, cy, 16, 6, 3);
  float right = sx;  // where the small print begins
  if (m.swapped) {
    const wchar_t* s = i18n::tr(L"Новый лаунчер откроется при следующем запуске", L"The new launcher will open next time");
    right = sx - 14 - c.measure(s, f).width;
    c.text_mid(s, f, right, cy, MUTED);
  } else if (m.rel.full && !from_github(m) && !m.rel.launcher_version.empty() && m.screen != Screen::Downloading &&
             core::compare_versions(m.rel.launcher_version, kLauncherVersion) > 0) {
    // (a newer launcher with the same mod; with a newer mod it comes along with the update)
    std::wstring s = i18n::tr(L"Вышел лаунчер ", L"Launcher ") + m.rel.launcher_version + i18n::tr(L" — обновить", L" available · update");
    TextOpt u;
    u.underline = true;
    float w = c.measure(s, f).width;
    right = sx - 14 - w;
    c.text_mid(s, f, right, cy, m.hover == H_NewLauncher ? PAPER : x.accent, u);
    hit(x, H_NewLauncher, right, top + 6, w, 34);
  } else {
    const wchar_t* s = i18n::tr(L"Неофициальный фанатский мод · MIT", L"Unofficial fan mod · MIT");
    right = sx - 14 - c.measure(s, f).width;
    c.text_mid(s, f, right, cy, MUTED);
  }
  TextOpt one;
  one.ellipsis = true;
  one.max_w = right - 14 - 32;
  c.text_mid(line, f, 32, cy, flash ? PAPER : TEXT2, one);
  float px = 32 + std::min(c.measure(line, f).width, one.max_w) + 14;
  // the repository's address after the line, where a long passing note leaves room for it
  Font mono = Mo(12, 500);
  float rw = c.measure(kRepoText, mono).width;
  if (px + 1 + 14 + rw + 14 <= right) {
    c.fill(px, cy - 7, 1, 14, LINE);
    px += 1 + 14;
    c.text_mid(kRepoText, mono, px, cy, m.hover == H_Repo ? PAPER : MUTED);
    hit(x, H_Repo, px, top + 6, rw, 34);
  }
}

// The big green button. Returns its width.
float primary_button(Ctx& x, const Vals& v, float bx, float by) {
  Canvas& c = x.c;
  Font f = D(17, 0.02f);
  float tw = c.measure(v.primary, f).width;
  float w = 3 + 20 + (v.icon ? 22 + 10 : 0) + tw + 24 + 3, h = 62;
  bool on = v.primary_on, hover = on && x.m.hover == H_Primary, down = on && x.m.pressed == H_Primary;
  c.push(Matrix::Skew(-7, 0, D2D1::Point2F(bx + w / 2, by + h / 2)));
  float off = down ? 3.0f : 0.0f;
  if (on) c.fill(bx + 6, by + 6, w, h, VIOLET);
  c.box(bx + off, by + off, w, h, !on ? 0x2A2350 : hover ? 0xA2F552 : GREEN, 3, BLACK);
  uint32_t ink = on ? INK : MUTED;
  float ix = bx + off + 3 + 20, cy = by + off + h / 2;
  if (v.icon == 1) c.icon(kDownload, ix, cy - 11, 22, ink, 2.8f);
  if (v.icon == 2) c.icon(kPlay, ix, cy - 11, 22, ink, 2, 24, true);
  if (v.icon == 3) c.icon(kFolder, ix, cy - 11, 22, ink, 2.6f);
  if (v.icon) ix += 22 + 10;
  c.text_mid(v.primary, f, ix, cy, ink);
  if (on) hit(x, H_Primary, bx, by, w + 6, h + 6);
  c.pop();
  return w;
}

float ghost_button(Ctx& x, int id, const std::wstring& label, float bx, float by, float h, float pad, bool skew,
                   float fixed_w = 0, uint32_t text = PAPER, uint32_t edge = EDGE, uint32_t fill = 0xFFFFFFFF) {
  Canvas& c = x.c;
  Font f = T(13, 700, (skew || pad == 18) ? 0.06f : 0);
  float tw = c.measure(label, f).width;
  float w = fixed_w > 0 ? fixed_w : 2 + pad + tw + pad + 2;
  bool hover = x.m.hover == id, down = x.m.pressed == id;
  if (skew) c.push(Matrix::Skew(-7, 0, D2D1::Point2F(bx + w / 2, by + h / 2)));
  if (fill != 0xFFFFFFFF) c.fill(bx, by, w, h, fill);
  if (hover || down) c.fill(bx, by, w, h, PAPER, down ? 0.14f : 0.07f);
  c.border(bx, by, w, h, 2, hover ? PAPER : edge);
  c.text_mid(label, f, bx + (w - tw) / 2, by + h / 2, text);
  hit(x, id, bx, by, w, h);
  if (skew) c.pop();
  return w;
}

void version_box(Ctx& x, float bx, float by, float w, float h, const wchar_t* label, const std::wstring& number,
                 const std::wstring& note, uint32_t edge) {
  Canvas& c = x.c;
  c.box(bx, by, w, h, PANEL, 2, edge);
  float tx = bx + 2 + 14, ty = by + 2 + 10;
  Font lab = T(11, 600, 0.12f);
  ty += c.text(label, lab, tx, ty, MUTED) + 4;
  TextOpt num;
  num.line_h = 26 * 1.1f;
  ty += c.text(number, Mo(26, 700), tx, ty, PAPER, num) + 4;
  c.text(note, T(12), tx, ty, MUTED);
}

void notice_box(Ctx& x, const Vals& v, float bx, float by, float w, float* out_h) {
  Canvas& c = x.c;
  const float tx = bx + 2 + 16 + 24 + 12, tw = w - (tx - bx) - 16 - 2;
  Font title = T(16, 700), body = T(13);
  TextOpt wrap;
  wrap.wrap = true;
  wrap.max_w = tw;
  wrap.line_h = 13 * 1.45f;
  float th = c.line_h(title) + 4 + c.measure(v.notice_text, body, wrap).height;
  float h = 2 + 14 + (th < 24 ? 24 : th) + 14 + 2;
  uint32_t edge = v.notice_bad ? RED_EDGE : x.accent;
  c.box(bx, by, w, h, PANEL, 2, edge);
  c.icon(kWarn, bx + 2 + 16, by + 2 + 14, 24, v.notice_bad ? RED_TEXT : x.accent, 2.2f);
  float ty = by + 2 + 14;
  ty += c.text(v.notice_title, title, tx, ty, PAPER) + 4;
  c.text(v.notice_text, body, tx, ty, TEXT2, wrap);
  *out_h = h;
}

void downloading(Ctx& x, float top) {
  Canvas& c = x.c;
  const Model& m = x.m;
  const float left = 40, right = 580;
  // the three steps
  const wchar_t* labels[3] = {i18n::tr(L"Загрузка", L"Downloading"), i18n::tr(L"Проверка", L"Verifying"), m.pending == Pending::Uninstall ? i18n::tr(L"Удаление", L"Removing")
                                                        : m.pending == Pending::Launcher ? i18n::tr(L"Перезапуск", L"Restarting") : i18n::tr(L"Установка", L"Installing")};
  float sx = left;
  Font lab = T(12, 600);
  for (int i = 0; i < 3; ++i) {
    bool done = i < m.stage, active = i == m.stage;
    float tw = c.measure(labels[i], lab).width;
    float w = 2 + 5 + 20 + 8 + tw + 12 + 2;
    c.box(sx, top, w, 34, active ? 0x1B2A2A : PANEL, 2, active ? GREEN : LINE);
    c.fill(sx + 7, top + 7, 20, 20, active || done ? GREEN : LINE);
    if (done) {
      c.icon(kCheck, sx + 9, top + 9, 16, INK, 3);
    } else {
      wchar_t n[2] = {static_cast<wchar_t>(L'1' + i), 0};
      Font nf = Mo(11, 700);
      c.text_mid(n, nf, sx + 7 + (20 - c.measure(n, nf).width) / 2, top + 17, active ? INK : TEXT2);
    }
    c.text_mid(labels[i], lab, sx + 7 + 20 + 8, top + 17, active ? PAPER : done ? TEXT2 : MUTED);
    sx += w + 8;
  }
  // how far
  float y = top + 34 + 14;
  float share = m.stage > 0 ? 1.0f : m.total ? clamp01(static_cast<float>(static_cast<double>(m.got) / m.total)) : 0.0f;
  int pct = static_cast<int>(share * 100 + 0.5f);
  TextOpt big;
  big.line_h = 40;
  c.push(Matrix::Skew(-7, 0, D2D1::Point2F(left, y + 40)));
  c.text(std::to_wstring(pct) + L"%", D(40), left, y, PAPER, big);
  c.pop();
  std::wstring stage;
  if (m.stage == 0)
    stage = m.total ? megabytes(m.got) + i18n::tr(L" из ", L" of ") + megabytes(m.total) + i18n::tr(L" МБ", L" MB") : std::wstring(i18n::tr(L"мод уже в лаунчере", L"mod included in the launcher"));
  else if (m.stage == 1)
    stage = m.total ? i18n::tr(L"сверяю SHA-256", L"verifying SHA-256") : i18n::tr(L"проверяю, что внутри", L"checking package");
  else
    stage = m.pending == Pending::Uninstall ? i18n::tr(L"убираю файлы мода из папки игры", L"removing mod files")
            : m.pending == Pending::Launcher ? i18n::tr(L"меняю файл лаунчера", L"replacing the launcher") : i18n::tr(L"ставлю файлы в папку игры", L"installing in the game folder");
  Font sf = Mo(13, 500);
  c.text(stage, sf, right - c.measure(stage, sf).width, y + 40 - c.line_h(sf), TEXT2);
  // the canister of mutagen
  y += 40 + 14;
  const float tx = left + 34, ty = y + 2, tw = right - 40 - tx, th = 46;
  c.round_box(tx + 6, ty + 6, tw, th, 8, VIOLET, 0, 0);
  c.round_box(tx, ty, tw, th, 8, 0x120E28, 3, BLACK);
  const float ix = tx + 3, iy = ty + 3, iw = tw - 6, ih = th - 6;
  for (float t = 0; t < iw; t += 44) c.fill(ix + t, iy + ih - 12, 2, 12, PAPER, 0.24f);
  float lw = iw * share;
  if (lw > 0.5f) {
    c.fill(ix, iy, lw, ih, GREEN);
    float drift = static_cast<float>(std::fmod(m.time * 14.0, 96.0));
    const float bubbles[3][4] = {{18, 27, 3, 0.6f}, {52, 16, 2, 0.45f}, {78, 30, 2.4f, 0.22f}};
    for (float t = -96 + drift; t < lw; t += 96)
      for (int b = 0; b < 3; ++b) {
        float bx = t + bubbles[b][0];
        if (bx < 4 || bx > lw - 7) continue;
        c.ellipse(ix + bx, iy + bubbles[b][1] - 3, bubbles[b][2], bubbles[b][2], b == 2 ? INK : 0xFFFFFF, bubbles[b][3]);
      }
    if (lw > 26) c.round_box(ix + 10, iy + 5 - 3 + 3, lw - 20 - 3, 5, 2.5f, 0xFFFFFF, 0, 0);
    c.fill(ix + lw - 3, iy, 3, ih, BLACK);
  }
  for (int side = 0; side < 2; ++side) {
    float cxp = side == 0 ? tx - 22 : tx + tw + 22 - 26, cyp = ty - 9;
    c.round_box(cxp, cyp, 26, 64, 5, EDGE, 3, BLACK);
    c.ellipse(cxp + 13, cyp + 13, 3, 3, BLACK);
    c.ellipse(cxp + 13, cyp + 64 - 13, 3, 3, BLACK);
  }
  // where from, and the way out
  y += 2 + 46 + 8 + 14;
  Font cf = T(13, 700, 0.06f);
  float cw = 2 + 18 + c.measure(i18n::tr(L"ОТМЕНА", L"CANCEL"), cf).width + 18 + 2;
  TextOpt url;
  url.ellipsis = true;
  url.max_w = right - left - 16 - cw;
  c.text_mid(m.total ? std::wstring(kRepoText) + L"/releases/latest" : std::wstring(i18n::tr(L"tmnt2net-launcher.exe: мод внутри", L"tmnt2net-launcher.exe includes the mod")), Mo(12, 500),
             left, y + 22, MUTED, url);
  ghost_button(x, H_Cancel, i18n::tr(L"ОТМЕНА", L"CANCEL"), right - cw, y, 44, 18, false);
  y += 44 + 14;
  TextOpt note;
  note.wrap = true;
  note.max_w = right - left;
  note.line_h = 12 * 1.45f;
  c.text(m.pending == Pending::Uninstall ? std::wstring(i18n::tr(L"Файлы игры, её сохранения и настройки остаются на месте.", L"Your game, saves and settings stay in place."))
         : m.pending == Pending::Launcher ? i18n::tr(L"На GitHub вышла версия лаунчера ", L"Launcher version ") + m.rel.launcher_version +
                                                i18n::tr(L": лаунчер обновляет себя и перезапустится сам. Мод в папке игры при этом не меняется.", L" is available. The launcher will update and restart. Your installed mod will stay in place.")
                                          : std::wstring(i18n::tr(L"Перед установкой лаунчер попросит закрыть игру. Настройки и сохранения остаются.", L"Close the game when prompted. Your settings and saves will stay in place.")),
         T(12), left, y, MUTED, note);
}

// The news: a sheet of paper, a little askew, with its heading on a bandana tied at the sheet's top - the
// band in the launcher's accent (the bandana the player chose), its two ends flying off to the right. Each
// note is marked with a strip of a bandana, the four turtles' colours in turn. The sheet is as tall as
// what it says.
void paper(Ctx& x, const Vals& v) {
  Canvas& c = x.c;
  const Model& m = x.m;
  const float L = 620, W = 300, top = 48 + 26 + 30, limit = kH - 44 - 22;  // the sheet; its bottom goes no lower
  const float tx = L + 3 + 20, tw = W - 2 * (3 + 20);
  Font meta_f = Mo(12, 700), title_f = D(17), item_f = T(13), link_f = T(13, 700);
  TextOpt head;
  head.wrap = true;
  head.max_w = tw;
  head.line_h = 17 * 1.3f;
  const float mark_w = 13, mark_gap = 9;
  TextOpt item;
  item.wrap = true;
  item.max_w = tw - mark_w - mark_gap;
  item.line_h = 13 * 1.45f;
  // how much of the list there is room for (a long list: what does not fit is on GitHub)
  const float below = 12 + 2 + 10 + 28 + (v.copy ? 28.0f : 0.0f) + 14 + 3;  // the line, the links, the edge
  float h = 3 + 30 + c.line_h(meta_f) + 12 + c.measure(v.title, title_f, head).height + 12;
  size_t shown = 0;
  for (; shown < v.items.size(); ++shown) {
    const float ih = c.measure(v.items[shown], item_f, item).height + (shown ? 10.0f : 0.0f);
    if (top + h + ih + below > limit) break;
    h += ih;
  }
  h += below;

  c.push(Matrix::Rotation(1.2f, D2D1::Point2F(L + W / 2, top + h / 2)));
  c.fill(L + 8, top + 8, W, h, x.accent);
  c.box(L, top, W, h, PAPER, 3, BLACK);
  // dots thickening to the sheet's lower right corner
  const float r = L + W - 3, b = top + h - 3;
  for (int j = 0; j < 17; ++j)
    for (int i = 0; i < 17; ++i) {
      const float px = r - 136 + 4 + 8 * i, py = b - 136 + 4 + 8 * j;
      if (py < top + 6) continue;
      const float d = std::sqrt((r - px) * (r - px) + (b - py) * (b - py)) / 198.0f;
      const float al = clamp01(1 - d / 0.72f);
      if (al > 0.01f) c.ellipse(px, py, 1.6f, 1.6f, PINK, 0.22f * al);
    }
  // the words
  float y = top + 3 + 30;
  y += c.text(v.meta, meta_f, tx, y, 0x4A4466) + 12;
  y += c.text(v.title, title_f, tx, y, PINK, head) + 12;
  for (size_t i = 0; i < shown; ++i) {
    if (i) y += 10;
    c.push(Matrix::Skew(-18, 0, D2D1::Point2F(tx + mark_w / 2, y + 9)));
    c.box(tx, y + 5, mark_w, 8, kBandana[i & 3], 1.5f, BLACK);
    c.pop();
    y += c.text(v.items[i], item_f, tx + mark_w + mark_gap, y, PINK, item);
  }
  y += 12;
  c.dashed_h(tx, y, tw, 2, 6, 5, PINK, 0.4f);
  y += 2 + 10;
  // the links
  TextOpt under;
  under.underline = true;
  float lw = c.measure(v.link, link_f).width;
  bool hover = m.hover == H_PaperLink;
  c.text_mid(v.link, link_f, tx, y + 14, hover ? VIOLET : PINK, under);
  c.icon(kExternal, tx + lw + 6, y + 7, 14, hover ? VIOLET : PINK, 2.6f);
  hit(x, H_PaperLink, tx, y, lw + 6 + 14, 28);
  if (v.copy) {
    y += 28;
    const bool copied = m.copied_until != 0;
    const wchar_t* label = copied ? i18n::tr(L"Ссылка скопирована", L"Link copied") : i18n::tr(L"Скопировать ссылку для друзей", L"Copy link for friends");
    const float cw = c.measure(label, link_f).width;
    hover = m.hover == H_Copy;
    c.text_mid(label, link_f, tx, y + 14, hover ? VIOLET : PINK, under);
    c.icon(copied ? kCheck : kCopy, tx + cw + 6, y + 7, 14, hover ? VIOLET : PINK, 2.6f);
    hit(x, H_Copy, tx, y, cw + 6 + 14, 28);
  }
  // the bandana: the band with the heading sits on the sheet's top edge, the knot at its right end, the
  // two loose ends beyond it
  Font tab_f = D(13, 0.06f);
  const float lh = c.line_h(tab_f);
  const float bw = 3 + 14 + c.measure(v.tab, tab_f).width + 14 + 3, bh = 3 + 6 + lh + 5 + 3;
  const float bx = L + 3 + 12, by = top + 3 - bh * 0.62f;
  const float ends = 1.45f;  // (the ends as drawn for a band of 32: larger here, they are what the eye goes to)
  c.push(Matrix::Scale(ends, ends) * Matrix::Translation(bx + bw - 7, by + bh / 2 - 15 * ends));
  c.fill_path(kBandanaLow, x.accent);
  c.stroke_path(kBandanaLow, 2.5f / ends * 1.2f, BLACK);
  c.fill_path(kBandanaHigh, x.accent);
  c.stroke_path(kBandanaHigh, 2.5f / ends * 1.2f, BLACK);
  c.pop();
  c.box(bx, by, bw, bh, x.accent, 3, BLACK);
  c.fill(bx + 3, by + 3, bw - 6, 3, 0xFFFFFF, 0.28f);  // (the cloth's sheen along its upper edge)
  c.text_mid(v.tab, tab_f, bx + 3 + 14, by + 3 + 6 + lh / 2, PINK);
  // the knot
  const float kx = bx + bw - 2, ky = by + bh / 2;
  c.push(Matrix::Rotation(45, D2D1::Point2F(kx, ky)));
  c.round_box(kx - 7.5f, ky - 7.5f, 15, 15, 3, x.accent, 3, BLACK);
  c.pop();
  c.pop();
}

void hero(Ctx& x, const Vals& v) {
  Canvas& c = x.c;
  const Model& m = x.m;
  const float left = 40, right = 580, width = right - left;
  float y = 48 + 26;
  // the line above the title
  Font eyebrow = T(12, 600, 0.14f);
  float eh = c.line_h(eyebrow);
  stripes(c, left, y + eh / 2, 14, 6, 4);
  c.text(i18n::tr(L"СЕТЕВОЙ КООП · ДО 4 ИГРОКОВ", L"ONLINE CO-OP · UP TO 4 PLAYERS"), eyebrow, left + 4 * 14 + 3 * 4 + 10, y, MUTED);
  y += eh + 14;
  // the title
  TextOpt l1, l2;
  l1.line_h = 56;
  l2.line_h = 38;
  c.push(Matrix::Skew(-7, 0, D2D1::Point2F(left, y + 56 + 6 + 38)));
  c.text(L"TMNT 2", D(56), left + 4, y + 4, VIOLET, l1);
  c.text(L"TMNT 2", D(56), left, y, PAPER, l1);
  c.text(L"BATTLE NEXUS", D(38), left + 3, y + 62 + 3, DEEP, l2);
  c.text(L"BATTLE NEXUS", D(38), left, y + 62, GREEN, l2);
  c.pop();
  y += 56 + 6 + 38 + 22;

  if (m.screen == Screen::Downloading) {
    downloading(x, y);
  } else {
    if (v.offer) {
      const float bw = (width - 28 - 24) / 2;
      float bh = 2 + 10 + c.line_h(T(11, 600)) + 4 + 26 * 1.1f + 4 + c.line_h(T(12)) + 12 + 2;
      version_box(x, left, y, bw, bh, i18n::tr(L"УСТАНОВЛЕНО", L"INSTALLED"), v.installed, v.installed_note, LINE);
      if (v.arrow) c.icon(kArrow, left + bw + 12, y + bh / 2 - 14, 28, x.accent, 2.6f);
      if (v.equal) c.icon(kEqual, left + bw + 12, y + bh / 2 - 14, 28, GREEN, 2.6f);
      float rx = left + bw + 12 + 28 + 12;
      version_box(x, rx, y, bw, bh, v.latest_label.c_str(), v.latest, v.latest_note, v.latest_border);
      if (v.has_new) {
        Font bf = T(10, 700, 0.12f);
        float tw = c.measure(i18n::tr(L"НОВАЯ", L"NEW"), bf).width, bh2 = 2 + 2 + c.line_h(bf) + 2 + 2;
        float bx = rx + bw - 2 - 10 - (tw + 16 + 4);
        c.box(bx, y - 9, tw + 16 + 4, bh2, x.accent, 2, BLACK);
        c.text(i18n::tr(L"НОВАЯ", L"NEW"), bf, bx + 2 + 8, y - 9 + 2 + 2, PINK);
      }
      y += bh + 12;
      if (v.compat) {
        const float cy = y + 10;
        uint32_t ic = v.compat == 1 ? x.accent : v.compat == 2 ? GREEN : v.compat == 3 ? WAIT : v.compat == 4 ? RED_TEXT : MUTED;
        if (v.compat == 3) {
          c.push(Matrix::Rotation(static_cast<float>(std::fmod(m.time * 300.0, 360.0)), D2D1::Point2F(left + 9, cy)));
          c.icon(kSpin, left, cy - 9, 18, ic, 2.6f);
          c.pop();
        } else {
          c.icon(v.compat == 2 ? kCheck : v.compat == 5 ? kArrow : kWarn, left, cy - 9, 18, ic, v.compat == 2 ? 2.6f : 2.4f);
        }
        TextOpt one;
        one.ellipsis = true;
        one.max_w = width - 26;
        c.text_mid(v.compat_text, T(13), left + 18 + 8, cy, TEXT2, one);
      }
      y += 20 + 20;
    } else if (v.notice) {
      float nh = 0;
      notice_box(x, v, left, y, width, &nh);
      y += nh + 20;
    }
    // the buttons
    float pw = primary_button(x, v, left + 6, y);
    if (!v.secondary.empty()) ghost_button(x, H_Secondary, v.secondary, left + 6 + pw + 18, y, 62, 20, true);
    y += 62 + 16;
    TextOpt hint;
    hint.wrap = true;
    hint.max_w = width;
    hint.line_h = 12 * 1.45f;
    c.text(v.hint, T(12), left, y, m.has_game && !m.exe_ok && v.offer ? WAIT : MUTED, hint);
  }

  // the game folder, at the bottom
  const float cy = 48 + 508 - 28;
  c.icon(kFolder, left, cy - 9, 18, MUTED, 2.2f);
  Font lab = T(11, 600, 0.12f);
  float px = left + 18 + 10;
  c.text_mid(i18n::tr(L"ПАПКА ИГРЫ", L"GAME FOLDER"), lab, px, cy, MUTED);
  px += c.measure(i18n::tr(L"ПАПКА ИГРЫ", L"GAME FOLDER"), lab).width + 10;
  Font cf = T(13, 600);
  float cw = c.measure(i18n::tr(L"Изменить", L"Change"), cf).width + 16;
  TextOpt path;
  path.ellipsis = true;
  path.max_w = right - px - 10 - cw;
  Font pf = Mo(12, 500);
  float pwid = c.measure(v.path, pf).width;
  if (pwid > path.max_w) pwid = path.max_w;
  c.text_mid(v.path, pf, px, cy, PAPER, path);
  px += pwid + 10;
  TextOpt under;
  under.underline = true;
  c.text_mid(i18n::tr(L"Изменить", L"Change"), cf, px + 8, cy, m.hover == H_Folder ? PAPER : TEXT2, under);
  hit(x, H_Folder, px, cy - 22, cw, 44);

  paper(x, v);
}

// --- settings --------------------------------------------------------------------------------

struct Section {
  float x, y, w, cx, cw, cy;  // the box; where its content starts
};

Section section_begin(Ctx& x, float sx, float sy, float w, float h, const wchar_t* title) {
  Canvas& c = x.c;
  c.box(sx, sy, w, h, PANEL, 2, LINE);
  Section s{sx, sy, w, sx + 2 + 16, w - 4 - 32, sy + 2 + 14};
  s.cy += c.text(title, D(13, 0.06f), s.cx, s.cy, x.accent);
  return s;
}

void toggle_row(Ctx& x, int id, const wchar_t* label, bool on, float lx, float ty, float w) {
  Canvas& c = x.c;
  const float cy = ty + 22;
  c.text_mid(label, T(14), lx, cy, PAPER);
  const float bx = lx + w - 56, tx = bx, tyy = cy - 13;
  bool hover = x.m.hover == id;
  c.box(tx, tyy, 52, 26, on ? GREEN : 0x1F1840, 2, on ? BLACK : hover ? PAPER : EDGE);
  c.box(tx + 2 + (on ? 28 : 2), tyy + 2 + 2, 18, 18, PAPER, 2, BLACK);
  hit(x, id, bx, ty, 56, 44);
}

void swatch(Ctx& x, int index, float sx, float sy, const char* weapon) {
  Canvas& c = x.c;
  int id = H_Accent0 + index;
  bool on = (x.m.set.accent & 3) == index, hover = x.m.hover == id;
  c.push(Matrix::Skew(-7, 0, D2D1::Point2F(sx + 22, sy + 22)));
  if (on || hover) c.border(sx - 5, sy - 5, 54, 54, 3, PAPER, on ? 1.0f : 0.45f);
  c.box(sx, sy, 44, 44, kBandana[index], 3, BLACK);
  c.icon(weapon, sx + 8, sy + 8, 28, INK, 2.3f);
  hit(x, id, sx, sy, 44, 44);
  c.pop();
}

// Back, the title, and the pages' tabs at the right.
void settings_head(Ctx& x, float left, float top) {
  Canvas& c = x.c;
  const Model& m = x.m;
  Font bf = T(13, 700);
  float bw = 2 + 10 + 18 + 8 + c.measure(i18n::tr(L"Назад", L"Back"), bf).width + 14 + 2;
  bool hover = m.hover == H_Back;
  c.box(left, top, bw, 44, PANEL, 2, hover ? PAPER : EDGE);
  c.icon(kBack, left + 12, top + 13, 18, PAPER, 2.4f);
  c.text_mid(i18n::tr(L"Назад", L"Back"), bf, left + 12 + 18 + 8, top + 22, PAPER);
  hit(x, H_Back, left, top, bw, 44);
  TextOpt tl;
  tl.line_h = 30;
  Font tf = D(30);
  float tw = c.measure(i18n::tr(L"НАСТРОЙКИ", L"SETTINGS"), tf, tl).width, tx = left + bw + 18;
  c.push(Matrix::Skew(-7, 0, D2D1::Point2F(tx + tw / 2, top + 22)));
  c.text(i18n::tr(L"НАСТРОЙКИ", L"SETTINGS"), tf, tx + 3, top + 7 + 3, VIOLET, tl);
  c.text(i18n::tr(L"НАСТРОЙКИ", L"SETTINGS"), tf, tx, top + 7, PAPER, tl);
  c.pop();

  const wchar_t* names[4] = {i18n::tr(L"ЛАУНЧЕР", L"LAUNCHER"), i18n::tr(L"ГРАФИКА", L"GRAPHICS"), i18n::tr(L"ЗВУК", L"AUDIO"), i18n::tr(L"УПРАВЛЕНИЕ", L"CONTROLS")};
  Font nf = D(12, 0.06f);
  float widths[4], total = 3 * 10;
  for (int i = 0; i < 4; ++i) {
    widths[i] = 14 + c.measure(names[i], nf).width + 14;
    total += widths[i];
  }
  float px = kW - left - 6 - total;
  for (int i = 0; i < 4; ++i) {
    const float w = widths[i];
    const bool on = static_cast<int>(m.tab) == i, over = m.hover == H_Tab0 + i;
    c.push(Matrix::Skew(-7, 0, D2D1::Point2F(px + w / 2, top + 22)));
    if (on) {
      c.fill(px + 4, top + 4, w, 44, VIOLET);
      c.box(px, top, w, 44, x.accent, 3, BLACK);
    } else {
      if (over) c.fill(px, top, w, 44, PAPER, 0.07f);
      c.border(px, top, w, 44, 2, over ? PAPER : EDGE);
    }
    c.text_mid(names[i], nf, px + 14, top + 22, on ? PINK : PAPER);
    hit(x, H_Tab0 + i, px, top, w, 44);
    c.pop();
    px += w + 10;
  }
}

// ЛАУНЧЕР: updates, the network, the game and the mod, the launcher's own look.
void page_launcher(Ctx& x, float left, float top) {
  Canvas& c = x.c;
  const Model& m = x.m;
  const float col_w = (kW - 80 - 28) / 2.0f, x1 = left, x2 = left + col_w + 28;
  const float cw = col_w - 4 - 32;
  Font tiny = T(12);
  float h3 = c.line_h(D(13, 0.06f)), sm = c.line_h(tiny);
  float h_updates = 2 + 14 + h3 + 2 + 6 + 44 + 6 + 44 + 6 + 44 + 16 + 2;
  float h_net = 2 + 14 + h3 + 8 + sm + 8 + 44 + 8 + sm + 8 + 40 + 16 + 2;
  float row1 = h_updates > h_net ? h_updates : h_net;
  float h_game = 2 + 14 + h3 + 8 + 44 + 8 + 44 + 8 + 44 + 16 + 2;
  float h_look = 2 + 14 + h3 + 8 + sm + 8 + 56 + 8 + 44 + 16 + 2;
  float row2 = h_game > h_look ? h_game : h_look;
  float y1 = top + 44 + 16, y2 = y1 + row1 + 16;

  // updates
  Section s = section_begin(x, x1, y1, col_w, row1, i18n::tr(L"ОБНОВЛЕНИЯ", L"UPDATES"));
  float y = s.cy + 2 + 6;
  toggle_row(x, H_Toggle1, i18n::tr(L"Проверять при запуске", L"Check on startup"), m.set.auto_check, s.cx, y, cw);
  y += 44 + 6;
  toggle_row(x, H_Toggle4, i18n::tr(L"Обновлять лаунчер при запуске", L"Update launcher on startup"), m.set.auto_self, s.cx, y, cw);
  y += 44 + 6;
  toggle_row(x, H_Toggle2, i18n::tr(L"Ставить обновления мода без вопроса", L"Install mod updates automatically"), m.set.auto_install, s.cx, y, cw);

  // the network
  s = section_begin(x, x2, y1, col_w, row1, i18n::tr(L"СЕТЬ", L"NETWORK"));
  y = s.cy + 8;
  c.text(i18n::tr(L"Прокси для GitHub — если он не открывается напрямую", L"Proxy for GitHub if a direct connection fails"), tiny, s.cx, y, MUTED);
  y += sm + 8;
  const wchar_t* modes[3] = {i18n::tr(L"Авто", L"Auto"), i18n::tr(L"Нет", L"Off"), i18n::tr(L"Свой", L"Custom")};
  const float seg = (cw - 16) / 3;
  for (int i = 0; i < 3; ++i) {
    bool on = m.set.proxy == i;
    ghost_button(x, H_ProxyAuto + i, modes[i], s.cx + i * (seg + 8), y, 44, 0, false, seg, on ? INK : PAPER, on ? BLACK : EDGE,
                 on ? GREEN : PANEL);
  }
  y += 44 + 8;
  c.text(m.set.proxy == 0 ? i18n::tr(L"Авто: как в Windows, а если не выходит — VPN-клиент на этом ПК", L"Auto uses Windows settings, then a local VPN client")
                          : m.set.proxy == 1 ? i18n::tr(L"Нет: только напрямую", L"Off uses a direct connection") : i18n::tr(L"Адрес своего прокси (HTTP)", L"Custom HTTP proxy address"),
         tiny, s.cx, y, MUTED);
  y += sm + 8;
  bool own = m.set.proxy == 2;
  c.box(s.cx, y, cw, 40, 0x0C0A18, 2, m.proxy_focus ? PAPER : m.hover == H_ProxyField ? TEXT2 : EDGE);
  Font pf = Mo(13, 500);
  if (m.set.proxy_addr.empty() && !m.proxy_focus) {
    c.text_mid(i18n::tr(L"адрес:порт", L"address:port"), pf, s.cx + 2 + 12, y + 20, MUTED, {}, 0.7f);
  } else {
    TextOpt clip;
    clip.max_w = cw - 28;
    clip.ellipsis = true;
    c.text_mid(m.set.proxy_addr, pf, s.cx + 2 + 12, y + 20, own ? PAPER : MUTED, clip);
    if (m.proxy_focus && std::fmod(m.time, 1.0) < 0.55) {
      float caret = s.cx + 2 + 12 + c.measure(m.set.proxy_addr, pf).width + 1;
      if (caret < s.cx + cw - 12) c.fill(caret, y + 11, 2, 18, PAPER);
    }
  }
  hit(x, H_ProxyField, s.cx, y, cw, 40);

  // the game and the mod
  s = section_begin(x, x1, y2, col_w, row2, i18n::tr(L"ИГРА И МОД", L"GAME AND MOD"));
  y = s.cy + 8;
  c.icon(kFolder, s.cx, y + 13, 18, MUTED, 2.2f);
  Font cf = T(13, 600);
  float chw = c.measure(i18n::tr(L"Изменить", L"Change"), cf).width + 8;
  TextOpt path;
  path.ellipsis = true;
  path.max_w = cw - 28 - 10 - chw;
  c.text_mid(m.has_game ? m.set.game_dir : i18n::tr(L"(папка не выбрана)", L"(no folder selected)"), Mo(12, 500), s.cx + 28, y + 22, PAPER, path);
  TextOpt under;
  under.underline = true;
  c.text_mid(i18n::tr(L"Изменить", L"Change"), cf, s.cx + cw - chw + 4, y + 22, m.hover == H_FolderSettings ? PAPER : TEXT2, under);
  hit(x, H_FolderSettings, s.cx + cw - chw, y, chw, 44);
  y += 44 + 8;
  const float half = (cw - 8) / 2;
  ghost_button(x, H_OpenLog, i18n::tr(L"Открыть журнал", L"Open log"), s.cx, y, 44, 0, false, half);
  ghost_button(x, H_DesyncLogs, i18n::tr(L"Журналы рассинхрона", L"Desync logs"), s.cx + half + 8, y, 44, 0, false, half);
  y += 44 + 8;
  ghost_button(x, H_Reinstall, i18n::tr(L"Переустановить мод", L"Reinstall mod"), s.cx, y, 44, 0, false, half);
  if (m.confirm_uninstall)
    ghost_button(x, H_Uninstall, i18n::tr(L"Точно удалить?", L"Confirm removal?"), s.cx + half + 8, y, 44, 0, false, half, PAPER, RED_TEXT, RED_EDGE);
  else
    ghost_button(x, H_Uninstall, i18n::tr(L"Удалить мод", L"Remove mod"), s.cx + half + 8, y, 44, 0, false, half, RED_TEXT, RED_EDGE);

  // the launcher itself
  s = section_begin(x, x2, y2, col_w, row2, i18n::tr(L"ЛАУНЧЕР", L"LAUNCHER"));
  y = s.cy + 8;
  c.text(i18n::tr(L"Цвет повязки — цвет акцентов лаунчера", L"Bandana color sets the launcher accent"), tiny, s.cx, y, MUTED);
  y += sm + 8;
  const char* weapons[4] = {kKatana, kSai, kBo, kNunchaku};
  for (int i = 0; i < 4; ++i) swatch(x, i, s.cx + 8 + i * (44 + 18), y + 6, weapons[i]);
  y += 56 + 8;
  toggle_row(x, H_Toggle3, i18n::tr(L"Закрывать лаунчер, когда игра запущена", L"Close launcher when the game starts"), m.set.close_on_play, s.cx, y, cw);
}

// --- the game's settings: ГРАФИКА, ЗВУК, УПРАВЛЕНИЕ --------------------------------------------------

// A value with an arrow at each side.
void stepper(Ctx& x, int id_prev, int id_next, const std::wstring& value, float sx, float sy, float w, float h, bool on) {
  Canvas& c = x.c;
  c.box(sx, sy, w, h, FIELD, 2, on ? EDGE : LINE);
  const int ids[2] = {id_prev, id_next};
  for (int side = 0; side < 2; ++side) {
    const float bx = side == 0 ? sx + 2 : sx + w - 2 - 40;
    const bool over = on && x.m.hover == ids[side], down = on && x.m.pressed == ids[side];
    if (over || down) c.fill(bx, sy + 2, 40, h - 4, PAPER, down ? 0.16f : 0.08f);
    c.icon(side == 0 ? kPrev : kNext, bx + 11, sy + (h - 18) / 2, 18, on ? PAPER : DIM, 2.8f);
    c.fill(side == 0 ? sx + 42 : sx + w - 44, sy + 2, 2, h - 4, LINE);
    if (on) hit(x, ids[side], side == 0 ? sx : sx + w - 44, sy, 44, h);
  }
  Font f = T(13, 700);
  TextOpt one;
  one.ellipsis = true;
  one.max_w = w - 88 - 8;
  float tw = c.measure(value, f).width;
  if (tw > one.max_w) tw = one.max_w;
  c.text_mid(value, f, sx + (w - tw) / 2, sy + h / 2, on ? PAPER : DIM, one);
}

// One of the buttons that stand in a row, the chosen one lit.
void seg_button(Ctx& x, int id, const wchar_t* label, float bx, float by, float w, float h, bool chosen, bool on) {
  Canvas& c = x.c;
  const bool over = on && x.m.hover == id, down = on && x.m.pressed == id;
  c.fill(bx, by, w, h, chosen ? (on ? GREEN : LINE) : PANEL);
  if (!chosen && (over || down)) c.fill(bx, by, w, h, PAPER, down ? 0.14f : 0.07f);
  c.border(bx, by, w, h, 2, chosen ? BLACK : over ? PAPER : on ? EDGE : LINE);
  Font f = T(13, 700);
  c.text_mid(label, f, bx + (w - c.measure(label, f).width) / 2, by + h / 2, chosen ? (on ? INK : TEXT2) : on ? PAPER : DIM);
  if (on) hit(x, id, bx, by, w, h);
}

// A sound level: quieter, ten blocks, louder. Ends at `right`.
void level(Ctx& x, gset::Row r, float right, float sy, float h, bool on) {
  Canvas& c = x.c;
  const int base = H_Row + r * kRowParts, v = gset::value(r);
  const float bw = 13, gap = 4, blocks = gset::kLevelMax * bw + (gset::kLevelMax - 1) * gap;
  const float plus = right - 44, first = plus - 8 - 4 - blocks, minus = first - 4 - 8 - 44;
  const struct {
    int id;
    float bx;
    const char* icon;
  } ends[2] = {{base + P_Minus, minus, kMinus}, {base + P_Plus, plus, kPlus}};
  for (const auto& e : ends) {
    const bool over = on && x.m.hover == e.id, down = on && x.m.pressed == e.id;
    if (over || down) c.fill(e.bx, sy, 44, h, PAPER, down ? 0.14f : 0.07f);
    c.border(e.bx, sy, 44, h, 2, over ? PAPER : on ? EDGE : LINE);
    c.icon(e.icon, e.bx + 13, sy + (h - 18) / 2, 18, on ? PAPER : DIM, 2.8f);
    if (on) hit(x, e.id, e.bx, sy, 44, h);
  }
  const float cy = sy + h / 2;
  for (int i = 1; i <= gset::kLevelMax; ++i) {
    const float bx = first + (i - 1) * (bw + gap);
    const bool lit = i <= v, over = on && x.m.hover == base + P_Item + i;
    c.push(Matrix::Skew(-12, 0, D2D1::Point2F(bx + bw / 2, cy)));
    c.box(bx, cy - 11, bw, 22, lit ? (on ? GREEN : LINE) : TRACK, 2, lit && on ? BLACK : over ? PAPER : on ? EDGE : LINE);
    c.pop();
    if (on) hit(x, base + P_Item + i, bx - gap / 2, sy, bw + gap, h);
  }
}

// A row of the game's settings: its name, and at the right what sets it.
void game_row(Ctx& x, gset::Row r, float lx, float ty, float w, float h) {
  Canvas& c = x.c;
  const bool on = gset::usable(r);
  const int base = H_Row + r * kRowParts;
  c.text_mid(gset::label(r), T(14), lx, ty + h / 2, on ? PAPER : DIM);
  switch (gset::kind(r)) {
    case gset::Kind::Choice:
      stepper(x, base + P_Prev, base + P_Next, gset::name(r, gset::value(r)), lx + w - 220, ty, 220, h, on);
      break;
    case gset::Kind::Level:
      level(x, r, lx + w, ty, h, on);
      break;
    case gset::Kind::Pair: {
      const float half = (240 - 8) / 2.0f;
      for (int i = 0; i < 2; ++i)
        seg_button(x, base + P_Item + i, gset::name(r, i).c_str(), lx + w - 240 + i * (half + 8), ty, half, h, gset::value(r) == i, on);
      break;
    }
  }
}

// The line under a page: a note at the left, "По умолчанию" at the right. It stands on the dark ground
// under the arena, whatever the height of the boxes above.
void page_foot(Ctx& x, float left, const std::wstring& note, uint32_t rgb, bool reset_on) {
  Canvas& c = x.c;
  const float y = kH - 44 - 5 - 44;
  Font bf = T(13, 700);
  const float bw = 2 + 16 + c.measure(i18n::tr(L"По умолчанию", L"Reset defaults"), bf).width + 16 + 2, right = kW - left;
  TextOpt wrap;
  wrap.wrap = true;
  wrap.max_w = right - bw - 20 - (left + 18 + 10);
  wrap.line_h = 12 * 1.45f;
  const float nh = c.measure(note, T(12), wrap).height, ny = y + (44 - nh) / 2;
  c.push(Matrix::Scale(18.0f / 24, 18.0f / 24) * Matrix::Translation(left, ny));
  c.ring(12, 12, 9, 2.2f, rgb);
  c.stroke_path(kNote, 2.2f, rgb);
  c.pop();
  c.text(note, T(12), left + 18 + 10, ny, rgb, wrap);
  if (reset_on) {
    ghost_button(x, H_Reset, i18n::tr(L"По умолчанию", L"Reset defaults"), right - bw, y, 44, 16, false);
  } else {
    c.border(right - bw, y, bw, 44, 2, LINE);
    c.text_mid(i18n::tr(L"По умолчанию", L"Reset defaults"), bf, right - bw + 18, y + 22, DIM);
  }
}

const wchar_t* no_mod_notice() {
  return i18n::tr(L"Мод не установлен. Эти настройки появятся вместе с ним: они хранятся в tmnt2net.ini в папке игры.", L"Install the mod first. These settings are stored in tmnt2net.ini in your game folder.");
}

// ГРАФИКА and ЗВУК: two boxes of rows.
void page_game(Ctx& x, float left, float top, bool sound) {
  Canvas& c = x.c;
  struct Group {
    const wchar_t* name;
    int from, to;
    std::wstring note;
    uint32_t note_rgb;
  };
  const wchar_t *old_levels = gset::needs_mod(gset::kMusic), *old_mode = gset::needs_mod(gset::kSoundMode);
  const Group groups[2][2] = {
      {{i18n::tr(L"ЭКРАН", L"DISPLAY"), gset::kMode, gset::kFirstPicture, L"", MUTED}, {i18n::tr(L"КАРТИНКА", L"PICTURE"), gset::kFirstPicture, gset::kFirstSound, L"", MUTED}},
      {{i18n::tr(L"ГРОМКОСТЬ", L"VOLUME"), gset::kFirstSound, gset::kFirstGame,
        old_levels ? std::wstring(i18n::tr(L"Громкость из лаунчера понимает мод ", L"Volume controls require mod ")) + old_levels + i18n::tr(L" и новее: обновите мод.", L" or later. Update the mod.")
                   : std::wstring(i18n::tr(L"Громкость и режим звука запоминает мод: сама игра хранит их только в сохранении.", L"The mod saves your audio settings between sessions.")),
        old_levels ? WAIT : MUTED},
       {i18n::tr(L"ЗВУЧАНИЕ", L"SOUND"), gset::kFirstGame, gset::kRows,
        old_mode ? std::wstring(i18n::tr(L"Режим звука из лаунчера понимает мод ", L"Sound mode requires mod ")) + old_mode + i18n::tr(L" и новее: обновите мод.", L" or later. Update the mod.")
                 : std::wstring(i18n::tr(L"В сетевой игре игра не останавливается никогда — и в фоне тоже.", L"Online games keep running in the background.")),
        old_mode ? WAIT : MUTED}}};
  const Group* page = groups[sound ? 1 : 0];
  const float col_w = (kW - 2 * left - 28) / 2.0f, cw = col_w - 4 - 32;
  const int most = std::max(page[0].to - page[0].from, page[1].to - page[1].from);
  // (seven rows in a box: they stand a little closer than the six the page was drawn for)
  const float row_h = most > 6 ? 40.0f : 44.0f, row_gap = most > 6 ? 4.0f : 6.0f;
  const float h3 = c.line_h(D(13, 0.06f));
  TextOpt wrap;
  wrap.wrap = true;
  wrap.max_w = cw;
  wrap.line_h = 12 * 1.45f;
  float box_h = 0;
  for (int i = 0; i < 2; ++i) {
    const int n = page[i].to - page[i].from;
    float h = 2 + 14 + h3 + 2 + 6 + n * row_h + (n - 1) * row_gap + 14 + 2;
    if (!page[i].note.empty()) h += row_gap + 4 + c.measure(page[i].note, T(12), wrap).height;
    box_h = std::max(box_h, h);
  }
  const float y1 = top + 44 + 16;
  for (int i = 0; i < 2; ++i) {
    Section s = section_begin(x, left + i * (col_w + 28), y1, col_w, box_h, page[i].name);
    float y = s.cy + 2 + 6;
    for (int r = page[i].from; r < page[i].to; ++r) {
      game_row(x, static_cast<gset::Row>(r), s.cx, y, cw, row_h);
      y += row_h + row_gap;
    }
    if (!page[i].note.empty()) c.text(page[i].note, T(12), s.cx, y + 4, page[i].note_rgb, wrap);
  }
  const bool mod = gset::has_mod();
  const wchar_t* note = !mod ? no_mod_notice()
                        : sound ? i18n::tr(L"Громкость и режим звука — те же, что в игре: ОПЦИИ → ЗВУК. Заставки и игра в фоне — НАСТРОЙКИ МОДА в главном меню игры. Действует со следующего запуска игры.", L"Volume and sound mode are in Options → Sound. Intros and background play are in Mod Settings. Changes take effect on the next game launch.")
                                : i18n::tr(L"Настройки мода из tmnt2net.ini — те же строки, что в игре: ОПЦИИ → ЭКРАН. Действуют со следующего запуска игры.", L"These settings match Options → Display in the game and are stored in tmnt2net.ini. They take effect on the next game launch.");
  page_foot(x, left, note, mod ? MUTED : WAIT, mod);
}

// УПРАВЛЕНИЕ: who plays at the keyboard, the layout, a cell for every action's key.
void page_controls(Ctx& x, float left, float top) {
  Canvas& c = x.c;
  const Model& m = x.m;
  const bool on = gset::has_mod(), two = gset::keyboard_players() == 2;
  const int rows = two ? 4 : 5;
  const float cell_gap = two ? 6.0f : 4.0f, grid_h = rows * 44 + (rows - 1) * cell_gap;
  const float h3 = c.line_h(D(13, 0.06f)), y1 = top + 44 + 16;
  const float box_h = 2 + 14 + h3 + 10 + 44 + 10 + 2 + 10 + grid_h + 14 + 2;
  Section s = section_begin(x, left, y1, kW - 2 * left, box_h, i18n::tr(L"КЛАВИАТУРА И МЫШЬ", L"KEYBOARD AND MOUSE"));
  float y = s.cy + 10;
  const float half = (240 - 8) / 2.0f;
  seg_button(x, H_KeysOne, i18n::tr(L"Один игрок", L"One player"), s.cx, y, half, 44, !two, on);
  seg_button(x, H_KeysTwo, i18n::tr(L"Двое", L"Two"), s.cx + half + 8, y, half, 44, two, on);
  if (two) {
    const wchar_t* legend = i18n::tr(L"левая половина клавиатуры · правая половина", L"left half of keyboard · right half");
    c.text_mid(legend, T(13), s.cx + s.cw - c.measure(legend, T(13)).width, y + 22, TEXT2);
  } else {
    const wchar_t* names[3] = {i18n::tr(L"Как в игре", L"Game default"), i18n::tr(L"WASD + мышь", L"WASD + mouse"), i18n::tr(L"Своя", L"Custom")};
    stepper(x, H_LayoutPrev, H_LayoutNext, names[gset::layout() % 3], s.cx + s.cw - 220, y, 220, 44, on);
    c.text_mid(i18n::tr(L"Раскладка", L"Layout"), T(14), s.cx + s.cw - 220 - 14 - c.measure(i18n::tr(L"Раскладка", L"Layout"), T(14)).width, y + 22, on ? PAPER : DIM);
  }
  y += 44 + 10;
  c.fill(s.cx, y, s.cw, 2, LINE);
  y += 2 + 10;
  const float col_w = (s.cw - 2 * 28) / 3;
  Font kf = Mo(12, 700);
  if (two) {
    for (int i = 0; i < gset::kHalfRows; ++i) {
      const float cx = s.cx + (i / rows) * (col_w + 28), cy = y + (i % rows) * (44 + cell_gap);
      c.text_mid(gset::half_label(i), T(14), cx, cy + 22, on ? PAPER : DIM);
      const std::wstring keys = gset::half_keys(i);
      const float bx = cx + col_w - 150;
      c.border(bx, cy, 150, 44, 2, LINE);
      c.text_mid(keys, kf, bx + (150 - c.measure(keys, kf).width) / 2, cy + 22, on ? TEXT2 : DIM);
    }
  } else {
    for (int a = 0; a < gset::kKeyActions; ++a) {
      const float cx = s.cx + (a / rows) * (col_w + 28), cy = y + (a % rows) * (44 + cell_gap);
      const bool waiting = on && m.capture == a, over = on && m.hover == H_Key + a;
      c.text_mid(gset::action_label(a), T(14), cx, cy + 22, on ? PAPER : DIM);
      const float bx = cx + col_w - 128;
      c.box(bx, cy, 128, 44, waiting ? 0x241C52 : FIELD, 2, waiting ? x.accent : over ? PAPER : on ? EDGE : LINE);
      const std::wstring text = waiting ? std::wstring(i18n::tr(L"нажмите…", L"press…")) : gset::key_name(gset::key_code(a));
      TextOpt one;
      one.ellipsis = true;
      one.max_w = 128 - 16;
      float tw = c.measure(text, kf).width;
      if (tw > one.max_w) tw = one.max_w;
      c.text_mid(text, kf, bx + (128 - tw) / 2, cy + 22, waiting ? x.accent : on ? PAPER : DIM, one);
      if (on) hit(x, H_Key + a, bx, cy, 128, 44);
    }
  }
  const wchar_t* note = !on ? no_mod_notice()
                        : m.capture >= 0 ? i18n::tr(L"Нажмите клавишу или кнопку мыши: правую, боковую — или левую по этой же ячейке. Esc — отмена.", L"Press a key or mouse button. For left click, click the same cell again. Esc cancels.")
                        : two ? i18n::tr(L"Двое за одной клавиатурой: у каждой половины свои постоянные клавиши. Enter и Esc остаются для меню. Кнопки геймпада настраиваются в игре.", L"Each player uses one half of the keyboard. Enter and Esc still work in menus. Configure controllers in the game.")
                              : i18n::tr(L"Клавиши — те же, что в игре: ОПЦИИ → УПРАВЛЕНИЕ. Стрелки, Enter и Esc работают всегда. По сети каждый играет этими клавишами. Кнопки геймпада настраиваются в игре.", L"These bindings match Options → Controls. Arrows, Enter and Esc always work. Online players use their own bindings. Configure controllers in the game.");
  page_foot(x, left, note, !on ? WAIT : m.capture >= 0 ? TEXT2 : MUTED, on);
}

void settings(Ctx& x) {
  const float left = 40, top = 48 + 20;
  settings_head(x, left, top);
  switch (x.m.tab) {
    case Tab::Graphics: page_game(x, left, top, false); break;
    case Tab::Sound: page_game(x, left, top, true); break;
    case Tab::Controls: page_controls(x, left, top); break;
    default: page_launcher(x, left, top); break;
  }
}

}  // namespace

bool primary_enabled(const Model& m) { return vals(m).primary_on; }
std::wstring link_url(const Model& m) { return vals(m).link_url; }

void draw(gfx::Canvas& c, const Model& m, std::vector<Hit>* hits) {
  if (hits) hits->clear();
  Ctx x{c, m, hits, kBandana[m.set.accent & 3]};
  c.cached(1, kW, kH, background);
  Vals v = vals(m);
  header(x);
  if (m.screen == Screen::Settings) settings(x);
  else hero(x, v);
  footer(x, v);
}

// The screens as the design shows them.
bool demo(const std::wstring& screen, Model& m) {
  m = Model{};
  m.has_game = true;
  m.set.game_dir = L"D:\\Games\\TMNT 2 - Battle Nexus";
  m.inst.present = true;
  m.inst.version = L"0.16.7";
  m.inst.protocol = 14;
  m.rel.known = m.rel.full = true;
  m.rel.version = L"0.17.0";
  m.rel.protocol = 15;
  m.rel.date = i18n::tr(L"20 ноября 2026", L"20 November 2026");
  m.rel.title = i18n::tr(L"Ровная игра по сети", L"Smoother online play");
  m.rel.notes = {i18n::tr(L"Чужой высокий пинг больше не тормозит игру у всех.", L"High ping affects only the player with the slow connection."), i18n::tr(L"Враги рядом с любым игроком дерутся как обычно.", L"Enemies fight normally near any player."),
                 i18n::tr(L"Alt+Tab больше не останавливает сетевую игру.", L"Alt+Tab keeps the session running.")};
  m.rel.date_iso = m.rel.date;
  m.rel.title_en = m.rel.title;
  m.rel.notes_en = m.rel.notes;
  m.rel.pkg_name = L"tmnt2net-launcher.exe";
  m.rel.pkg_size = 5900000;
  m.rel.pkg_sha256 = "x";
  m.pack.known = true;
  m.pack.version = L"0.16.7";
  m.pack.protocol = 14;
  m.pack.title = i18n::tr(L"Перепроверка 0.16.6", L"Follow-up to 0.16.6");
  m.pack.notes = {i18n::tr(L"Убран остаток прошлой сессии: игра не путает, кто вошёл посреди игры.", L"New sessions correctly identify players who join mid-game."),
                  i18n::tr(L"Сообщение «игра идёт медленно» не появляется зря в начале сессии.", L"No more false slow game warnings at the start of a session.")};
  m.pack.title_en = m.pack.title;
  m.pack.notes_en = m.pack.notes;
  m.set.notes_version = L"0.16.7";
  m.set.notes_title = i18n::tr(L"Перепроверка 0.16.6", L"Follow-up to 0.16.6");
  m.set.notes = {i18n::tr(L"Убран остаток прошлой сессии: игра не путает, кто вошёл посреди игры.", L"New sessions correctly identify players who join mid-game."),
                 i18n::tr(L"Сообщение «игра идёт медленно» не появляется зря в начале сессии.", L"No more false slow game warnings at the start of a session.")};
  m.total = 5900000;
  m.got = static_cast<uint64_t>(5900000 * 0.62);
  if (screen == L"update") {
    m.screen = Screen::Update;
  } else if (screen == L"downloading") {
    m.screen = Screen::Downloading;
    m.pending = Pending::Install;
  } else if (screen == L"ready") {
    m.screen = Screen::Ready;
    m.inst.version = L"0.17.0";
    m.inst.protocol = 15;
  } else if (screen == L"checking") {
    m.screen = Screen::Checking;
    m.rel = Release{};
  } else if (screen == L"install") {
    m.screen = Screen::Install;
    m.inst = Installed{};
  } else if (screen == L"nogame") {
    m.screen = Screen::NoGame;
    m.has_game = false;
    m.inst = Installed{};
  } else if (screen == L"offline") {
    m.screen = Screen::Offline;
    m.rel = Release{};
  } else if (screen == L"blocked") {
    m.screen = Screen::Offline;
    m.rel.full = false;
    m.assets_blocked = true;
  } else if (screen == L"running") {
    m.screen = Screen::Running;
    m.pending = Pending::Install;
  } else if (screen == L"problem") {
    m.screen = Screen::Problem;
    m.problem_title = i18n::tr(L"Файл повреждён", L"Corrupt file");
    m.problem_text = i18n::tr(L"Контрольная сумма скачанного файла не совпала с той, что указана в релизе. Файл удалён — скачайте его ещё раз.", L"The checksum did not match the release. The file was removed. Please download it again.");
    m.problem_primary = i18n::tr(L"СКАЧАТЬ ЗАНОВО", L"DOWNLOAD AGAIN");
    m.problem_secondary = i18n::tr(L"НАЗАД", L"BACK");
  } else if (screen == L"settings") {
    m.screen = Screen::Settings;
    m.back = Screen::Update;
  } else if (screen == L"selfupdate") {  // at its start the launcher found a newer one and takes it by itself
    m.screen = Screen::Downloading;
    m.pending = Pending::Launcher;
    m.inst.version = L"0.17.0";
    m.inst.protocol = 15;
    m.pack = m.rel;
    m.rel.launcher_version = L"1.3.1";
  } else if (screen == L"graphics" || screen == L"sound" || screen == L"controls" || screen == L"controls2" ||
             screen == L"capture") {
    m.screen = Screen::Settings;
    m.back = Screen::Ready;
    m.inst.version = L"0.17.3";
    m.inst.protocol = 16;
    m.tab = screen == L"graphics" ? Tab::Graphics : screen == L"sound" ? Tab::Sound : Tab::Controls;
    gset::load_canned(screen == L"controls2");
    if (screen == L"capture") m.capture = 6;
  } else {
    return false;
  }
  return true;
}

}  // namespace view
}  // namespace lz
