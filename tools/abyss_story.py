from pathlib import Path
import json
B=Path(__file__).resolve().parents[1]
# A-I are in the order of the official roster, but the selectable roster is shuffled.
# Visual coordinates refer to the approved 135x240 native frames.
caseScenes=[0,2,3,4,5,6,9,12,15]
clues=[[(95,134),(45,163),(114,48)],[(46,182),(112,52),(113,143)],[(108,170),(34,176),(81,96)],[(111,120),(39,103),(25,40)],[(120,138),(21,132),(104,215)],[(38,140),(111,153),(89,217)],[(22,118),(42,175),(120,118)],[(93,188),(47,163),(80,130)],[(98,143),(79,131),(80,201)],[(33,107),(33,185),(97,78)],[(76,117),(54,83),(108,58)],[(92,200),(98,160),(90,50)],[(106,190),(42,179),(90,94)],[(115,147),(27,130),(94,69)],[(27,155),(76,146),(104,87)],[(54,140),(105,175),(18,28)]]
# roster is shuffled relative to the cases: navigator, engineer, medic, captain,
# scientist, radio operator, safety officer, diver, unlisted operator.
crew=[
(("ИДА КЕЛЛЕР","ШТУРМАН","КОРОТКАЯ СТРИЖКА, ЧАСЫ И ЦИРКУЛЬ. ОТВЕЧАЕТ ЗА КАРТЫ."),("IDA KELLER","NAVIGATION","KURZES HAAR, ARMBANDUHR, ZIRKEL. ZUSTÄNDIG FÜR KARTEN.")),
(("БРУНО ХАРТ","ИНЖЕНЕР","МАСЛЯНЫЕ ПЕРЧАТКИ; НА КУРТКЕ ДВА СКРЕЩЁННЫХ КЛЮЧА."),("BRUNO HART","INGENIEUR","ÖLIGE HANDSCHUHE. ZWEI GEKREUZTE SCHLÜSSEL AUF DER JACKE.")),
(("ЛИНА МОРО","МЕДИК","БЕЛЫЙ ХАЛАТ И ПОВЯЗКА С КРЕСТОМ. РУКОВОДИТ ПОМОЩЬЮ."),("LINA MOREAU","ÄRZTIN","WEISSER KITTEL, KREUZARMBINDE. LEITET DIE ERSTE HILFE.")),
(("АЛЕКС РЕЙН","КАПИТАН","ЯКОРЬ НА ВОРОТНИКЕ, КОЖАНЫЙ ЖУРНАЛ. КОМАНДУЕТ NEREUS-9."),("ALEX RHEIN","KAPITÄN","ANKER AM KRAGEN, LEDERLOGBUCH. LEITET DIE NEREUS-9.")),
(("ЭВА САТО","УЧЁНЫЙ","БЛОКНОТ НА СПИРАЛИ. ХРАНИТ ИСХОДНЫЕ ДАННЫЕ И ОБРАЗЦЫ."),("EVA SATO","FORSCHERIN","SPIRALBLOCK. VERWAHRT ORIGINALDATEN UND PROBEN.")),
(("НОЙ БЕРГ","РАДИСТ","НАУШНИКИ, ТРЕУГОЛЬНАЯ НАШИВКА. ВЕДЁТ РАДИОЖУРНАЛ."),("NOAH BERG","FUNKER","KOPFHÖRER, DREIECKSAUFNÄHER. FÜHRT DAS FUNKBUCH.")),
(("ВЕРА КОЛЬ","ИНСПЕКТОР","КЛЕТЧАТЫЙ ШАРФ, СВЯЗКА КЛЮЧЕЙ. ХРАНИТ СПИСКИ ЭКИПАЖА."),("VERA KOHL","INSPEKTORIN","KAROSCHAL UND SCHLÜSSELBUND. VERWALTET CREWLISTEN.")),
(("КАЙ ФОГЕЛЬ","ВОДОЛАЗ","ТЯЖЁЛЫЙ КОСТЮМ, КРУГЛАЯ НАШИВКА. ДЕЖУРИТ У ШЛЮЗА."),("KAI VOGEL","TAUCHER","TAUCHANZUG, RUNDER AUFNÄHER. DIENST AN DER SCHLEUSE.")),
(("ЭЛИАС НОРД","ОПЕРАТОР E09","АРХИВ LANTERN: СВЕТЛАЯ ПОВЯЗКА, ЖЕТОН E09. НЕ В СПИСКЕ ЛОДКИ."),("ELIAS NORD","OPERATOR E09","LANTERN-AKTE: HELLE ARMBINDE, MARKE E09. NICHT IN DER CREWLISTE."))]
# outcome order deliberately independent of name order.
fates=[["БЕЗ СОЗНАНИЯ","РАНЕН","ОСТАЛСЯ","ПОСЛЕДНИЙ СИГНАЛ","СПАСМОДУЛЬ","ЗАДЕРЖАНА","ВЫНЕСЛА АРХИВ","ИЗОЛИРОВАН","ВЕЛА ЭВАКУАЦИЮ"],["BEWUSSTLOS","VERLETZT","ZURÜCKGEBLIEBEN","LETZTER FUNK","RETTUNGSMODUL","FESTGEHALTEN","ARCHIV GERETTET","ISOLIERT","EVAKUIERTE"]]
events=[["ПОСЛЕДНИЙ СИГНАЛ","ПЕРЕХОД","СБОЙ ОБОРУДОВАНИЯ","УХОД МОДУЛЯ"],["LETZTER FUNK","TRANSFER","ANLAGENAUSFALL","MODULSTART"]]
# Each photo is inspected as an archival memory. Records are fictional,
# not instructions for real submersible systems.
S=[
(("ЦЕНТРАЛЬНЫЙ ПОСТ","ZENTRALE"),"02:31",[
(("ЯКОРЬ","ANKER"),("НА ВОРОТНИКЕ ЯКОРЬ. ЧЕЛОВЕК ДЕРЖИТ КОЖАНЫЙ ЖУРНАЛ.","ANKER AM KRAGEN. DIE PERSON HÄLT DAS LEDERLOGBUCH.")),
(("ЖУРНАЛ","LOGBUCH"),("ЗАПИСЬ: КОМАНДИР ОСТАНЕТСЯ НА МЕСТЕ ДО ПОСЛЕДНЕГО ОТПРАВЛЕНИЯ.","EINTRAG: DER KAPITÄN BLEIBT BIS ZUR LETZTEN ABFAHRT ZURÜCK.")),
(("ЧАСЫ","UHR"),("02:31. ВСЕ ВОСЕМЬ ЧЛЕНОВ ЭКИПАЖА НА БОРТУ.","02:31. ALLE ACHT CREWMITGLIEDER SIND AN BORD."))]),
(("ПОСТ ПОСЛЕ","ZENTRALE DANACH"),"03:17",[
(("ЖУРНАЛ","LOGBUCH"),("ПОСЛЕДНЯЯ ЗАПИСЬ: КАПИТАН ОСТАЛСЯ В ДРУГОМ ОТСЕКЕ. ЛОДКА ПУСТА.","LETZTER EINTRAG: KAPITÄN BLIEB ANDERSWO ZURÜCK. DAS BOOT IST LEER.")),
(("ЧАСЫ","UHR"),("АРХИВ ПИТАНИЯ ОСТАНОВИЛСЯ НА 03:17. ВСЕ ЧАСЫ ЗАМЕРЛИ.","STROMARCHIV STOPPTE UM 03:17. ALLE UHREN STEHEN.")),
(("ПРОХОД","GANG"),("СЛЕДЫ ВЕДУТ К ШЛЮЗУ. НИКТО НЕ ОСТАЛСЯ В ЦЕНТРАЛЬНОМ ПОСТУ.","SPUREN FÜHREN ZUR SCHLEUSE. NIEMAND BLIEB IN DER ZENTRALE."))]),
(("НАВИГАЦИЯ","NAVIGATION"),"02:42",[
(("ЧАСЫ","ARMBANDUHR"),("НАРУЧНЫЕ ЧАСЫ, КОРОТКАЯ СТРИЖКА. НА СТОЛЕ КАРТЫ.","ARMBANDUHR, KURZES HAAR. KARTEN AUF DEM TISCH.")),
(("ЦИРКУЛЬ","ZIRKEL"),("ЛИЧНАЯ МЕТКА ШТУРМАНА. В ЖУРНАЛЕ УКАЗАН ПЕРВЫЙ СПАСМОДУЛЬ.","MARKIERUNG DER NAVIGATORIN. IM LOGBUCH STEHT MODUL EINS.")),
(("КАРТА","KARTE"),("02:42. МАРШРУТ ВНЕ ОФИЦИАЛЬНОГО ПЛАНА. КООРДИНАТЫ СКРЫТЫ.","02:42. ROUTE AUSSERHALB DES PLANS. KOORDINATEN VERBORGEN."))]),
(("МАШИННЫЙ ОТСЕК","MASCHINENRAUM"),"02:36",[
(("НАШИВКА","AUFNÄHER"),("ДВА СКРЕЩЁННЫХ ГАЕЧНЫХ КЛЮЧА. МАСЛЯНЫЕ ПЕРЧАТКИ.","ZWEI GEKREUZTE SCHRAUBENSCHLÜSSEL. ÖLIGE HANDSCHUHE.")),
(("ОБОРУДОВАНИЕ","ANLAGE"),("02:36. СБОЙ ОБОРУДОВАНИЯ ЗАПУСТИЛ АВАРИЮ. ЭТО ПЕРВОЕ СОБЫТИЕ.","02:36. ANLAGENAUSFALL LÖSTE DIE KRISE AUS. DAS ERSTE EREIGNIS.")),
(("ПРОТОКОЛ","PROTOKOLL"),("ИНЖЕНЕР ВЫШЕЛ ИЗ ОТСЕКА ЖИВЫМ. ПОВРЕЖДЕНИЕ ПРОИЗОШЛО ПОЗЖЕ.","INGENIEUR VERLIESS DEN RAUM LEBEND. VERLETZUNG KAM SPÄTER."))]),
(("ЛАЗАРЕТ","LAZARETT"),"02:51",[
(("КРЕСТ","KREUZ"),("ХАЛАТ С КРЕСТОМ. МЕДИК ГОТОВИТ ЭВАКУАЦИЮ ПАЦИЕНТОВ.","KITTEL MIT KREUZ. DIE ÄRZTIN BEREITET DIE EVAKUIERUNG VOR.")),
(("ПАЦИЕНТ","PATIENT"),("ПОД КУРТКОЙ ПАЦИЕНТА ТРЕУГОЛЬНАЯ НАШИВКА. ОН БЕЗ СОЗНАНИЯ.","PATIENT MIT DREIECKSAUFNÄHER. ER IST BEWUSSTLOS.")),
(("СУМКА","MEDIZINTASCHE"),("МЕДИК ВОЗЬМЁТ ПАЦИЕНТА С СОБОЙ И ПРОВЕДЁТ СПАСАТЕЛЬНУЮ ОПЕРАЦИЮ.","DIE ÄRZTIN NIMMT DEN PATIENTEN MIT UND LEITET DIE RETTUNG."))]),
(("РАДИОРУБКА","FUNKRAUM"),"02:46",[
(("ЗНАК","ABZEICHEN"),("НА КУРТКЕ ТРЕУГОЛЬНИК. НАУШНИКИ И РАДИОЖУРНАЛ.","DREIECK AUF DER JACKE. KOPFHÖRER UND FUNKBUCH.")),
(("МИКРОФОН","MIKROFON"),("СИГНАЛ ОБОРВАЛСЯ В 02:46. РАДИСТ ПОТЕРЯЛ СОЗНАНИЕ.","FUNK BRACH UM 02:46 AB. DER FUNKER WURDE BEWUSSTLOS.")),
(("ЖУРНАЛ","FUNKBUCH"),("ПОСЛЕДНЯЯ РАДИОГРАММА 03:17 НЕ ИЗ ЭТОЙ РУБКИ.","DIE LETZTE MELDUNG UM 03:17 KAM NICHT AUS DIESEM RAUM."))]),
(("ШЛЮЗ","SCHLEUSE"),"03:04",[
(("ЭМБЛЕМА","EMBLEM"),("КРУГЛАЯ НАШИВКА НА ВОДОЛАЗНОМ КОСТЮМЕ.","RUNDER AUFNÄHER AUF DEM TAUCHANZUG.")),
(("ШЛЕМ","HELM"),("ВОДОЛАЗ ОСТАЛСЯ У ДВЕРИ, ПРОПУСКАЯ ОСТАЛЬНЫХ.","DER TAUCHER BLIEB AN DER TÜR UND LIESS DIE ANDEREN DURCH.")),
(("ДВЕРЬ","TÜR"),("ЗАКРЫВАЮЩАЯСЯ ДВЕРЬ ОТРЕЗАЛА ВОДОЛАЗА. ОН ИЗОЛИРОВАН, НО ЖИВ.","DIE TÜR TRENNTE DEN TAUCHER AB. ISOLIERT, ABER AM LEBEN."))]),
(("КАЮТА","KABINE"),"02:48",[
(("КОНВЕРТ","UMSCHLAG"),("СЕКРЕТНАЯ ПЕЧАТЬ: LANTERN. ПЛАН НЕИЗВЕСТНОГО СТЫКОВОЧНОГО ТОННЕЛЯ.","GEHEIMSIEGEL: LANTERN. PLAN EINES UNBEKANNTEN TRANSFERTUNNELS.")),
(("СПИСОК","CREWLISTE"),("ВОСЕМЬ ИМЁН. НО В ФАЙЛЕ СВЯЗИ ЕСТЬ ДЕВЯТЫЙ КОД: E09.","ACHT NAMEN. ABER DAS FUNKARCHIV ENTHÄLT EINEN NEUNTEN CODE: E09.")),
(("ШАРФ","SCHAL"),("КЛЕТЧАТЫЙ ШАРФ. ИНСПЕКТОР ВЫЧЕРКНУЛ СТАНЦИЮ ИЗ ОФИЦИАЛЬНОГО ПЛАНА.","KAROSCHAL. DIE INSPEKTORIN STRICH DIE STATION AUS DEM PLAN."))]),
(("ТОННЕЛЬ","TRANSFERTUNNEL"),"03:04",[
(("СЛЕДЫ","SPUREN"),("03:04. ЭКИПАЖ ПЕРЕШЁЛ С ЛОДКИ НА СКРЫТУЮ СТАНЦИЮ LANTERN.","03:04. DIE CREW WECHSELTE VOM BOOT ZUR GEHEIMSTATION LANTERN.")),
(("ШЛЮЗ","SCHLEUSE"),("ОДИН ВОДОЛАЗ ОТРЕЗАН ДВЕРЬЮ. ОСТАЛЬНЫЕ ПРОШЛИ ДАЛЬШЕ.","EIN TAUCHER IST DURCH DIE TÜR ISOLIERT. DIE ANDEREN GINGEN WEITER.")),
(("ПЕРЕХОД","TRANSFER"),("ПЕРЕХОД БЫЛ ПОСЛЕ СБОЯ И ДО УХОДА СПАСАТЕЛЬНОГО МОДУЛЯ.","TRANSFER NACH DEM AUSFALL, VOR DEM START DES RETTUNGSMODULS."))]),
(("ОБСЕРВАТОРИЯ","OBSERVATORIUM"),"03:06",[
(("ШАРФ","SCHAL"),("КЛЕТЧАТЫЙ ШАРФ И СВЯЗКА КЛЮЧЕЙ. ЗНАК ИНСПЕКТОРА.","KAROSCHAL UND SCHLÜSSELBUND. MERKMALE DER INSPEKTORIN.")),
(("КЛЮЧИ","SCHLÜSSEL"),("ИНСПЕКТОРА ЗАДЕРЖАЛИ ЗА ПОДДЕЛКУ СПИСКОВ. ОНА НЕ УШЛА С МОДУЛЕМ.","INSPEKTORIN WEGEN GEFÄLSCHTER LISTEN FESTGEHALTEN. NICHT IM MODUL.")),
(("ОКНО","FENSTER"),("LANTERN СУЩЕСТВУЕТ. СТАНЦИЮ СКРЫЛИ ИЗ ОФИЦИАЛЬНОЙ ИСТОРИИ.","LANTERN EXISTIERT. DIE STATION WURDE AUS DER OFFIZIELLEN AKTE VERBORGEN."))]),
(("ОПЕРАТОРСКАЯ","LEITSTELLE"),"03:11",[
(("ЖЕТОН E09","MARKE E09"),("БАЗА: ЭЛИАС НОРД, ОПЕРАТОР E09. ЕГО НЕТ В СПИСКЕ ЛОДКИ.","STATION: ELIAS NORD, OPERATOR E09. NICHT IN DER BOOTSCREW.")),
(("ТЕЛЕФОН","TELEFON"),("ОПЕРАТОР СОБИРАЕТСЯ ПЕРЕДАТЬ СИГНАЛ С БАЗЫ, НЕ С ЛОДКИ.","DER OPERATOR WILL VON DER STATION AUS FUNKEN, NICHT VOM BOOT.")),
(("ЧАСЫ","UHR"),("03:11. ПЕРВЫЙ МОДУЛЬ УЖЕ ОТОШЁЛ. КАПИТАН ОСТАЛСЯ НА БАЗЕ.","03:11. DAS ERSTE MODUL IST WEG. KAPITÄN BLIEB AUF DER STATION."))]),
(("ПОСЛЕ СИГНАЛА","LEITSTELLE DANACH"),"03:18",[
(("МИКРОФОН","MIKROFON"),("ЭХО СТАНЦИИ ПОДТВЕРЖДАЕТ: ПОСЛЕДНИЙ СИГНАЛ УШЁЛ ИЗ LANTERN.","STATIONSECHO BESTÄTIGT: DER LETZTE FUNK KAM VON LANTERN.")),
(("СТОЛ","TISCH"),("ОПЕРАТОР УШЁЛ ИЗ РУБКИ ПОСЛЕ ПЕРЕДАЧИ. ЖУРНАЛ ОСТАВЛЕН.","OPERATOR VERLIESS NACH DER MELDUNG DEN RAUM. LOGBUCH BLIEB.")),
(("ЧАСЫ","UHR"),("03:18. NEREUS-9 УШЛА ПУСТОЙ ПО АВАРИЙНОЙ ПРОГРАММЕ.","03:18. NEREUS-9 VERLIESS DIE STATION LEER IM NOTPROGRAMM."))]),
(("ЛАБОРАТОРИЯ","LABOR"),"03:08",[
(("БЛОКНОТ","NOTIZBLOCK"),("СПИРАЛЬНЫЙ БЛОКНОТ С ИСХОДНЫМИ ДАННЫМИ. ПОЛЕВОЙ УЧЁНЫЙ.","SPIRALBLOCK MIT ORIGINALDATEN. EINE FORSCHERIN.")),
(("ОБРАЗЦЫ","PROBEN"),("ОБРАЗЦЫ МИНЕРАЛОВ. УЧЁНАЯ ВЫНЕСЛА НАСТОЯЩИЙ АРХИВ СТАНЦИИ.","MINERALPROBEN. DIE FORSCHERIN RETTETE DAS ECHTE STATIONSARCHIV.")),
(("ЗАПИСЬ","EINTRAG"),("АРХИВ ДОКАЗЫВАЕТ, ЧТО LANTERN СКРЫВАЛИ. ЭВА ВЗЯЛА ЕГО В МОДУЛЬ.","ARCHIV BEWEIST DIE VERTUSCHUNG VON LANTERN. EVA NAHM ES INS MODUL."))]),
(("ЗАТОПЛЕННЫЙ ОТСЕК","NASSER GANG"),"03:09",[
(("ЗНАК","ABZEICHEN"),("ДВА СКРЕЩЁННЫХ КЛЮЧА НА КУРТКЕ. ТОТ ЖЕ ИНЖЕНЕР, ЧТО НА ЛОДКЕ.","ZWEI GEKREUZTE SCHLÜSSEL. DERSELBE INGENIEUR WIE AUF DEM BOOT.")),
(("ПАДЕНИЕ","STURZ"),("ОБОРУДОВАНИЕ ОПРОКИНУЛОСЬ. ИНЖЕНЕР РАНЕН, НО ЖИВ.","ANLAGE KIPPTE UM. INGENIEUR VERLETZT, ABER AM LEBEN.")),
(("ПОТОК","WASSER"),("МЕДИК УВЁЛ РАНЕНОГО К СПАСАТЕЛЬНОМУ МОДУЛЮ.","DIE ÄRZTIN BRACHTE DEN VERLETZTEN ZUM RETTUNGSMODUL."))]),
(("СПАСМОДУЛЬ","RETTUNGSMODUL"),"03:10",[
(("МЕДИК","ÄRZTIN"),("МЕДИК ВЕДЁТ ЭВАКУАЦИЮ. ОНА ПОМОГЛА РАНЕНОМУ И УЧЁНОЙ.","DIE ÄRZTIN LEITET DIE EVAKUIERUNG VON VERLETZTEM UND FORSCHERIN.")),
(("ПАССАЖИРЫ","PASSAGIERE"),("МОДУЛЬ ОТОШЁЛ В 03:10. ШТУРМАН УЖЕ ВНУТРИ; ИНЖЕНЕР РАНЕН.","MODUL STARTETE UM 03:10. NAVIGATORIN AN BORD; INGENIEUR VERLETZT.")),
(("АРХИВ","ARCHIV"),("ЭВА ВЫНЕСЛА АРХИВ. МОДУЛЬ УШЁЛ ДО ПОСЛЕДНЕГО РАДИОСИГНАЛА.","EVA RETTETE DAS ARCHIV. MODUL STARTETE VOR DEM LETZTEN FUNK."))]),
(("ПОСЛЕДНИЙ СИГНАЛ","LETZTER FUNK"),"03:17",[
(("ЖЕТОН","MARKE"),("СВЕТЛАЯ ПОВЯЗКА И E09. ТОТ ЖЕ ОПЕРАТОР, ЧТО В РУБКЕ LANTERN.","HELLE ARMBINDE UND E09. DERSELBE OPERATOR WIE IN LANTERN.")),
(("МИКРОФОН","MIKROFON"),("03:17. E09 ПЕРЕДАЛ ПОСЛЕДНИЙ СИГНАЛ ИЗ БАЗЫ. ОН НЕ ЧЛЕН ЭКИПАЖА.","03:17. E09 SENDETE DEN LETZTEN FUNK VON DER STATION. KEIN CREWMITGLIED.")),
(("ЧАСЫ","UHR"),("АВАРИЙНЫЙ АРХИВ: СБОЙ, ПЕРЕХОД, УХОД МОДУЛЯ, СИГНАЛ. ЛОДКА ПУСТА.","NOTARCHIV: AUSFALL, TRANSFER, MODULSTART, FUNK. BOOT LEER."))])]
# profile crops: source index, logical x/y, crop w/h at 540x960.
profiles=[[2,82,96,185,225],[3,80,89,190,224],[4,88,72,185,225],[0,70,88,205,228],[12,94,91,180,220],[5,89,94,185,225],[9,34,72,185,225],[6,60,66,195,225],[15,90,83,195,225]]
def q(s):return json.dumps(s,ensure_ascii=False)
p=B/'firmware/Abyss/Story.h'
with p.open('w') as f:
 f.write('#pragma once\n#include <stdint.h>\nstruct Crew {const char* name;const char* role;const char* bio;};\nstruct Clue {uint8_t x,y;const char* label;const char* note;};\nstruct Scene {const char* title;const char* time;const char* tag;Clue c[3];};\n')
 for lang,suf in [(0,'RU'),(1,'DE')]:
  f.write('static const Crew crew'+suf+'[9]={\n')
  for person in crew:f.write('{'+','.join(map(q,person[lang]))+'},\n')
  f.write('};\nstatic const char* fates'+suf+'[9]={'+','.join(map(q,fates[lang]))+'};\n')
  f.write('static const char* events'+suf+'[4]={'+','.join(map(q,events[lang]))+'};\n')
  f.write('static const Scene story'+suf+'[16]={\n')
  for j,(title,time,cl) in enumerate(S):
   tag=(('ФИГУРА ' if lang==0 else 'PERSON ')+chr(65+caseScenes.index(j))) if j in caseScenes else ('КОНТЕКСТ' if lang==0 else 'KONTEXT')
   f.write('{'+q(title[lang])+','+q(time)+','+q(tag)+',{\n')
   for k,(label,note) in enumerate(cl):
    x,y=clues[j][k];f.write('{'+str(x)+','+str(y)+','+q(label[lang])+','+q(note[lang])+'},\n')
   f.write('}},\n')
  f.write('};\n')
 f.write('static const uint8_t chronology[16]={0,3,2,5,7,4,6,8,9,12,13,14,10,1,15,11};\n')
 f.write('static const uint8_t caseScenes[9]={'+','.join(map(str,caseScenes))+'};\n')
(B/'assets/hotspots.json').write_text(json.dumps({'clues':clues,'profiles':profiles},indent=2))
