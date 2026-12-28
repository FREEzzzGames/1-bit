from pathlib import Path
import json
B=Path(__file__).resolve().parents[1]
c=json.loads((B/'assets/hotspots.json').read_text())['clues']
crew=[
(("МАРА ВОЛК","ИНЖЕНЕР","ГОТОВИТ АВАРИЙНЫЕ ЩИТЫ. НОСИТ БОЛЬШОЙ ГАЕЧНЫЙ КЛЮЧ НА ПОЯСЕ."),("MARA WOLF","INGENIEURIN","WARTET DIE SCHALTSCHRÄNKE. TRÄGT EINEN GROSSEN SCHRAUBENSCHLÜSSEL.")),
(("ИВО ШТЕЙН","МЕДИК","РАБОТАЕТ В ЛАЗАРЕТЕ. НА БЕЛОМ ХАЛАТЕ КРЕСТ."),("IVO STEIN","ARZT","ARBEITET IM LAZARETT. KREUZ AUF DEM WEISSEN KITTEL.")),
(("НИКА ОРЛОВ","РАДИСТ","ГАРНИТУРА С МИКРОФОНОМ. ДЕЖУРИТ У АНТЕННЫ."),("NIKA ORLOW","FUNKERIN","HEADSET MIT MIKROFON. HAT DIENST AN DER ANTENNE.")),
(("ЛЕОН ВОСС","ОХРАНА","ЖЕТОН-ЩИТ СО ЗВЕЗДОЙ. ОТВЕЧАЕТ ЗА АВАРИЙНЫЕ ДВЕРИ."),("LEON VOSS","WACHE","SCHILDABZEICHEN MIT STERN. ZUSTÄNDIG FÜR NOTTÜREN.")),
(("АДА ЛИН","ГЛЯЦИОЛОГ","БЛОКНОТ СО ЗВЕЗДОЙ. БЕРЁТ ПРОБЫ В ЛЕДОВОЙ ШАХТЕ."),("ADA LIN","GLAZIOLOGIN","NOTIZBUCH MIT STERN. NIMMT PROBEN IM EISSCHACHT.")),
(("ЭМИЛЬ КРАУС","МЕХАНИК","ДВЕ ПОЛОСЫ НА РУКАВЕ, ПОВЯЗКА НА ЗАПЯСТЬЕ."),("EMIL KRAUS","MECHANIKER","ZWEI STREIFEN AM ÄRMEL, VERBAND AM HANDGELENK.")),
(("СЕРА МАЛИК","ПОВАР","ФАРТУК С КВАДРАТНОЙ НАШИВКОЙ. РАБОТАЕТ НА КУХНЕ."),("SERA MALIK","KOCH","SCHÜRZE MIT QUADRATISCHEM AUFNÄHER. DIENST IN DER KÜCHE.")),
(("ОРЕН ВЕЙЛ","НАЧАЛЬНИК","КОЛЬЦО-ПЕЧАТКА И ТРОСТЬ. ВЛАДЕЛЕЦ КЛЮЧА D7."),("OREN VALE","LEITER","SIEGELRING UND GEHSTOCK. BESITZER VON SCHLÜSSEL D7."))]
fates=[["ПОБЕГ","ПАДЕНИЕ","ЭЛЕКТРОДУГА","АЗОТ / НЕТ O2","ПЕРЕОХЛАЖДЕНИЕ","УГАРНЫЙ ГАЗ","СПАСЕНИЕ","ЗАЖАТ ДВЕРЬЮ"],["FLUCHT","STURZ","LICHTBOGEN","STICKSTOFF","ERFROREN","CO-VERGIFTUNG","GERETTET","EINGEKLEMMT"]]
# Each tuple: title RU/DE, timestamp, 3 clue label and content translations.
scenes=[
(("ЩИТОВАЯ","SCHALTRAUM"),"22:17",[
 (("ГАЕЧНЫЙ КЛЮЧ","WERKZEUG"),("БОЛЬШОЙ ГАЕЧНЫЙ КЛЮЧ НА ПОЯСЕ. ПО ГРАФИКУ МЕХАНИК ДЕЖУРИТ В ШЛЮЗЕ.","GROSSER SCHRAUBENSCHLÜSSEL AM GÜRTEL. DER MECHANIKER WAR IN DER SCHLEUSE.")),
 (("ВСПЫШКА","LICHTBOGEN"),("ДУГА ИЗ ЩИТА ПОРАЗИЛА ЧЕЛОВЕКА. АВАРИЙНАЯ ЗАЩИТА НЕ СРАБОТАЛА.","DER LICHTBOGEN TRAF DIE PERSON. DIE SCHUTZSCHALTUNG LÖSTE NICHT AUS.")),
 (("ПАНЕЛЬ","ANZEIGE"),("ПРИЧИНА СБОЯ: ЗАЩИТУ ОТКЛЮЧИЛИ В 22:03 КОМАНДОЙ ИЗ СЕРВЕРНОЙ.","FEHLER: DER SCHUTZ WURDE UM 22:03 VOM SERVERRAUM AUS DEAKTIVIERT."))]),
(("ШЛЮЗ","LUFTSCHLEUSE"),"22:24",[
 (("РУКАВ","ÄRMEL"),("ДВЕ ПОЛОСЫ НА РУКАВЕ. НА ЗАПЯСТЬЕ БЕЛЫЙ БИНТ.","ZWEI STREIFEN AM ÄRMEL. WEISSER VERBAND AM HANDGELENK.")),
 (("ЗАМОК","TÜRVERSCHLUSS"),("НАРУЖНАЯ ДВЕРЬ ЗАКРЫТА. ВНУТРЕННЯЯ ЗАКЛИНИЛА ПОСЛЕ СБОЯ.","AUSSENTÜR VERRIEGELT. DIE INNENTÜR KLEMMTE NACH DEM STROMAUSFALL.")),
 (("ТЕМПЕРАТУРА","TEMPERATUR"),("МИНУС 48. ОБОГРЕВ НЕ РАБОТАЕТ. ЧЕЛОВЕК ЗАМЁРЗ.","MINUS 48 GRAD. DIE HEIZUNG IST AUS. DIE PERSON ERFROR."))]),
(("АНТЕННА","ANTENNE"),"23:02",[
 (("ГАРНИТУРА","HEADSET"),("РАДИОГАРНИТУРА С МИКРОФОНОМ. СИГНАЛ ПРИНЯТ СПАСАТЕЛЯМИ.","FUNK-HEADSET MIT MIKROFON. DIE RETTUNGSKRÄFTE EMPFINGEN DAS SIGNAL.")),
 (("СПАСАТЕЛИ","RETTUNG"),("СПАСАТЕЛЬНЫЙ ВЕЗДЕХОД. ЭКИПАЖ ЗАБРАЛ ОДНОГО ЧЕЛОВЕКА.","RETTUNGSRAUPE. DIE BESATZUNG NAHM EINE PERSON AUF.")),
 (("МАЯК","FUNKMAST"),("ПОДТВЕРЖДЕНИЕ В 23:02: ОДИН ЧЕЛОВЕК СПАСЁН.","BESTÄTIGUNG UM 23:02: EINE PERSON WURDE GERETTET."))]),
(("ЛЕДОВАЯ ШАХТА","EISSCHACHT"),"22:12",[
 (("БЛОКНОТ","NOTIZBUCH"),("НА ОБЛОЖКЕ ЗВЕЗДА. ВНУТРИ ЗАМЕРЫ ЛЬДА И ГЛУБИНЫ ШАХТЫ.","STERN AUF DEM UMSCHLAG. DARIN MESSWERTE VON EIS UND SCHACHTTIEFE.")),
 (("ТРОС","SEIL"),("ЛЕБЁДКА ОСТАНОВИЛАСЬ БЕЗ ПИТАНИЯ. ТРОС ОБОРВАЛСЯ.","DIE WINDE STOPPTE OHNE STROM. DAS SEIL RISS.")),
 (("ШАХТА","SCHACHT"),("ФИГУРА СОРВАЛАСЬ НА НИЖНЮЮ ПЛОЩАДКУ. СЛЕДОВ БОРЬБЫ НЕТ.","DIE PERSON STÜRZTE AUF DIE UNTERE EBENE. KEINE KAMPFSPUREN."))]),
(("АВАРИЙНАЯ ДВЕРЬ","NOTTÜR"),"22:21",[
 (("ЖЕТОН","ABZEICHEN"),("ЖЕТОН-ЩИТ СО ЗВЕЗДОЙ. ФИГУРА УДЕРЖИВАЕТ ДВЕРЬ.","SCHILDABZEICHEN MIT STERN. DIE PERSON HÄLT DIE TÜR AUF.")),
 (("ДВЕРЬ","TÜR"),("ПИТАНИЕ ПРОПАЛО. ДВЕРЬ РУХНУЛА, ЧЕЛОВЕК ОСТАЛСЯ ПОД НЕЙ.","DER STROM FIEL AUS. DIE TÜR STÜRZTE HERAB UND KLEMMTE DIE PERSON EIN.")),
 (("СВИДЕТЕЛЬ","ZEUGE"),("ВТОРОЙ С ДВУМЯ ПОЛОСАМИ УСПЕЛ ПРОЙТИ. ОН ПОБЕЖАЛ К ШЛЮЗУ.","DIE ZWEITE PERSON MIT ZWEI STREIFEN ENTKAM ZUR LUFTSCHLEUSE."))]),
(("КУХНЯ","KÜCHE"),"22:19",[
 (("ФАРТУК","SCHÜRZE"),("НА ФАРТУКЕ КВАДРАТНАЯ НАШИВКА. ЧЕЛОВЕК РАБОТАЛ У ПЛИТЫ.","QUADRATISCHER AUFNÄHER AUF DER SCHÜRZE. DIE PERSON ARBEITETE AM HERD.")),
 (("ДАТЧИК CO","CO-MESSGERÄT"),("CO В ОПАСНОЙ ЗОНЕ. УГАРНЫЙ ГАЗ ЗАПОЛНИЛ КУХНЮ.","CO IM GEFAHRENBEREICH. KOHLENMONOXID FÜLLTE DIE KÜCHE.")),
 (("ВЫТЯЖКА","ABZUG"),("ВЫТЯЖКА ОТКЛЮЧЕНА КОМАНДОЙ С СЕРВЕРА. ГЕНЕРАТОР РАБОТАЛ.","DER ABZUG WURDE VOM SERVER AUS DEAKTIVIERT. DER GENERATOR LIEF."))]),
(("ЛАЗАРЕТ","LAZARETT"),"22:23",[
 (("КРЕСТ","KREUZ"),("БЕЛЫЙ ХАЛАТ С КРЕСТОМ. РЯДОМ МЕДИЦИНСКОЕ ОБОРУДОВАНИЕ.","WEISSER KITTEL MIT KREUZ. DANEBEN MEDIZINISCHE GERÄTE.")),
 (("БАЛЛОНЫ","GASFLASCHEN"),("ШЛАНГ АЗОТА РАЗОРВАН. ГАЗ ВЫТЕСНИЛ КИСЛОРОД.","STICKSTOFFSCHLAUCH GERISSEN. DAS GAS VERDRÄNGTE DEN SAUERSTOFF.")),
 (("ДАВЛЕНИЕ","MANOMETER"),("БАЛЛОН ПУСТ. СИГНАЛИЗАЦИЯ НИЗКОГО КИСЛОРОДА БЫЛА ОТКЛЮЧЕНА.","FLASCHE LEER. DIE SAUERSTOFF-WARNUNG WAR DEAKTIVIERT."))]),
(("ГАРАЖ","GARAGE"),"22:06",[
 (("ТРОСТЬ","GEHSTOCK"),("ФИГУРА С ТРОСТЬЮ И КОЛЬЦОМ-ПЕЧАТКОЙ. ОНА НЕ ПОСТРАДАЛА.","PERSON MIT GEHSTOCK UND SIEGELRING. SIE BLIEB UNVERLETZT.")),
 (("ТРАНСПОРТ","RAUPENFAHRZEUG"),("ВЕЗДЕХОД ВЫШЕЛ ИЗ ГАРАЖА ДО АВАРИИ. ВНУТРИ ОДИН ЧЕЛОВЕК.","DIE RAUPE VERLIESS DIE GARAGE VOR DEM UNFALL. EINE PERSON AN BORD.")),
 (("ПАНЕЛЬ","ZUGANG"),("ГАРАЖ ОТКРЫТ КЛЮЧОМ D7. ВЫЕЗД БЕЗ СОГЛАСОВАНИЯ.","GARAGE MIT D7 GEÖFFNET. ABFAHRT NICHT GENEHMIGT."))]),
(("СОВЕЩАНИЕ","BESPRECHUNG"),"21:58",[
 (("ИНСТРУКЦИЯ","ANWEISUNG"),("ПРИ СБОЕ ПИТАНИЯ ВЕНТИЛЯЦИЮ ОТКЛЮЧАТЬ ЗАПРЕЩЕНО.","BEI STROMAUSFALL DARF DIE NOTLÜFTUNG NICHT ABGESCHALTET WERDEN.")),
 (("КЛЮЧ D7","SCHLÜSSEL D7"),("D7 - ЛИЧНЫЙ КЛЮЧ НАЧАЛЬНИКА. ТОЛЬКО ОН ИМЕЕТ ТАКИЕ ПРАВА.","D7 IST DER PERSÖNLICHE SCHLÜSSEL DES LEITERS. NUR ER HAT DIESE RECHTE.")),
 (("РАСПИСАНИЕ","DIENSTPLAN"),("ИНЖЕНЕР В ЩИТОВОЙ, МЕХАНИК В ШЛЮЗЕ, РАДИСТ У АНТЕННЫ.","INGENIEURIN IM SCHALTRAUM, MECHANIKER IN DER SCHLEUSE, FUNKERIN AM MAST."))]),
(("СЕРВЕРНАЯ","SERVERRAUM"),"22:03",[
 (("АУДИТ","AUDIT"),("22:03. КЛЮЧ D7 ПРИНУДИТЕЛЬНО ОТКЛЮЧИЛ ЗАЩИТУ И ВЕНТИЛЯЦИЮ.","22:03. SCHLÜSSEL D7 DEAKTIVIERTE SCHUTZ UND LÜFTUNG PER ZWANGSBEFEHL.")),
 (("АРХИВ","ARCHIV"),("КТО-ТО ПЫТАЛСЯ СТЕРЕТЬ ОТЧЁТЫ О ПРОПАЖЕ ТОПЛИВА. АВАРИЯ НУЖНА КАК ПРИКРЫТИЕ.","VERSUCH, BERICHTE ÜBER FEHLENDEN TREIBSTOFF ZU LÖSCHEN. DER UNFALL WAR TARNUNG.")),
 (("РАСПЕЧАТКА","AUSDRUCK"),("РЕЗЕРВНЫЙ АРХИВ: СПАСАТЕЛИ ЗАБРАЛИ ОДНОГО. СБОЙ НЕ БЫЛ СТИХИЙНЫМ.","SICHERUNGSARCHIV: EINE PERSON GERETTET. DER AUSFALL WAR NICHT ZUFÄLLIG."))])]
