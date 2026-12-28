#pragma once
#include <stdint.h>
struct Crew {const char* name;const char* role;const char* bio;};
struct Clue {uint8_t x,y;const char* label;const char* note;};
struct Scene {const char* title;const char* time;const char* tag;Clue c[3];};
static const Crew crewRU[9]={
{"ИДА КЕЛЛЕР","ШТУРМАН","КОРОТКАЯ СТРИЖКА, ЧАСЫ И ЦИРКУЛЬ. ОТВЕЧАЕТ ЗА КАРТЫ."},
{"БРУНО ХАРТ","ИНЖЕНЕР","МАСЛЯНЫЕ ПЕРЧАТКИ; НА КУРТКЕ ДВА СКРЕЩЁННЫХ КЛЮЧА."},
{"ЛИНА МОРО","МЕДИК","БЕЛЫЙ ХАЛАТ И ПОВЯЗКА С КРЕСТОМ. РУКОВОДИТ ПОМОЩЬЮ."},
{"АЛЕКС РЕЙН","КАПИТАН","ЯКОРЬ НА ВОРОТНИКЕ, КОЖАНЫЙ ЖУРНАЛ. КОМАНДУЕТ NEREUS-9."},
{"ЭВА САТО","УЧЁНЫЙ","БЛОКНОТ НА СПИРАЛИ. ХРАНИТ ИСХОДНЫЕ ДАННЫЕ И ОБРАЗЦЫ."},
{"НОЙ БЕРГ","РАДИСТ","НАУШНИКИ, ТРЕУГОЛЬНАЯ НАШИВКА. ВЕДЁТ РАДИОЖУРНАЛ."},
{"ВЕРА КОЛЬ","ИНСПЕКТОР","КЛЕТЧАТЫЙ ШАРФ, СВЯЗКА КЛЮЧЕЙ. ХРАНИТ СПИСКИ ЭКИПАЖА."},
{"КАЙ ФОГЕЛЬ","ВОДОЛАЗ","ТЯЖЁЛЫЙ КОСТЮМ, КРУГЛАЯ НАШИВКА. ДЕЖУРИТ У ШЛЮЗА."},
{"ЭЛИАС НОРД","ОПЕРАТОР E09","АРХИВ LANTERN: СВЕТЛАЯ ПОВЯЗКА, ЖЕТОН E09. НЕ В СПИСКЕ ЛОДКИ."},
};
static const char* fatesRU[9]={"БЕЗ СОЗНАНИЯ","РАНЕН","ОСТАЛСЯ","ПОСЛЕДНИЙ СИГНАЛ","СПАСМОДУЛЬ","ЗАДЕРЖАНА","ВЫНЕСЛА АРХИВ","ИЗОЛИРОВАН","ВЕЛА ЭВАКУАЦИЮ"};
static const char* eventsRU[4]={"ПОСЛЕДНИЙ СИГНАЛ","ПЕРЕХОД","СБОЙ ОБОРУДОВАНИЯ","УХОД МОДУЛЯ"};
static const Scene storyRU[16]={
{"ЦЕНТРАЛЬНЫЙ ПОСТ","02:31","ФИГУРА A",{
{95,134,"ЯКОРЬ","НА ВОРОТНИКЕ ЯКОРЬ. ЧЕЛОВЕК ДЕРЖИТ КОЖАНЫЙ ЖУРНАЛ."},
{45,163,"ЖУРНАЛ","ЗАПИСЬ: КОМАНДИР ОСТАНЕТСЯ НА МЕСТЕ ДО ПОСЛЕДНЕГО ОТПРАВЛЕНИЯ."},
{114,48,"ЧАСЫ","02:31. ВСЕ ВОСЕМЬ ЧЛЕНОВ ЭКИПАЖА НА БОРТУ."},
}},
{"ПОСТ ПОСЛЕ","03:17","КОНТЕКСТ",{
{46,182,"ЖУРНАЛ","ПОСЛЕДНЯЯ ЗАПИСЬ: КАПИТАН ОСТАЛСЯ В ДРУГОМ ОТСЕКЕ. ЛОДКА ПУСТА."},
{112,52,"ЧАСЫ","АРХИВ ПИТАНИЯ ОСТАНОВИЛСЯ НА 03:17. ВСЕ ЧАСЫ ЗАМЕРЛИ."},
{113,143,"ПРОХОД","СЛЕДЫ ВЕДУТ К ШЛЮЗУ. НИКТО НЕ ОСТАЛСЯ В ЦЕНТРАЛЬНОМ ПОСТУ."},
}},
{"НАВИГАЦИЯ","02:42","ФИГУРА B",{
{108,170,"ЧАСЫ","НАРУЧНЫЕ ЧАСЫ, КОРОТКАЯ СТРИЖКА. НА СТОЛЕ КАРТЫ."},
{34,176,"ЦИРКУЛЬ","ЛИЧНАЯ МЕТКА ШТУРМАНА. В ЖУРНАЛЕ УКАЗАН ПЕРВЫЙ СПАСМОДУЛЬ."},
{81,96,"КАРТА","02:42. МАРШРУТ ВНЕ ОФИЦИАЛЬНОГО ПЛАНА. КООРДИНАТЫ СКРЫТЫ."},
}},
{"МАШИННЫЙ ОТСЕК","02:36","ФИГУРА C",{
{111,120,"НАШИВКА","ДВА СКРЕЩЁННЫХ ГАЕЧНЫХ КЛЮЧА. МАСЛЯНЫЕ ПЕРЧАТКИ."},
{39,103,"ОБОРУДОВАНИЕ","02:36. СБОЙ ОБОРУДОВАНИЯ ЗАПУСТИЛ АВАРИЮ. ЭТО ПЕРВОЕ СОБЫТИЕ."},
{25,40,"ПРОТОКОЛ","ИНЖЕНЕР ВЫШЕЛ ИЗ ОТСЕКА ЖИВЫМ. ПОВРЕЖДЕНИЕ ПРОИЗОШЛО ПОЗЖЕ."},
}},
{"ЛАЗАРЕТ","02:51","ФИГУРА D",{
{120,138,"КРЕСТ","ХАЛАТ С КРЕСТОМ. МЕДИК ГОТОВИТ ЭВАКУАЦИЮ ПАЦИЕНТОВ."},
{21,132,"ПАЦИЕНТ","ПОД КУРТКОЙ ПАЦИЕНТА ТРЕУГОЛЬНАЯ НАШИВКА. ОН БЕЗ СОЗНАНИЯ."},
{104,215,"СУМКА","МЕДИК ВОЗЬМЁТ ПАЦИЕНТА С СОБОЙ И ПРОВЕДЁТ СПАСАТЕЛЬНУЮ ОПЕРАЦИЮ."},
}},
{"РАДИОРУБКА","02:46","ФИГУРА E",{
{38,140,"ЗНАК","НА КУРТКЕ ТРЕУГОЛЬНИК. НАУШНИКИ И РАДИОЖУРНАЛ."},
{111,153,"МИКРОФОН","СИГНАЛ ОБОРВАЛСЯ В 02:46. РАДИСТ ПОТЕРЯЛ СОЗНАНИЕ."},
{89,217,"ЖУРНАЛ","ПОСЛЕДНЯЯ РАДИОГРАММА 03:17 НЕ ИЗ ЭТОЙ РУБКИ."},
}},
{"ШЛЮЗ","03:04","ФИГУРА F",{
{22,118,"ЭМБЛЕМА","КРУГЛАЯ НАШИВКА НА ВОДОЛАЗНОМ КОСТЮМЕ."},
{42,175,"ШЛЕМ","ВОДОЛАЗ ОСТАЛСЯ У ДВЕРИ, ПРОПУСКАЯ ОСТАЛЬНЫХ."},
{120,118,"ДВЕРЬ","ЗАКРЫВАЮЩАЯСЯ ДВЕРЬ ОТРЕЗАЛА ВОДОЛАЗА. ОН ИЗОЛИРОВАН, НО ЖИВ."},
}},
{"КАЮТА","02:48","КОНТЕКСТ",{
{93,188,"КОНВЕРТ","СЕКРЕТНАЯ ПЕЧАТЬ: LANTERN. ПЛАН НЕИЗВЕСТНОГО СТЫКОВОЧНОГО ТОННЕЛЯ."},
{47,163,"СПИСОК","ВОСЕМЬ ИМЁН. НО В ФАЙЛЕ СВЯЗИ ЕСТЬ ДЕВЯТЫЙ КОД: E09."},
{80,130,"ШАРФ","КЛЕТЧАТЫЙ ШАРФ. ИНСПЕКТОР ВЫЧЕРКНУЛ СТАНЦИЮ ИЗ ОФИЦИАЛЬНОГО ПЛАНА."},
}},
{"ТОННЕЛЬ","03:04","КОНТЕКСТ",{
{98,143,"СЛЕДЫ","03:04. ЭКИПАЖ ПЕРЕШЁЛ С ЛОДКИ НА СКРЫТУЮ СТАНЦИЮ LANTERN."},
{79,131,"ШЛЮЗ","ОДИН ВОДОЛАЗ ОТРЕЗАН ДВЕРЬЮ. ОСТАЛЬНЫЕ ПРОШЛИ ДАЛЬШЕ."},
{80,201,"ПЕРЕХОД","ПЕРЕХОД БЫЛ ПОСЛЕ СБОЯ И ДО УХОДА СПАСАТЕЛЬНОГО МОДУЛЯ."},
}},
{"ОБСЕРВАТОРИЯ","03:06","ФИГУРА G",{
{33,107,"ШАРФ","КЛЕТЧАТЫЙ ШАРФ И СВЯЗКА КЛЮЧЕЙ. ЗНАК ИНСПЕКТОРА."},
{33,185,"КЛЮЧИ","ИНСПЕКТОРА ЗАДЕРЖАЛИ ЗА ПОДДЕЛКУ СПИСКОВ. ОНА НЕ УШЛА С МОДУЛЕМ."},
{97,78,"ОКНО","LANTERN СУЩЕСТВУЕТ. СТАНЦИЮ СКРЫЛИ ИЗ ОФИЦИАЛЬНОЙ ИСТОРИИ."},
}},
{"ОПЕРАТОРСКАЯ","03:11","КОНТЕКСТ",{
{76,117,"ЖЕТОН E09","БАЗА: ЭЛИАС НОРД, ОПЕРАТОР E09. ЕГО НЕТ В СПИСКЕ ЛОДКИ."},
{54,83,"ТЕЛЕФОН","ОПЕРАТОР СОБИРАЕТСЯ ПЕРЕДАТЬ СИГНАЛ С БАЗЫ, НЕ С ЛОДКИ."},
{108,58,"ЧАСЫ","03:11. ПЕРВЫЙ МОДУЛЬ УЖЕ ОТОШЁЛ. КАПИТАН ОСТАЛСЯ НА БАЗЕ."},
}},
{"ПОСЛЕ СИГНАЛА","03:18","КОНТЕКСТ",{
{92,200,"МИКРОФОН","ЭХО СТАНЦИИ ПОДТВЕРЖДАЕТ: ПОСЛЕДНИЙ СИГНАЛ УШЁЛ ИЗ LANTERN."},
{98,160,"СТОЛ","ОПЕРАТОР УШЁЛ ИЗ РУБКИ ПОСЛЕ ПЕРЕДАЧИ. ЖУРНАЛ ОСТАВЛЕН."},
{90,50,"ЧАСЫ","03:18. NEREUS-9 УШЛА ПУСТОЙ ПО АВАРИЙНОЙ ПРОГРАММЕ."},
}},
{"ЛАБОРАТОРИЯ","03:08","ФИГУРА H",{
{106,190,"БЛОКНОТ","СПИРАЛЬНЫЙ БЛОКНОТ С ИСХОДНЫМИ ДАННЫМИ. ПОЛЕВОЙ УЧЁНЫЙ."},
{42,179,"ОБРАЗЦЫ","ОБРАЗЦЫ МИНЕРАЛОВ. УЧЁНАЯ ВЫНЕСЛА НАСТОЯЩИЙ АРХИВ СТАНЦИИ."},
{90,94,"ЗАПИСЬ","АРХИВ ДОКАЗЫВАЕТ, ЧТО LANTERN СКРЫВАЛИ. ЭВА ВЗЯЛА ЕГО В МОДУЛЬ."},
}},
{"ЗАТОПЛЕННЫЙ ОТСЕК","03:09","КОНТЕКСТ",{
{115,147,"ЗНАК","ДВА СКРЕЩЁННЫХ КЛЮЧА НА КУРТКЕ. ТОТ ЖЕ ИНЖЕНЕР, ЧТО НА ЛОДКЕ."},
{27,130,"ПАДЕНИЕ","ОБОРУДОВАНИЕ ОПРОКИНУЛОСЬ. ИНЖЕНЕР РАНЕН, НО ЖИВ."},
{94,69,"ПОТОК","МЕДИК УВЁЛ РАНЕНОГО К СПАСАТЕЛЬНОМУ МОДУЛЮ."},
}},
{"СПАСМОДУЛЬ","03:10","КОНТЕКСТ",{
{27,155,"МЕДИК","МЕДИК ВЕДЁТ ЭВАКУАЦИЮ. ОНА ПОМОГЛА РАНЕНОМУ И УЧЁНОЙ."},
{76,146,"ПАССАЖИРЫ","МОДУЛЬ ОТОШЁЛ В 03:10. ШТУРМАН УЖЕ ВНУТРИ; ИНЖЕНЕР РАНЕН."},
{104,87,"АРХИВ","ЭВА ВЫНЕСЛА АРХИВ. МОДУЛЬ УШЁЛ ДО ПОСЛЕДНЕГО РАДИОСИГНАЛА."},
}},
{"ПОСЛЕДНИЙ СИГНАЛ","03:17","ФИГУРА I",{
{54,140,"ЖЕТОН","СВЕТЛАЯ ПОВЯЗКА И E09. ТОТ ЖЕ ОПЕРАТОР, ЧТО В РУБКЕ LANTERN."},
{105,175,"МИКРОФОН","03:17. E09 ПЕРЕДАЛ ПОСЛЕДНИЙ СИГНАЛ ИЗ БАЗЫ. ОН НЕ ЧЛЕН ЭКИПАЖА."},
{18,28,"ЧАСЫ","АВАРИЙНЫЙ АРХИВ: СБОЙ, ПЕРЕХОД, УХОД МОДУЛЯ, СИГНАЛ. ЛОДКА ПУСТА."},
}},
};
static const Crew crewDE[9]={
{"IDA KELLER","NAVIGATION","KURZES HAAR, ARMBANDUHR, ZIRKEL. ZUSTÄNDIG FÜR KARTEN."},
{"BRUNO HART","INGENIEUR","ÖLIGE HANDSCHUHE. ZWEI GEKREUZTE SCHLÜSSEL AUF DER JACKE."},
{"LINA MOREAU","ÄRZTIN","WEISSER KITTEL, KREUZARMBINDE. LEITET DIE ERSTE HILFE."},
{"ALEX RHEIN","KAPITÄN","ANKER AM KRAGEN, LEDERLOGBUCH. LEITET DIE NEREUS-9."},
{"EVA SATO","FORSCHERIN","SPIRALBLOCK. VERWAHRT ORIGINALDATEN UND PROBEN."},
{"NOAH BERG","FUNKER","KOPFHÖRER, DREIECKSAUFNÄHER. FÜHRT DAS FUNKBUCH."},
{"VERA KOHL","INSPEKTORIN","KAROSCHAL UND SCHLÜSSELBUND. VERWALTET CREWLISTEN."},
{"KAI VOGEL","TAUCHER","TAUCHANZUG, RUNDER AUFNÄHER. DIENST AN DER SCHLEUSE."},
{"ELIAS NORD","OPERATOR E09","LANTERN-AKTE: HELLE ARMBINDE, MARKE E09. NICHT IN DER CREWLISTE."},
};
static const char* fatesDE[9]={"BEWUSSTLOS","VERLETZT","ZURÜCKGEBLIEBEN","LETZTER FUNK","RETTUNGSMODUL","FESTGEHALTEN","ARCHIV GERETTET","ISOLIERT","EVAKUIERTE"};
static const char* eventsDE[4]={"LETZTER FUNK","TRANSFER","ANLAGENAUSFALL","MODULSTART"};
static const Scene storyDE[16]={
{"ZENTRALE","02:31","PERSON A",{
{95,134,"ANKER","ANKER AM KRAGEN. DIE PERSON HÄLT DAS LEDERLOGBUCH."},
{45,163,"LOGBUCH","EINTRAG: DER KAPITÄN BLEIBT BIS ZUR LETZTEN ABFAHRT ZURÜCK."},
{114,48,"UHR","02:31. ALLE ACHT CREWMITGLIEDER SIND AN BORD."},
}},
{"ZENTRALE DANACH","03:17","KONTEXT",{
{46,182,"LOGBUCH","LETZTER EINTRAG: KAPITÄN BLIEB ANDERSWO ZURÜCK. DAS BOOT IST LEER."},
{112,52,"UHR","STROMARCHIV STOPPTE UM 03:17. ALLE UHREN STEHEN."},
{113,143,"GANG","SPUREN FÜHREN ZUR SCHLEUSE. NIEMAND BLIEB IN DER ZENTRALE."},
}},
{"NAVIGATION","02:42","PERSON B",{
{108,170,"ARMBANDUHR","ARMBANDUHR, KURZES HAAR. KARTEN AUF DEM TISCH."},
{34,176,"ZIRKEL","MARKIERUNG DER NAVIGATORIN. IM LOGBUCH STEHT MODUL EINS."},
{81,96,"KARTE","02:42. ROUTE AUSSERHALB DES PLANS. KOORDINATEN VERBORGEN."},
}},
{"MASCHINENRAUM","02:36","PERSON C",{
{111,120,"AUFNÄHER","ZWEI GEKREUZTE SCHRAUBENSCHLÜSSEL. ÖLIGE HANDSCHUHE."},
{39,103,"ANLAGE","02:36. ANLAGENAUSFALL LÖSTE DIE KRISE AUS. DAS ERSTE EREIGNIS."},
{25,40,"PROTOKOLL","INGENIEUR VERLIESS DEN RAUM LEBEND. VERLETZUNG KAM SPÄTER."},
}},
{"LAZARETT","02:51","PERSON D",{
{120,138,"KREUZ","KITTEL MIT KREUZ. DIE ÄRZTIN BEREITET DIE EVAKUIERUNG VOR."},
{21,132,"PATIENT","PATIENT MIT DREIECKSAUFNÄHER. ER IST BEWUSSTLOS."},
{104,215,"MEDIZINTASCHE","DIE ÄRZTIN NIMMT DEN PATIENTEN MIT UND LEITET DIE RETTUNG."},
}},
{"FUNKRAUM","02:46","PERSON E",{
{38,140,"ABZEICHEN","DREIECK AUF DER JACKE. KOPFHÖRER UND FUNKBUCH."},
{111,153,"MIKROFON","FUNK BRACH UM 02:46 AB. DER FUNKER WURDE BEWUSSTLOS."},
{89,217,"FUNKBUCH","DIE LETZTE MELDUNG UM 03:17 KAM NICHT AUS DIESEM RAUM."},
}},
{"SCHLEUSE","03:04","PERSON F",{
{22,118,"EMBLEM","RUNDER AUFNÄHER AUF DEM TAUCHANZUG."},
{42,175,"HELM","DER TAUCHER BLIEB AN DER TÜR UND LIESS DIE ANDEREN DURCH."},
{120,118,"TÜR","DIE TÜR TRENNTE DEN TAUCHER AB. ISOLIERT, ABER AM LEBEN."},
}},
{"KABINE","02:48","KONTEXT",{
{93,188,"UMSCHLAG","GEHEIMSIEGEL: LANTERN. PLAN EINES UNBEKANNTEN TRANSFERTUNNELS."},
{47,163,"CREWLISTE","ACHT NAMEN. ABER DAS FUNKARCHIV ENTHÄLT EINEN NEUNTEN CODE: E09."},
{80,130,"SCHAL","KAROSCHAL. DIE INSPEKTORIN STRICH DIE STATION AUS DEM PLAN."},
}},
{"TRANSFERTUNNEL","03:04","KONTEXT",{
{98,143,"SPUREN","03:04. DIE CREW WECHSELTE VOM BOOT ZUR GEHEIMSTATION LANTERN."},
{79,131,"SCHLEUSE","EIN TAUCHER IST DURCH DIE TÜR ISOLIERT. DIE ANDEREN GINGEN WEITER."},
{80,201,"TRANSFER","TRANSFER NACH DEM AUSFALL, VOR DEM START DES RETTUNGSMODULS."},
}},
{"OBSERVATORIUM","03:06","PERSON G",{
{33,107,"SCHAL","KAROSCHAL UND SCHLÜSSELBUND. MERKMALE DER INSPEKTORIN."},
{33,185,"SCHLÜSSEL","INSPEKTORIN WEGEN GEFÄLSCHTER LISTEN FESTGEHALTEN. NICHT IM MODUL."},
{97,78,"FENSTER","LANTERN EXISTIERT. DIE STATION WURDE AUS DER OFFIZIELLEN AKTE VERBORGEN."},
}},
{"LEITSTELLE","03:11","KONTEXT",{
{76,117,"MARKE E09","STATION: ELIAS NORD, OPERATOR E09. NICHT IN DER BOOTSCREW."},
{54,83,"TELEFON","DER OPERATOR WILL VON DER STATION AUS FUNKEN, NICHT VOM BOOT."},
{108,58,"UHR","03:11. DAS ERSTE MODUL IST WEG. KAPITÄN BLIEB AUF DER STATION."},
}},
{"LEITSTELLE DANACH","03:18","KONTEXT",{
{92,200,"MIKROFON","STATIONSECHO BESTÄTIGT: DER LETZTE FUNK KAM VON LANTERN."},
{98,160,"TISCH","OPERATOR VERLIESS NACH DER MELDUNG DEN RAUM. LOGBUCH BLIEB."},
{90,50,"UHR","03:18. NEREUS-9 VERLIESS DIE STATION LEER IM NOTPROGRAMM."},
}},
{"LABOR","03:08","PERSON H",{
{106,190,"NOTIZBLOCK","SPIRALBLOCK MIT ORIGINALDATEN. EINE FORSCHERIN."},
{42,179,"PROBEN","MINERALPROBEN. DIE FORSCHERIN RETTETE DAS ECHTE STATIONSARCHIV."},
{90,94,"EINTRAG","ARCHIV BEWEIST DIE VERTUSCHUNG VON LANTERN. EVA NAHM ES INS MODUL."},
}},
{"NASSER GANG","03:09","KONTEXT",{
{115,147,"ABZEICHEN","ZWEI GEKREUZTE SCHLÜSSEL. DERSELBE INGENIEUR WIE AUF DEM BOOT."},
{27,130,"STURZ","ANLAGE KIPPTE UM. INGENIEUR VERLETZT, ABER AM LEBEN."},
{94,69,"WASSER","DIE ÄRZTIN BRACHTE DEN VERLETZTEN ZUM RETTUNGSMODUL."},
}},
{"RETTUNGSMODUL","03:10","KONTEXT",{
{27,155,"ÄRZTIN","DIE ÄRZTIN LEITET DIE EVAKUIERUNG VON VERLETZTEM UND FORSCHERIN."},
{76,146,"PASSAGIERE","MODUL STARTETE UM 03:10. NAVIGATORIN AN BORD; INGENIEUR VERLETZT."},
{104,87,"ARCHIV","EVA RETTETE DAS ARCHIV. MODUL STARTETE VOR DEM LETZTEN FUNK."},
}},
{"LETZTER FUNK","03:17","PERSON I",{
{54,140,"MARKE","HELLE ARMBINDE UND E09. DERSELBE OPERATOR WIE IN LANTERN."},
{105,175,"MIKROFON","03:17. E09 SENDETE DEN LETZTEN FUNK VON DER STATION. KEIN CREWMITGLIED."},
{18,28,"UHR","NOTARCHIV: AUSFALL, TRANSFER, MODULSTART, FUNK. BOOT LEER."},
}},
};
static const uint8_t chronology[16]={0,3,2,5,7,4,6,8,9,12,13,14,10,1,15,11};
static const uint8_t caseScenes[9]={0,2,3,4,5,6,9,12,15};
