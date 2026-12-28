#pragma once
struct Crew {const char* name;const char* role;const char* bio;};
struct Clue {uint8_t x,y;const char* label;const char* note;};
struct Scene {const char* title;const char* time;const char* tag;Clue c[3];};
static const Crew crewRU[8]={
{"МАРА ВОЛК","ИНЖЕНЕР","ГОТОВИТ АВАРИЙНЫЕ ЩИТЫ. НОСИТ БОЛЬШОЙ ГАЕЧНЫЙ КЛЮЧ НА ПОЯСЕ."},
{"ИВО ШТЕЙН","МЕДИК","РАБОТАЕТ В ЛАЗАРЕТЕ. НА БЕЛОМ ХАЛАТЕ КРЕСТ."},
{"НИКА ОРЛОВ","РАДИСТ","ГАРНИТУРА С МИКРОФОНОМ. ДЕЖУРИТ У АНТЕННЫ."},
{"ЛЕОН ВОСС","ОХРАНА","ЖЕТОН-ЩИТ СО ЗВЕЗДОЙ. ОТВЕЧАЕТ ЗА АВАРИЙНЫЕ ДВЕРИ."},
{"АДА ЛИН","ГЛЯЦИОЛОГ","БЛОКНОТ СО ЗВЕЗДОЙ. БЕРЁТ ПРОБЫ В ЛЕДОВОЙ ШАХТЕ."},
{"ЭМИЛЬ КРАУС","МЕХАНИК","ДВЕ ПОЛОСЫ НА РУКАВЕ, ПОВЯЗКА НА ЗАПЯСТЬЕ."},
{"СЕРА МАЛИК","ПОВАР","ФАРТУК С КВАДРАТНОЙ НАШИВКОЙ. РАБОТАЕТ НА КУХНЕ."},
{"ОРЕН ВЕЙЛ","НАЧАЛЬНИК","КОЛЬЦО-ПЕЧАТКА И ТРОСТЬ. ВЛАДЕЛЕЦ КЛЮЧА D7."},
};
static const char* fatesRU[8]={"ПОБЕГ","ПАДЕНИЕ","ЭЛЕКТРОДУГА","АЗОТ / НЕТ O2","ПЕРЕОХЛАЖДЕНИЕ","УГАРНЫЙ ГАЗ","СПАСЕНИЕ","ЗАЖАТ ДВЕРЬЮ"};
static const Scene storyRU[10]={
{"ЩИТОВАЯ","22:17","ФИГУРА A",{
{126,152,"ГАЕЧНЫЙ КЛЮЧ","БОЛЬШОЙ ГАЕЧНЫЙ КЛЮЧ НА ПОЯСЕ. ПО ГРАФИКУ МЕХАНИК ДЕЖУРИТ В ШЛЮЗЕ."},
{13,100,"ВСПЫШКА","ДУГА ИЗ ЩИТА ПОРАЗИЛА ЧЕЛОВЕКА. АВАРИЙНАЯ ЗАЩИТА НЕ СРАБОТАЛА."},
{33,47,"ПАНЕЛЬ","ПРИЧИНА СБОЯ: ЗАЩИТУ ОТКЛЮЧИЛИ В 22:03 КОМАНДОЙ ИЗ СЕРВЕРНОЙ."},
}},
{"ШЛЮЗ","22:24","ФИГУРА B",{
{42,187,"РУКАВ","ДВЕ ПОЛОСЫ НА РУКАВЕ. НА ЗАПЯСТЬЕ БЕЛЫЙ БИНТ."},
{89,112,"ЗАМОК","НАРУЖНАЯ ДВЕРЬ ЗАКРЫТА. ВНУТРЕННЯЯ ЗАКЛИНИЛА ПОСЛЕ СБОЯ."},
{21,63,"ТЕМПЕРАТУРА","МИНУС 48. ОБОГРЕВ НЕ РАБОТАЕТ. ЧЕЛОВЕК ЗАМЁРЗ."},
}},
{"АНТЕННА","23:02","ФИГУРА C",{
{34,103,"ГАРНИТУРА","РАДИОГАРНИТУРА С МИКРОФОНОМ. СИГНАЛ ПРИНЯТ СПАСАТЕЛЯМИ."},
{118,138,"СПАСАТЕЛИ","СПАСАТЕЛЬНЫЙ ВЕЗДЕХОД. ЭКИПАЖ ЗАБРАЛ ОДНОГО ЧЕЛОВЕКА."},
{26,36,"МАЯК","ПОДТВЕРЖДЕНИЕ В 23:02: ОДИН ЧЕЛОВЕК СПАСЁН."},
}},
{"ЛЕДОВАЯ ШАХТА","22:12","ФИГУРА D",{
{43,211,"БЛОКНОТ","НА ОБЛОЖКЕ ЗВЕЗДА. ВНУТРИ ЗАМЕРЫ ЛЬДА И ГЛУБИНЫ ШАХТЫ."},
{100,82,"ТРОС","ЛЕБЁДКА ОСТАНОВИЛАСЬ БЕЗ ПИТАНИЯ. ТРОС ОБОРВАЛСЯ."},
{69,171,"ШАХТА","ФИГУРА СОРВАЛАСЬ НА НИЖНЮЮ ПЛОЩАДКУ. СЛЕДОВ БОРЬБЫ НЕТ."},
}},
{"АВАРИЙНАЯ ДВЕРЬ","22:21","ФИГУРА E",{
{54,130,"ЖЕТОН","ЖЕТОН-ЩИТ СО ЗВЕЗДОЙ. ФИГУРА УДЕРЖИВАЕТ ДВЕРЬ."},
{58,61,"ДВЕРЬ","ПИТАНИЕ ПРОПАЛО. ДВЕРЬ РУХНУЛА, ЧЕЛОВЕК ОСТАЛСЯ ПОД НЕЙ."},
{112,142,"СВИДЕТЕЛЬ","ВТОРОЙ С ДВУМЯ ПОЛОСАМИ УСПЕЛ ПРОЙТИ. ОН ПОБЕЖАЛ К ШЛЮЗУ."},
}},
{"КУХНЯ","22:19","ФИГУРА F",{
{105,156,"ФАРТУК","НА ФАРТУКЕ КВАДРАТНАЯ НАШИВКА. ЧЕЛОВЕК РАБОТАЛ У ПЛИТЫ."},
{114,55,"ДАТЧИК CO","CO В ОПАСНОЙ ЗОНЕ. УГАРНЫЙ ГАЗ ЗАПОЛНИЛ КУХНЮ."},
{39,33,"ВЫТЯЖКА","ВЫТЯЖКА ОТКЛЮЧЕНА КОМАНДОЙ С СЕРВЕРА. ГЕНЕРАТОР РАБОТАЛ."},
}},
{"ЛАЗАРЕТ","22:23","ФИГУРА G",{
{114,158,"КРЕСТ","БЕЛЫЙ ХАЛАТ С КРЕСТОМ. РЯДОМ МЕДИЦИНСКОЕ ОБОРУДОВАНИЕ."},
{33,76,"БАЛЛОНЫ","ШЛАНГ АЗОТА РАЗОРВАН. ГАЗ ВЫТЕСНИЛ КИСЛОРОД."},
{20,44,"ДАВЛЕНИЕ","БАЛЛОН ПУСТ. СИГНАЛИЗАЦИЯ НИЗКОГО КИСЛОРОДА БЫЛА ОТКЛЮЧЕНА."},
}},
{"ГАРАЖ","22:06","ФИГУРА H",{
{86,140,"ТРОСТЬ","ФИГУРА С ТРОСТЬЮ И КОЛЬЦОМ-ПЕЧАТКОЙ. ОНА НЕ ПОСТРАДАЛА."},
{37,90,"ТРАНСПОРТ","ВЕЗДЕХОД ВЫШЕЛ ИЗ ГАРАЖА ДО АВАРИИ. ВНУТРИ ОДИН ЧЕЛОВЕК."},
{105,82,"ПАНЕЛЬ","ГАРАЖ ОТКРЫТ КЛЮЧОМ D7. ВЫЕЗД БЕЗ СОГЛАСОВАНИЯ."},
}},
{"СОВЕЩАНИЕ","21:58","КОНТЕКСТ",{
{100,67,"ИНСТРУКЦИЯ","ПРИ СБОЕ ПИТАНИЯ ВЕНТИЛЯЦИЮ ОТКЛЮЧАТЬ ЗАПРЕЩЕНО."},
{19,217,"КЛЮЧ D7","D7 - ЛИЧНЫЙ КЛЮЧ НАЧАЛЬНИКА. ТОЛЬКО ОН ИМЕЕТ ТАКИЕ ПРАВА."},
{72,174,"РАСПИСАНИЕ","ИНЖЕНЕР В ЩИТОВОЙ, МЕХАНИК В ШЛЮЗЕ, РАДИСТ У АНТЕННЫ."},
}},
{"СЕРВЕРНАЯ","22:03","КОНТЕКСТ",{
{105,109,"АУДИТ","22:03. КЛЮЧ D7 ПРИНУДИТЕЛЬНО ОТКЛЮЧИЛ ЗАЩИТУ И ВЕНТИЛЯЦИЮ."},
{80,156,"АРХИВ","КТО-ТО ПЫТАЛСЯ СТЕРЕТЬ ОТЧЁТЫ О ПРОПАЖЕ ТОПЛИВА. АВАРИЯ НУЖНА КАК ПРИКРЫТИЕ."},
{109,179,"РАСПЕЧАТКА","РЕЗЕРВНЫЙ АРХИВ: СПАСАТЕЛИ ЗАБРАЛИ ОДНОГО. СБОЙ НЕ БЫЛ СТИХИЙНЫМ."},
}},
};
static const Crew crewDE[8]={
{"MARA WOLF","INGENIEURIN","WARTET DIE SCHALTSCHRÄNKE. TRÄGT EINEN GROSSEN SCHRAUBENSCHLÜSSEL."},
{"IVO STEIN","ARZT","ARBEITET IM LAZARETT. KREUZ AUF DEM WEISSEN KITTEL."},
{"NIKA ORLOW","FUNKERIN","HEADSET MIT MIKROFON. HAT DIENST AN DER ANTENNE."},
{"LEON VOSS","WACHE","SCHILDABZEICHEN MIT STERN. ZUSTÄNDIG FÜR NOTTÜREN."},
{"ADA LIN","GLAZIOLOGIN","NOTIZBUCH MIT STERN. NIMMT PROBEN IM EISSCHACHT."},
{"EMIL KRAUS","MECHANIKER","ZWEI STREIFEN AM ÄRMEL, VERBAND AM HANDGELENK."},
{"SERA MALIK","KOCH","SCHÜRZE MIT QUADRATISCHEM AUFNÄHER. DIENST IN DER KÜCHE."},
{"OREN VALE","LEITER","SIEGELRING UND GEHSTOCK. BESITZER VON SCHLÜSSEL D7."},
};
static const char* fatesDE[8]={"FLUCHT","STURZ","LICHTBOGEN","STICKSTOFF","ERFROREN","CO-VERGIFTUNG","GERETTET","EINGEKLEMMT"};
static const Scene storyDE[10]={
{"SCHALTRAUM","22:17","PERSON A",{
{126,152,"WERKZEUG","GROSSER SCHRAUBENSCHLÜSSEL AM GÜRTEL. DER MECHANIKER WAR IN DER SCHLEUSE."},
{13,100,"LICHTBOGEN","DER LICHTBOGEN TRAF DIE PERSON. DIE SCHUTZSCHALTUNG LÖSTE NICHT AUS."},
{33,47,"ANZEIGE","FEHLER: DER SCHUTZ WURDE UM 22:03 VOM SERVERRAUM AUS DEAKTIVIERT."},
}},
{"LUFTSCHLEUSE","22:24","PERSON B",{
{42,187,"ÄRMEL","ZWEI STREIFEN AM ÄRMEL. WEISSER VERBAND AM HANDGELENK."},
{89,112,"TÜRVERSCHLUSS","AUSSENTÜR VERRIEGELT. DIE INNENTÜR KLEMMTE NACH DEM STROMAUSFALL."},
{21,63,"TEMPERATUR","MINUS 48 GRAD. DIE HEIZUNG IST AUS. DIE PERSON ERFROR."},
}},
{"ANTENNE","23:02","PERSON C",{
{34,103,"HEADSET","FUNK-HEADSET MIT MIKROFON. DIE RETTUNGSKRÄFTE EMPFINGEN DAS SIGNAL."},
{118,138,"RETTUNG","RETTUNGSRAUPE. DIE BESATZUNG NAHM EINE PERSON AUF."},
{26,36,"FUNKMAST","BESTÄTIGUNG UM 23:02: EINE PERSON WURDE GERETTET."},
}},
{"EISSCHACHT","22:12","PERSON D",{
{43,211,"NOTIZBUCH","STERN AUF DEM UMSCHLAG. DARIN MESSWERTE VON EIS UND SCHACHTTIEFE."},
{100,82,"SEIL","DIE WINDE STOPPTE OHNE STROM. DAS SEIL RISS."},
{69,171,"SCHACHT","DIE PERSON STÜRZTE AUF DIE UNTERE EBENE. KEINE KAMPFSPUREN."},
}},
{"NOTTÜR","22:21","PERSON E",{
{54,130,"ABZEICHEN","SCHILDABZEICHEN MIT STERN. DIE PERSON HÄLT DIE TÜR AUF."},
{58,61,"TÜR","DER STROM FIEL AUS. DIE TÜR STÜRZTE HERAB UND KLEMMTE DIE PERSON EIN."},
{112,142,"ZEUGE","DIE ZWEITE PERSON MIT ZWEI STREIFEN ENTKAM ZUR LUFTSCHLEUSE."},
}},
{"KÜCHE","22:19","PERSON F",{
{105,156,"SCHÜRZE","QUADRATISCHER AUFNÄHER AUF DER SCHÜRZE. DIE PERSON ARBEITETE AM HERD."},
{114,55,"CO-MESSGERÄT","CO IM GEFAHRENBEREICH. KOHLENMONOXID FÜLLTE DIE KÜCHE."},
{39,33,"ABZUG","DER ABZUG WURDE VOM SERVER AUS DEAKTIVIERT. DER GENERATOR LIEF."},
}},
{"LAZARETT","22:23","PERSON G",{
{114,158,"KREUZ","WEISSER KITTEL MIT KREUZ. DANEBEN MEDIZINISCHE GERÄTE."},
{33,76,"GASFLASCHEN","STICKSTOFFSCHLAUCH GERISSEN. DAS GAS VERDRÄNGTE DEN SAUERSTOFF."},
{20,44,"MANOMETER","FLASCHE LEER. DIE SAUERSTOFF-WARNUNG WAR DEAKTIVIERT."},
}},
{"GARAGE","22:06","PERSON H",{
{86,140,"GEHSTOCK","PERSON MIT GEHSTOCK UND SIEGELRING. SIE BLIEB UNVERLETZT."},
{37,90,"RAUPENFAHRZEUG","DIE RAUPE VERLIESS DIE GARAGE VOR DEM UNFALL. EINE PERSON AN BORD."},
{105,82,"ZUGANG","GARAGE MIT D7 GEÖFFNET. ABFAHRT NICHT GENEHMIGT."},
}},
{"BESPRECHUNG","21:58","KONTEXT",{
{100,67,"ANWEISUNG","BEI STROMAUSFALL DARF DIE NOTLÜFTUNG NICHT ABGESCHALTET WERDEN."},
{19,217,"SCHLÜSSEL D7","D7 IST DER PERSÖNLICHE SCHLÜSSEL DES LEITERS. NUR ER HAT DIESE RECHTE."},
{72,174,"DIENSTPLAN","INGENIEURIN IM SCHALTRAUM, MECHANIKER IN DER SCHLEUSE, FUNKERIN AM MAST."},
}},
{"SERVERRAUM","22:03","KONTEXT",{
{105,109,"AUDIT","22:03. SCHLÜSSEL D7 DEAKTIVIERTE SCHUTZ UND LÜFTUNG PER ZWANGSBEFEHL."},
{80,156,"ARCHIV","VERSUCH, BERICHTE ÜBER FEHLENDEN TREIBSTOFF ZU LÖSCHEN. DER UNFALL WAR TARNUNG."},
{109,179,"AUSDRUCK","SICHERUNGSARCHIV: EINE PERSON GERETTET. DER AUSFALL WAR NICHT ZUFÄLLIG."},
}},
};
static const uint8_t chronology[10]={8,9,7,3,0,5,4,6,1,2};