def q(s):return json.dumps(s,ensure_ascii=False)
p=B/'firmware/LastSignal/Story.h'
with p.open('w') as f:
 f.write('#pragma once\nstruct Crew {const char* name;const char* role;const char* bio;};\nstruct Clue {uint8_t x,y;const char* label;const char* note;};\nstruct Scene {const char* title;const char* time;const char* tag;Clue c[3];};\n')
 for lang,suf in [(0,'RU'),(1,'DE')]:
  f.write('static const Crew crew'+suf+'[8]={\n')
  for person in crew:f.write('{'+','.join(map(q,person[lang]))+'},\n')
  f.write('};\nstatic const char* fates'+suf+'[8]={'+','.join(map(q,fates[lang]))+'};\n')
  f.write('static const Scene story'+suf+'[10]={\n')
  for j,(title,time,cl) in enumerate(scenes):
   tag=(('ФИГУРА ' if lang==0 else 'PERSON ')+chr(65+j)) if j<8 else ('КОНТЕКСТ' if lang==0 else 'KONTEXT')
   f.write('{'+q(title[lang])+','+q(time)+','+q(tag)+',{\n')
   for k,(label,note) in enumerate(cl):
    x,y=c[j][k];f.write('{'+str(x)+','+str(y)+','+q(label[lang])+','+q(note[lang])+'},\n')
   f.write('}},\n')
  f.write('};\n')
 f.write('static const uint8_t chronology[10]={8,9,7,3,0,5,4,6,1,2};\n')
