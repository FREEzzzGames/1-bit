#pragma once
#include <stdint.h>
struct Crew {const char* name;const char* role;const char* bio;};
struct Clue {uint8_t x,y;const char* label;const char* note;};
struct Scene {const char* title;const char* time;const char* tag;Clue c[3];};
static const Crew crewRU[9]={
{"ГАЛИНА МОРОЗОВА","МЕДИК","ТЁМНЫЕ ВОЛОСЫ, ПОВЯЗКА С КРЕСТОМ И МЕДИЦИНСКАЯ СУМКА."},
{"РОМАН ЗОРИН","СТРАЖ","КОЖАНАЯ ФУРАЖКА, КРУГЛЫЙ ЖЕТОН. ДЕЖУРИТ У ЗАТВОРА."},
{"АЛИНА ПЕТРОВА","КУРЬЕР","КОРОТКИЕ ВОЛОСЫ, БРЕЗЕНТОВАЯ СУМКА, СВЁРНУТАЯ КАРТА."},
{"ОЛЬГА ГРОМОВА","БОТАНИК","КОСА, КРУГЛЫЕ ОЧКИ, БЛОКНОТ С КАТАЛОГОМ СЕМЯН."},
{"ФЁДОР СОКОЛОВ","НАЧАЛЬНИК","БОРОДА, КАРМАННЫЕ ЧАСЫ. ХРАНИТ ЖУРНАЛ СТАНЦИИ 47."},
{"МИХАИЛ АНТОНОВ","МЕХАНИК","СЕДЫЕ ВОЛОСЫ, ОЧКИ НА ЛБУ, ГРЯЗНЫЕ ПЕРЧАТКИ."},
{"НИКОЛАЙ БЕЛОВ","РАДИСТ","МОЛОДОЙ, НАУШНИКИ, ПОЛОСАТЫЙ ВЯЗАНЫЙ ШАРФ."},
{"ИРИНА ЛЕБЕДЕВА","АРХИВАРИУС","КЛЕТЧАТЫЙ ШАРФ, КЛЮЧИ. ВЕДЁТ РЕЕСТР ЖИТЕЛЕЙ."},
{"ПАВЕЛ КРЫЛОВ","ДИСПЕТЧЕР 09","БЕЛАЯ ПОВЯЗКА, ЖЕТОН 09. НЕ В РЕЕСТРЕ 47."},
};
static const char* fatesRU[9]={"СПАСЛА СЕМЕНА","ВЫВЕЗЛА БОЛЬНЫХ","ПОСЛАЛ СИГНАЛ","ВЕЛА ГРУППУ","РАНЕН","БЕЗ СОЗНАНИЯ","ОСТАЛСЯ ДО КОНЦА","ОТРЕЗАН","СМЕНИЛА РЕЕСТР"};
static const char* eventsRU[4]={"ПОЕЗД УШЁЛ","ПРОБА ВОДЫ","ЛОЖНЫЙ СИГНАЛ","ПЕРЕХОД В САД"};
static const Scene storyRU[16]={
{"КАБИНЕТ 47","19:02","ФИГУРА A",{
{72,153,"ЧАСЫ","КАРМАННЫЕ ЧАСЫ. БОРОДАТЫЙ МУЖЧИНА ДЕРЖИТ ЖУРНАЛ."},
{75,189,"ЖУРНАЛ","ПРИКАЗ: НАЧАЛЬНИК ОСТАНЕТСЯ, ПОКА ВСЕ НЕ УЙДУТ."},
{38,55,"СТЕНА","СТАНЦИЯ 47. 19:02. НОЧНОЕ ДЕЖУРСТВО ЕЩЁ ИДЁТ."},
}},
{"КАБИНЕТ ПОСЛЕ","20:16","КОНТЕКСТ",{
{79,189,"СТОЛ","В ЖУРНАЛЕ: ПОСЛЕДНИЙ ЧЕЛОВЕК УШЁЛ С ПЛАТФОРМЫ. КАБИНЕТ ПУСТ."},
{82,182,"ЧАСЫ","ЧАСЫ ОСТАВЛЕНЫ НА СТОЛЕ. НАЧАЛЬНИК НЕ УЕХАЛ В ПЕРВОМ ВАГОНЕ."},
{116,95,"ПРОХОД","СЛЕДЫ УХОДЯТ В СЛУЖЕБНЫЙ ТОННЕЛЬ, А НЕ НА ПОВЕРХНОСТЬ."},
}},
{"ПЛАТФОРМА","19:18","ФИГУРА B",{
{45,135,"СУМКА","БРЕЗЕНТОВАЯ СУМКА, КОРОТКИЕ ВОЛОСЫ. КУРЬЕРСКАЯ ЭКИПИРОВКА."},
{85,93,"КАРТА","ЗАПИСЬ НА КАРТЕ: КУРЬЕР ВЕДЁТ ПЕРВУЮ ГРУППУ К ПОЕЗДУ."},
{12,75,"ВАГОН","СТАРЫЙ ВАГОН ГОТОВЯТ ДЛЯ ЭВАКУАЦИИ. ВЫЕЗД ЕЩЁ НЕ НАЧАЛСЯ."},
}},
{"МАСТЕРСКАЯ","19:09","ФИГУРА C",{
{70,49,"ОЧКИ","СЕДЫЕ ВОЛОСЫ, ОЧКИ НА ЛБУ. МЕХАНИК РАБОТАЕТ У НАСОСА."},
{53,104,"ПЕРЧАТКИ","ГРЯЗНЫЕ ПЕРЧАТКИ. В ПРОТОКОЛЕ МЕХАНИК СНАЧАЛА НЕ РАНЕН."},
{17,66,"НАСОС","19:09. ВОДА СТАЛА НЕПРИГОДНОЙ. ЭТО ПЕРВОЕ СОБЫТИЕ."},
}},
{"ЛАЗАРЕТ","19:31","ФИГУРА D",{
{36,124,"ПОВЯЗКА","ТЁМНЫЕ ВОЛОСЫ И КРЕСТ НА ПОВЯЗКЕ. МЕДИК ОКАЗЫВАЕТ ПОМОЩЬ."},
{107,131,"ПАЦИЕНТ","РАДИСТ В ПОЛОСАТОМ ШАРФЕ БЕЗ СОЗНАНИЯ, НО ДЫШИТ."},
{23,207,"СУМКА","МЕДИК РЕШИЛА ВЫНЕСТИ ПАЦИЕНТОВ ИЗ СТАНЦИИ."},
}},
{"РАДИОРУБКА","19:25","ФИГУРА E",{
{59,140,"ШАРФ","МОЛОДОЙ РАДИСТ: НАУШНИКИ И ПОЛОСАТЫЙ ШАРФ."},
{121,111,"РАДИО","19:25. РАДИСТ ВДРУГ ПОТЕРЯЛ СОЗНАНИЕ."},
{94,199,"ЛОГ","ЗАПИСЬ 20:15 ПОЯВИЛАСЬ ПОЗЖЕ, УЖЕ ПОСЛЕ ОБРЫВА СВЯЗИ."},
}},
{"ЗАТВОР","19:42","ФИГУРА F",{
{48,100,"ЖЕТОН","КРУГЛЫЙ ЖЕТОН, КОЖАНАЯ ФУРАЖКА. СТРАЖ У ЗАТВОРА."},
{116,109,"СТВОРКА","ЗАТВОР ЗАКРЫЛСЯ ПОСЛЕ ПРОХОДА ГРУППЫ. СТРАЖ ОТРЕЗАН."},
{27,214,"ФОНАРЬ","ФОНАРЬ СТРАЖА ЕЩЁ ГОРИТ. ПО ТУ СТОРОНУ ЕСТЬ БЕЗОПАСНАЯ НИША."},
}},
{"АРХИВ 47","19:36","КОНТЕКСТ",{
{45,163,"КОНВЕРТ","ПЛАН СЛУЖЕБНОЙ ВЕТКИ В УБЕЖИЩЕ САД. ЕГО НЕТ В СХЕМЕ МЕТРО."},
{111,153,"РЕЕСТР","ВОСЕМЬ ИМЁН. НО ПОСЛЕДНЯЯ ЗАПИСЬ ПОДПИСАНА КОДОМ 09."},
{103,178,"КЛЮЧИ","АРХИВАРИУС В КЛЕТЧАТОМ ШАРФЕ ЗАКРЫЛА РЕЕСТР ДЛЯ ПОСТОРОННИХ."},
}},
{"СЛУЖЕБНАЯ ВЕТКА","19:42","КОНТЕКСТ",{
{71,184,"СЛЕДЫ","19:42. ГРУППА УШЛА ЧЕРЕЗ СЛУЖЕБНУЮ ВЕТКУ К САДУ."},
{115,115,"ЗАТВОР","ПРОХОД ПЕРЕКРЫТ. СТРАЖ ОСТАЛСЯ В БЕЗОПАСНОЙ НИШЕ."},
{36,199,"РЕЛЬСЫ","ПРОХОД ПОСЛЕ ПРОБЫ ВОДЫ, ДО ОТПРАВЛЕНИЯ ПОЕЗДА."},
}},
{"НОВЫЙ АРХИВ","20:03","ФИГУРА G",{
{69,93,"ШАРФ","КЛЕТЧАТЫЙ ШАРФ И СВЯЗКА КЛЮЧЕЙ. АРХИВАРИУС."},
{91,138,"РЕЕСТР","АРХИВАРИУС ЗАМЕНИЛА СПИСОК ЖИВЫХ ЗАПИСЬЮ О ПОГИБШИХ."},
{20,75,"ПАПКИ","РЕЕСТР САДА ПОДТВЕРЖДАЕТ, ЧТО ЛЮДИ 47 ВЫЖИЛИ."},
}},
{"ДИСПЕТЧЕРСКАЯ","20:10","КОНТЕКСТ",{
{75,145,"ЖЕТОН 09","ПАВЕЛ КРЫЛОВ, ДИСПЕТЧЕР 09. ЕГО ИМЕНИ НЕТ В РЕЕСТРЕ 47."},
{22,191,"ТЕЛЕФОН","ДИСПЕТЧЕРУ ПОРУЧЕНО НЕ РАСКРЫВАТЬ МЕСТО НОВОГО УБЕЖИЩА."},
{87,21,"ЧАСЫ","20:10. ПОЕЗД УШЁЛ. НОВЫЙ РЕЕСТР УЖЕ СОСТАВЛЕН."},
}},
{"РУБКА ПОСЛЕ","20:16","КОНТЕКСТ",{
{121,143,"МИКРОФОН","ПОСЛЕДНИЙ СИГНАЛ ПРИШЁЛ ИЗ САДА, НЕ ИЗ СТАНЦИИ 47."},
{88,177,"ЖУРНАЛ","ПОДПИСЬ 09. ТЕКСТ: ВСЕ ПОГИБЛИ. НО РЕЕСТР САДА ГОВОРИТ ИНОЕ."},
{119,95,"ПУСТАЯ РУБКА","ДИСПЕТЧЕР УШЁЛ ПОСЛЕ СИГНАЛА. ОБОРУДОВАНИЕ ИСПРАВНО."},
}},
{"ОПЫТНЫЙ САД","19:47","ФИГУРА H",{
{48,102,"ОЧКИ","КОСА, КРУГЛЫЕ ОЧКИ, БЛОКНОТ С КАТАЛОГОМ."},
{45,209,"СЕМЕНА","БОТАНИК СПАСЛА КОЛЛЕКЦИЮ СЕМЯН И ПРИНЕСЛА ЕЁ В САД."},
{115,122,"РАССАДА","В САДУ ТЕПЛО И ЧИСТАЯ ВОДА. ЭТО НОВОЕ УБЕЖИЩЕ."},
}},
{"МОКРЫЙ ТОННЕЛЬ","19:48","КОНТЕКСТ",{
{34,76,"ОЧКИ","СЕДЫЕ ВОЛОСЫ, ОЧКИ НА ЛБУ. ТОТ ЖЕ МЕХАНИК."},
{77,147,"ТРАВМА","МЕХАНИК ПОВРЕДИЛ НОГУ ПРИ ПАДЕНИИ. ЕГО УСПЕЛИ ВЫНЕСТИ."},
{108,86,"МЕДИК","МЕДИК ПРИШЛА ЗА РАНЕНЫМ, ПОКА ПОЕЗД ЖДАЛ."},
}},
{"ПОСЛЕДНИЙ ПОЕЗД","19:55","КОНТЕКСТ",{
{22,129,"ГРУППА","ВЕДОМОСТЬ: КУРЬЕР ПРИВЕЛА ГРУППУ И ПРОВЕРИЛА ВАГОНЫ."},
{79,141,"ПАЦИЕНТЫ","МЕДИК ВЫВЕЗЛА РАДИСТА И РАНЕНОГО МЕХАНИКА."},
{109,60,"ВАГОН","19:55. ПОЕЗД УШЁЛ В САД. ДО ПОСЛЕДНЕГО СИГНАЛА ЕЩЁ 20 МИНУТ."},
}},
{"ПОСЛЕДНИЙ СИГНАЛ","20:15","ФИГУРА I",{
{36,153,"ЖЕТОН 09","БЕЛАЯ ПОВЯЗКА И ЖЕТОН 09. ТОТ ЖЕ ДИСПЕТЧЕР ИЗ САДА."},
{68,128,"МИКРОФОН","20:15. ОТЧЁТ О ГИБЕЛИ ЛОЖНЫЙ. ОН СКРЫВАЕТ НОВОЕ УБЕЖИЩЕ."},
{36,45,"ЧАСЫ","ПРОБА ВОДЫ, ПЕРЕХОД, ПОЕЗД И ЛОЖНЫЙ СИГНАЛ. ВСЕ В ЖИВЫХ."},
}},
};
static const Crew crewDE[9]={
{"GALINA MOROSOWA","ÄRZTIN","DUNKLES HAAR, KREUZARMBINDE UND MEDIZINTASCHE."},
{"ROMAN SORIN","WÄCHTER","LEDERMÜTZE UND RUNDE MARKE. DIENST AM TOR."},
{"ALINA PETROWA","KURIERIN","KURZES HAAR, SEGELTUCHTASCHE UND GEROLLTER PLAN."},
{"OLGA GROMOWA","BOTANIKERIN","ZOPF, RUNDE BRILLE UND HEFT MIT SAATGUTLISTE."},
{"FJODOR SOKOLOW","STATIONSLEITER","BART, TASCHENUHR. FÜHRT DAS BUCH DER STATION 47."},
{"MICHAIL ANTONOW","MECHANIKER","GRAUES HAAR, BRILLE AUF DER STIRN, ÖLIGE HANDSCHUHE."},
{"NIKOLAI BELOW","FUNKER","JUNG, KOPFHÖRER UND GESTREIFTER STRICKSCHAL."},
{"IRINA LEBEDEWA","ARCHIVARIN","KAROSCHAL UND SCHLÜSSEL. FÜHRT DAS EINWOHNERREGISTER."},
{"PAWEL KRYLOW","LEITSTELLE 09","HELLE ARMBINDE, MARKE 09. NICHT IM REGISTER 47."},
};
static const char* fatesDE[9]={"SAATGUT GERETTET","PATIENTEN GERETTET","LETZTER FUNK","FÜHRTE GRUPPE","VERLETZT","BEWUSSTLOS","BLIEB BIS ZULETZT","ISOLIERT","REGISTER ERSETZT"};
static const char* eventsDE[4]={"ZUGABFAHRT","WASSERPROBE","FALSCHER FUNK","WEG ZUM GARTEN"};
static const Scene storyDE[16]={
{"BÜRO 47","19:02","PERSON A",{
{72,153,"TASCHENUHR","TASCHENUHR. DER BÄRTIGE MANN HÄLT DAS STATIONSBUCH."},
{75,189,"STATIONSBUCH","BEFEHL: DER LEITER BLEIBT, BIS ALLE FORT SIND."},
{38,55,"WAND","STATION 47. 19:02. DIE NACHTSCHICHT LÄUFT."},
}},
{"BÜRO DANACH","20:16","KONTEXT",{
{79,189,"TISCH","IM BUCH: DIE LETZTE PERSON VERLIESS DEN BAHNSTEIG. BÜRO LEER."},
{82,182,"UHR","DIE UHR LIEGT HIER. DER LEITER FUHR NICHT IM ERSTEN WAGEN."},
{116,95,"GANG","SPUREN FÜHREN IN DEN DIENSTTUNNEL, NICHT NACH OBEN."},
}},
{"BAHNSTEIG","19:18","PERSON B",{
{45,135,"TASCHE","SEGELTUCHTASCHE, KURZES HAAR. DIE AUSRÜSTUNG EINER KURIERIN."},
{85,93,"PLAN","NOTIZ: DIE KURIERIN FÜHRT DIE ERSTE GRUPPE ZUM ZUG."},
{12,75,"WAGEN","DER ALTE WAGEN WIRD ZUR EVAKUIERUNG VORBEREITET."},
}},
{"WERKSTATT","19:09","PERSON C",{
{70,49,"BRILLE","GRAUES HAAR, BRILLE AUF DER STIRN. DER MECHANIKER AM PUMPWERK."},
{53,104,"HANDSCHUHE","ÖLIGE HANDSCHUHE. DER MECHANIKER IST ZUNÄCHST UNVERLETZT."},
{17,66,"PUMPE","19:09. DAS WASSER IST UNBRAUCHBAR. DAS ERSTE EREIGNIS."},
}},
{"LAZARETT","19:31","PERSON D",{
{36,124,"ARMBINDE","DUNKLES HAAR UND KREUZARMBINDE. DIE ÄRZTIN HILFT."},
{107,131,"PATIENT","DER FUNKER MIT STREIFENSCHAL IST BEWUSSTLOS, ATMET ABER."},
{23,207,"TASCHE","DIE ÄRZTIN WILL DIE PATIENTEN AUS DER STATION RETTEN."},
}},
{"FUNKRAUM","19:25","PERSON E",{
{59,140,"SCHAL","JUNGER FUNKER MIT KOPFHÖRERN UND STREIFENSCHAL."},
{121,111,"FUNKGERÄT","19:25. DER FUNKER WURDE PLÖTZLICH BEWUSSTLOS."},
{94,199,"FUNKBUCH","DER EINTRAG 20:15 ERSCHIEN SPÄTER, NACH DEM FUNKAUSFALL."},
}},
{"SCHUTZTOR","19:42","PERSON F",{
{48,100,"MARKE","RUNDE MARKE, LEDERMÜTZE. WÄCHTER AM SCHUTZTOR."},
{116,109,"TOR","DAS TOR SCHLOSS NACH DEM DURCHGANG. DER WÄCHTER IST ISOLIERT."},
{27,214,"LAMPE","SEINE LAMPE BRENNT NOCH. HINTER DEM TOR IST EINE SICHERE NISCHE."},
}},
{"ARCHIV 47","19:36","KONTEXT",{
{45,163,"UMSCHLAG","PLAN EINER DIENSTSTRECKE ZUM GARTEN. NICHT IM METROPLAN."},
{111,153,"REGISTER","ACHT NAMEN. DER LETZTE EINTRAG TRÄGT DEN CODE 09."},
{103,178,"SCHLÜSSEL","DIE ARCHIVARIN MIT KAROSCHAL HIELT DAS REGISTER UNTER VERSCHLUSS."},
}},
{"DIENSTSTRECKE","19:42","KONTEXT",{
{71,184,"SPUREN","19:42. DIE GRUPPE GING ÜBER DIE DIENSTSTRECKE ZUM GARTEN."},
{115,115,"TOR","DER DURCHGANG IST ZU. DER WÄCHTER BLIEB IN DER SICHEREN NISCHE."},
{36,199,"GLEISE","DER DURCHGANG LAG NACH DER WASSERPROBE, VOR DER ZUGABFAHRT."},
}},
{"NEUES ARCHIV","20:03","PERSON G",{
{69,93,"SCHAL","KAROSCHAL UND SCHLÜSSELBUND. DIE ARCHIVARIN."},
{91,138,"REGISTER","DIE ARCHIVARIN ERSETZTE DIE LISTE DER LEBENDEN DURCH EINE TOTENLISTE."},
{20,75,"AKTEN","DAS GARTENREGISTER BESTÄTIGT: DIE MENSCHEN VON 47 ÜBERLEBTEN."},
}},
{"LEITSTELLE","20:10","KONTEXT",{
{75,145,"MARKE 09","PAWEL KRYLOW, LEITSTELLE 09. NICHT IM REGISTER VON 47."},
{22,191,"TELEFON","DER LEITER SOLL DEN ORT DER NEUEN ZUFLUCHT NICHT VERRATEN."},
{87,21,"UHR","20:10. DER ZUG IST WEG. DAS NEUE REGISTER IST FERTIG."},
}},
{"LEITSTELLE DANACH","20:16","KONTEXT",{
{121,143,"MIKROFON","DER LETZTE FUNK KAM AUS DEM GARTEN, NICHT AUS STATION 47."},
{88,177,"BUCH","SIGNATUR 09: ALLE TOT. DAS GARTENREGISTER SAGT ETWAS ANDERES."},
{119,95,"LEERER RAUM","DER LEITER GING NACH DEM FUNK. DIE ANLAGE IST INTAKT."},
}},
{"VERSUCHSGARTEN","19:47","PERSON H",{
{48,102,"BRILLE","ZOPF, RUNDE BRILLE UND HEFT MIT BESTANDSLISTE."},
{45,209,"SAATGUT","DIE BOTANIKERIN RETTETE DIE SAATGUTSAMMLUNG IN DEN GARTEN."},
{115,122,"PFLANZEN","IM GARTEN GIBT ES WÄRME UND SAUBERES WASSER. DIE NEUE ZUFLUCHT."},
}},
{"NASSER TUNNEL","19:48","KONTEXT",{
{34,76,"BRILLE","GRAUES HAAR, BRILLE AUF DER STIRN. DERSELBE MECHANIKER."},
{77,147,"VERLETZUNG","DER MECHANIKER VERLETZTE SEIN BEIN. ER WURDE GERETTET."},
{108,86,"ÄRZTIN","DIE ÄRZTIN HOLTE DEN VERLETZTEN, WÄHREND DER ZUG WARTETE."},
}},
{"LETZTER ZUG","19:55","KONTEXT",{
{22,129,"GRUPPE","LISTE: DIE KURIERIN FÜHRTE DIE GRUPPE UND PRÜFTE DIE WAGEN."},
{79,141,"PATIENTEN","DIE ÄRZTIN EVAKUIERTE FUNKER UND VERLETZTEN MECHANIKER."},
{109,60,"WAGEN","19:55. DER ZUG FUHR ZUM GARTEN. NOCH 20 MINUTEN BIS ZUM FUNK."},
}},
{"LETZTER FUNK","20:15","PERSON I",{
{36,153,"MARKE 09","HELLE ARMBINDE, MARKE 09. DERSELBE LEITER AUS DEM GARTEN."},
{68,128,"MIKROFON","20:15. DER TODESBERICHT IST FALSCH. ER SCHÜTZT DIE ZUFLUCHT."},
{36,45,"UHR","WASSERPROBE, DURCHGANG, ZUG UND FALSCHER FUNK. ALLE LEBEN."},
}},
};
static const uint8_t chronology[16]={0,3,2,5,4,7,6,8,12,13,14,9,10,15,1,11};
static const uint8_t caseScenes[9]={0,2,3,4,5,6,9,12,15};
