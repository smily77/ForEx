// Airport Database mit Timezone-Informationen – ForEx_2_2_1
// Gespeichert im PROGMEM um RAM zu sparen
//
// *** GENERIERT von tools/airportgen/gen_airports.py – nicht von Hand ändern. ***
// Änderungen gehören in tools/airportgen/manual.toml, danach neu erzeugen.
// Stand 2026-12-23, tzdata 2026.2, geprüfte Jahre 2027–2036.
// Daten: OurAirports (Public Domain), Rangfolge nach Linienverbindungen aus
// OpenFlights routes.dat (ODbL), Zeitzonen per timezonefinder/tz-Datenbank.
// Aufgenommen sind nur Zonen, deren Sommerzeit tagesgenau einem Typ 0–4
// entspricht; Ausnahmen sind im Kommentar als ANGENÄHERT markiert.

#ifndef AIRPORT_DATABASE_H
#define AIRPORT_DATABASE_H

// DST Typen:
// 0 = Kein DST
// 1 = EU DST (letzter Sonntag März bis letzter Sonntag Oktober)
// 2 = US DST (zweiter Sonntag März bis erster Sonntag November)
// 3 = AU DST (erster Sonntag Oktober bis erster Sonntag April)
// 4 = NZ DST (letzter Sonntag September bis erster Sonntag April)

struct AirportTimezone {
  char code[4];            // 3-Buchstaben IATA Code
  int stdOffset;           // Standard UTC offset in Sekunden
  int dstOffset;           // DST UTC offset in Sekunden
  byte dstType;            // DST Typ (siehe oben)
};

// 450 Flughäfen, nach Region und Land sortiert
const AirportTimezone AIRPORT_DATABASE[] PROGMEM = {
  // Europa
  {"TIA", 3600, 7200, 1},         // Rinas, Albania
  {"SZG", 3600, 7200, 1},         // Salzburg, Austria
  {"VIE", 3600, 7200, 1},         // Vienna, Austria
  {"MSQ", 10800, 10800, 0},       // Minsk, Belarus
  {"BRU", 3600, 7200, 1},         // Zaventem, Belgium
  {"CRL", 3600, 7200, 1},         // Charleroi, Belgium
  {"SOF", 7200, 10800, 1},        // Sofia, Bulgaria
  {"DBV", 3600, 7200, 1},         // Dubrovnik, Croatia
  {"SPU", 3600, 7200, 1},         // Split, Croatia
  {"ZAG", 3600, 7200, 1},         // Velika Gorica, Croatia
  {"PRG", 3600, 7200, 1},         // Prague, Czech Republic
  {"BLL", 3600, 7200, 1},         // Billund, Denmark
  {"CPH", 3600, 7200, 1},         // Copenhagen, Denmark
  {"TLL", 7200, 10800, 1},        // Tallinn, Estonia
  {"HEL", 7200, 10800, 1},        // Helsinki (Vantaa), Finland
  {"BIA", 3600, 7200, 1},         // Bastia, France
  {"BOD", 3600, 7200, 1},         // Bordeaux, France
  {"BSL", 3600, 7200, 1},         // Bâle / Mulhouse, France
  {"BVA", 3600, 7200, 1},         // Beauvais, France
  {"CDG", 3600, 7200, 1},         // Paris (Roissy-en-France, Val-d'Oise), France
  {"LIL", 3600, 7200, 1},         // Lesquin, France
  {"LYS", 3600, 7200, 1},         // Colombier-Saugnieu, Rhône, France
  {"MRS", 3600, 7200, 1},         // Marignane, Bouches-du-Rhône, France
  {"NCE", 3600, 7200, 1},         // Nice, Alpes-Maritimes, France
  {"NTE", 3600, 7200, 1},         // Nantes, France
  {"ORY", 3600, 7200, 1},         // Paris (Orly, Val-de-Marne), France
  {"SXB", 3600, 7200, 1},         // Strasbourg, France
  {"TLS", 3600, 7200, 1},         // Toulouse/Blagnac, France
  {"BER", 3600, 7200, 1},         // Berlin, Germany
  {"BRE", 3600, 7200, 1},         // Bremen, Germany
  {"CGN", 3600, 7200, 1},         // Köln (Cologne), Germany
  {"DTM", 3600, 7200, 1},         // Dortmund, Germany
  {"DUS", 3600, 7200, 1},         // Düsseldorf, Germany
  {"FRA", 3600, 7200, 1},         // Frankfurt am Main, Germany
  {"HAJ", 3600, 7200, 1},         // Hannover, Germany
  {"HAM", 3600, 7200, 1},         // Hamburg, Germany
  {"HHN", 3600, 7200, 1},         // Frankfurt am Main (Lautzenhausen), Germany
  {"LEJ", 3600, 7200, 1},         // Schkeuditz, Germany
  {"MUC", 3600, 7200, 1},         // Munich, Germany
  {"NRN", 3600, 7200, 1},         // Weeze, Germany
  {"NUE", 3600, 7200, 1},         // Nuremberg, Germany
  {"STR", 3600, 7200, 1},         // Stuttgart, Germany
  {"ATH", 7200, 10800, 1},        // Spata-Artemida, Greece
  {"CFU", 7200, 10800, 1},        // Kerkyra (Corfu), Greece
  {"CHQ", 7200, 10800, 1},        // Souda, Greece
  {"HER", 7200, 10800, 1},        // Heraklion, Greece
  {"SKG", 7200, 10800, 1},        // Thessaloniki, Greece
  {"BUD", 3600, 7200, 1},         // Budapest, Hungary
  {"KEF", 0, 0, 0},               // Reykjavík, Iceland
  {"DUB", 0, 3600, 1},            // Dublin, Ireland
  {"ORK", 0, 3600, 1},            // Cork, Ireland
  {"BGY", 3600, 7200, 1},         // Orio al Serio (BG), Italy
  {"BLQ", 3600, 7200, 1},         // Bologna, Italy
  {"BRI", 3600, 7200, 1},         // Bari, Italy
  {"CAG", 3600, 7200, 1},         // Cagliari, Italy
  {"CIA", 3600, 7200, 1},         // Rome, Italy
  {"CTA", 3600, 7200, 1},         // Catania, Italy
  {"FCO", 3600, 7200, 1},         // Rome, Italy
  {"FLR", 3600, 7200, 1},         // Firenze (FI), Italy
  {"LIN", 3600, 7200, 1},         // Segrate (MI), Italy
  {"MXP", 3600, 7200, 1},         // Ferno (VA), Italy
  {"NAP", 3600, 7200, 1},         // Napoli, Italy
  {"OLB", 3600, 7200, 1},         // Olbia (SS), Italy
  {"PMO", 3600, 7200, 1},         // Palermo, Italy
  {"PSA", 3600, 7200, 1},         // Pisa (PI), Italy
  {"TRN", 3600, 7200, 1},         // Caselle Torinese (TO), Italy
  {"TSF", 3600, 7200, 1},         // Treviso (TV), Italy
  {"VCE", 3600, 7200, 1},         // Venezia (VE), Italy
  {"VRN", 3600, 7200, 1},         // Caselle (VR), Italy
  {"RIX", 7200, 10800, 1},        // Riga, Latvia
  {"VNO", 7200, 10800, 1},        // Vilnius, Lithuania
  {"LUX", 3600, 7200, 1},         // Luxembourg, Luxembourg
  {"MLA", 3600, 7200, 1},         // Valletta, Malta
  {"AMS", 3600, 7200, 1},         // Amsterdam, Netherlands
  {"EIN", 3600, 7200, 1},         // Eindhoven, Netherlands
  {"RTM", 3600, 7200, 1},         // Rotterdam, Netherlands
  {"BGO", 3600, 7200, 1},         // Bergen, Norway
  {"OSL", 3600, 7200, 1},         // Oslo (Gardermoen), Norway
  {"SVG", 3600, 7200, 1},         // Stavanger, Norway
  {"TRD", 3600, 7200, 1},         // Trondheim, Norway
  {"TRF", 3600, 7200, 1},         // Sandefjord(Torp), Norway
  {"GDN", 3600, 7200, 1},         // Gdańsk, Poland
  {"KRK", 3600, 7200, 1},         // Balice, Poland
  {"WAW", 3600, 7200, 1},         // Warsaw, Poland
  {"WRO", 3600, 7200, 1},         // Wrocław, Poland
  {"FAO", 0, 3600, 1},            // Faro, Portugal
  {"FNC", 0, 3600, 1},            // Funchal, Portugal
  {"LIS", 0, 3600, 1},            // Lisbon, Portugal
  {"OPO", 0, 3600, 1},            // Porto, Portugal
  {"OTP", 7200, 10800, 1},        // Otopeni, Romania
  {"DME", 10800, 10800, 0},       // Moscow, Russia
  {"KRR", 10800, 10800, 0},       // Krasnodar, Russia
  {"LED", 10800, 10800, 0},       // St. Petersburg, Russia
  {"OVB", 25200, 25200, 0},       // Novosibirsk, Russia
  {"SVO", 10800, 10800, 0},       // Moscow, Russia
  {"VKO", 10800, 10800, 0},       // Moscow, Russia
  {"BEG", 3600, 7200, 1},         // Belgrade, Serbia
  {"LJU", 3600, 7200, 1},         // Zgornji Brnik, Slovenia
  {"AGP", 3600, 7200, 1},         // Málaga, Spain
  {"ALC", 3600, 7200, 1},         // Alicante, Spain
  {"BCN", 3600, 7200, 1},         // Barcelona, Spain
  {"BIO", 3600, 7200, 1},         // Bilbao, Spain
  {"GRO", 3600, 7200, 1},         // Girona, Spain
  {"IBZ", 3600, 7200, 1},         // Ibiza (Eivissa), Spain
  {"MAD", 3600, 7200, 1},         // Madrid, Spain
  {"MAH", 3600, 7200, 1},         // Mahón (Maó), Spain
  {"PMI", 3600, 7200, 1},         // Palma de Mallorca, Spain
  {"SCQ", 3600, 7200, 1},         // Santiago de Compostela, Spain
  {"SVQ", 3600, 7200, 1},         // Seville, Spain
  {"VLC", 3600, 7200, 1},         // Valencia, Spain
  {"ARN", 3600, 7200, 1},         // Stockholm, Sweden
  {"GOT", 3600, 7200, 1},         // Göteborg, Sweden
  {"NYO", 3600, 7200, 1},         // Nyköping, Sweden
  {"GVA", 3600, 7200, 1},         // Geneva, Switzerland
  {"ZRH", 3600, 7200, 1},         // Zurich, Switzerland
  {"IST", 10800, 10800, 0},       // Istanbul, Turkey
  {"KBP", 7200, 10800, 1},        // Boryspil, Ukraine
  {"ABZ", 0, 3600, 1},            // Aberdeen, United Kingdom
  {"BFS", 0, 3600, 1},            // Belfast, United Kingdom
  {"BHX", 0, 3600, 1},            // Birmingham, West Midlands, United Kingdom
  {"BRS", 0, 3600, 1},            // Bristol, United Kingdom
  {"CWL", 0, 3600, 1},            // Cardiff, United Kingdom
  {"EDI", 0, 3600, 1},            // Ingliston, Edinburgh, United Kingdom
  {"EMA", 0, 3600, 1},            // Nottingham, Leicestershire, United Kingdom
  {"GLA", 0, 3600, 1},            // Glasgow, United Kingdom
  {"LBA", 0, 3600, 1},            // Leeds, West Yorkshire, United Kingdom
  {"LGW", 0, 3600, 1},            // London, United Kingdom
  {"LHR", 0, 3600, 1},            // London, United Kingdom
  {"LPL", 0, 3600, 1},            // Liverpool, United Kingdom
  {"LTN", 0, 3600, 1},            // Luton, Luton, United Kingdom
  {"MAN", 0, 3600, 1},            // Manchester, Greater Manchester, United Kingdom
  {"NCL", 0, 3600, 1},            // Newcastle upon Tyne, Tyne and Wear, United Kingdom
  {"STN", 0, 3600, 1},            // London, Essex, United Kingdom

  // Asien & Naher Osten
  {"EVN", 14400, 14400, 0},       // Yerevan, Armenia
  {"GYD", 14400, 14400, 0},       // Baku, Azerbaijan
  {"BAH", 10800, 10800, 0},       // Manama, Bahrain
  {"DAC", 21600, 21600, 0},       // Dhaka, Bangladesh
  {"BAV", 28800, 28800, 0},       // Baotou, China
  {"CAN", 28800, 28800, 0},       // Guangzhou (Huadu), China
  {"CGO", 28800, 28800, 0},       // Zhengzhou, China
  {"CGQ", 28800, 28800, 0},       // Changchun, China
  {"CKG", 28800, 28800, 0},       // Chongqing, China
  {"CSX", 28800, 28800, 0},       // Changsha (Changsha), China
  {"CTU", 28800, 28800, 0},       // Chengdu (Shuangliu), China
  {"DLC", 28800, 28800, 0},       // Dalian (Ganjingzi), China
  {"FOC", 28800, 28800, 0},       // Fuzhou (Changle), China
  {"HAK", 28800, 28800, 0},       // Haikou (Meilan), China
  {"HET", 28800, 28800, 0},       // Hohhot, China
  {"HFE", 28800, 28800, 0},       // Hefei, China
  {"HGH", 28800, 28800, 0},       // Hangzhou, China
  {"HRB", 28800, 28800, 0},       // Harbin, China
  {"INC", 28800, 28800, 0},       // Yinchuan, China
  {"JJN", 28800, 28800, 0},       // Quanzhou, China
  {"KHN", 28800, 28800, 0},       // Nanchang, China
  {"KMG", 28800, 28800, 0},       // Kunming, China
  {"KWE", 28800, 28800, 0},       // Guiyang (Nanming), China
  {"KWL", 28800, 28800, 0},       // Guilin (Lingui), China
  {"LHW", 28800, 28800, 0},       // Lanzhou (Yongdeng), China
  {"LJG", 28800, 28800, 0},       // Lijiang, China
  {"LXA", 28800, 28800, 0},       // Shannan (Gonggar), China
  {"NGB", 28800, 28800, 0},       // Ningbo, China
  {"NKG", 28800, 28800, 0},       // Nanjing, China
  {"NNG", 28800, 28800, 0},       // Nanning (Jiangnan), China
  {"PEK", 28800, 28800, 0},       // Beijing, China
  {"PVG", 28800, 28800, 0},       // Shanghai (Pudong), China
  {"SHA", 28800, 28800, 0},       // Shanghai (Minhang), China
  {"SHE", 28800, 28800, 0},       // Shenyang, China
  {"SJW", 28800, 28800, 0},       // Shijiazhuang, China
  {"SWA", 28800, 28800, 0},       // Jieyang (Rongcheng), China
  {"SYX", 28800, 28800, 0},       // Sanya (Tianya), China
  {"SZX", 28800, 28800, 0},       // Shenzhen, China
  {"TAO", 28800, 28800, 0},       // Qingdao (Jiaozhou), China
  {"TNA", 28800, 28800, 0},       // Jinan (Licheng), China
  {"TSN", 28800, 28800, 0},       // Tianjin, China
  {"TYN", 28800, 28800, 0},       // Taiyuan, China
  {"URC", 21600, 21600, 0},       // Ürümqi, China
  {"WNZ", 28800, 28800, 0},       // Wenzhou (Longwan), China
  {"WUH", 28800, 28800, 0},       // Wuhan (Huangpi), China
  {"WUX", 28800, 28800, 0},       // Wuxi, China
  {"XIY", 28800, 28800, 0},       // Xi'an, China
  {"XMN", 28800, 28800, 0},       // Xiamen, China
  {"XNN", 28800, 28800, 0},       // Haidong (Huzhu Tu Autonomous County), China
  {"YNT", 28800, 28800, 0},       // Yantai, China
  {"ZUH", 28800, 28800, 0},       // Zhuhai (Jinwan), China
  {"LCA", 7200, 10800, 1},        // Larnaca, Cyprus
  {"PFO", 7200, 10800, 1},        // Paphos, Cyprus
  {"TBS", 14400, 14400, 0},       // Tbilisi, Georgia
  {"KGS", 7200, 10800, 1},        // Kos Island, Greece
  {"RHO", 7200, 10800, 1},        // Rhodes, Greece
  {"HKG", 28800, 28800, 0},       // Hong Kong, Hong Kong
  {"AMD", 19800, 19800, 0},       // Ahmedabad, India
  {"BLR", 19800, 19800, 0},       // Bengaluru, India
  {"BOM", 19800, 19800, 0},       // Mumbai, India
  {"CCJ", 19800, 19800, 0},       // Calicut, India
  {"CCU", 19800, 19800, 0},       // Kolkata, India
  {"COK", 19800, 19800, 0},       // Kochi, India
  {"DEL", 19800, 19800, 0},       // New Delhi, India
  {"GAU", 19800, 19800, 0},       // Guwahati, India
  {"GOI", 19800, 19800, 0},       // Vasco da Gama, India
  {"HYD", 19800, 19800, 0},       // Hyderabad, India
  {"MAA", 19800, 19800, 0},       // Chennai, India
  {"PNQ", 19800, 19800, 0},       // Pune, India
  {"TRV", 19800, 19800, 0},       // Thiruvananthapuram, India
  {"BPN", 28800, 28800, 0},       // Balikpapan, Indonesia
  {"CGK", 25200, 25200, 0},       // Jakarta, Indonesia
  {"DPS", 28800, 28800, 0},       // Kuta, Badung, Indonesia
  {"SUB", 25200, 25200, 0},       // Surabaya, Indonesia
  {"UPG", 28800, 28800, 0},       // Makassar, Indonesia
  {"IKA", 12600, 12600, 0},       // Tehran, Iran
  {"MHD", 12600, 12600, 0},       // Mashhad, Iran
  {"SYZ", 12600, 12600, 0},       // Shiraz, Iran
  {"THR", 12600, 12600, 0},       // Tehran, Iran
  {"EBL", 10800, 10800, 0},       // Arbil, Iraq
  {"TLV", 7200, 10800, 1},        // Tel Aviv, Israel – ANGENÄHERT, ~2 Tage/Jahr falsch (Asia/Jerusalem)
  {"CTS", 32400, 32400, 0},       // Sapporo, Japan
  {"FUK", 32400, 32400, 0},       // Fukuoka, Japan
  {"HND", 32400, 32400, 0},       // Tokyo, Japan
  {"ITM", 32400, 32400, 0},       // Osaka, Japan
  {"KIX", 32400, 32400, 0},       // Osaka, Japan
  {"NGO", 32400, 32400, 0},       // Tokoname, Japan
  {"NRT", 32400, 32400, 0},       // Narita, Japan
  {"OKA", 32400, 32400, 0},       // Naha, Japan
  {"SDJ", 32400, 32400, 0},       // Natori, Japan
  {"AMM", 10800, 10800, 0},       // Amman, Jordan
  {"ALA", 18000, 18000, 0},       // Almaty, Kazakhstan
  {"KWI", 10800, 10800, 0},       // Kuwait City, Kuwait
  {"OSS", 21600, 21600, 0},       // Osh, Kyrgyzstan
  {"MFM", 28800, 28800, 0},       // Nossa Senhora do Carmo, Macau
  {"BKI", 28800, 28800, 0},       // Kota Kinabalu, Malaysia
  {"KUL", 28800, 28800, 0},       // Sepang, Malaysia
  {"PEN", 28800, 28800, 0},       // Penang, Malaysia
  {"MLE", 18000, 18000, 0},       // Malé, Maldives
  {"RGN", 23400, 23400, 0},       // Yangon, Myanmar
  {"KTM", 20700, 20700, 0},       // Kathmandu, Nepal
  {"MCT", 14400, 14400, 0},       // Muscat/Seeb, Oman
  {"ISB", 18000, 18000, 0},       // Attock, Pakistan
  {"KHI", 18000, 18000, 0},       // Karachi, Pakistan
  {"LHE", 18000, 18000, 0},       // Lahore, Pakistan
  {"PEW", 18000, 18000, 0},       // Peshawar, Pakistan
  {"CEB", 28800, 28800, 0},       // Cebu City/Lapu-Lapu City, Philippines
  {"MNL", 28800, 28800, 0},       // Manila (Pasay), Philippines
  {"DOH", 10800, 10800, 0},       // Doha, Qatar
  {"IKT", 28800, 28800, 0},       // Irkutsk, Russia
  {"KJA", 25200, 25200, 0},       // Krasnoyarsk, Russia
  {"SVX", 18000, 18000, 0},       // Yekaterinburg, Russia
  {"YKS", 32400, 32400, 0},       // Yakutsk, Russia
  {"DMM", 10800, 10800, 0},       // Ad Dammam, Saudi Arabia
  {"JED", 10800, 10800, 0},       // Jeddah, Saudi Arabia
  {"MED", 10800, 10800, 0},       // Medina, Saudi Arabia
  {"RUH", 10800, 10800, 0},       // Riyadh, Saudi Arabia
  {"SIN", 28800, 28800, 0},       // Singapore, Singapore
  {"CJU", 32400, 32400, 0},       // Jeju City, South Korea
  {"GMP", 32400, 32400, 0},       // Seoul, South Korea
  {"ICN", 32400, 32400, 0},       // Seoul, South Korea
  {"PUS", 32400, 32400, 0},       // Busan, South Korea
  {"CMB", 19800, 19800, 0},       // Colombo, Sri Lanka
  {"KHH", 28800, 28800, 0},       // Kaohsiung (Xiaogang), Taiwan
  {"RMQ", 28800, 28800, 0},       // Taichung (Qingshui), Taiwan
  {"TPE", 28800, 28800, 0},       // Taoyuan, Taiwan
  {"TSA", 28800, 28800, 0},       // Taipei (Songshan), Taiwan
  {"DYU", 18000, 18000, 0},       // Dushanbe, Tajikistan
  {"LBD", 18000, 18000, 0},       // Khujand, Tajikistan
  {"BKK", 25200, 25200, 0},       // Bangkok, Thailand
  {"CNX", 25200, 25200, 0},       // Chiang Mai, Thailand
  {"DMK", 25200, 25200, 0},       // Bangkok, Thailand
  {"HKT", 25200, 25200, 0},       // Phuket, Thailand
  {"ADB", 10800, 10800, 0},       // Gaziemir, Turkey
  {"AYT", 10800, 10800, 0},       // Antalya, Turkey
  {"BJV", 10800, 10800, 0},       // Bodrum, Turkey
  {"DLM", 10800, 10800, 0},       // Dalaman, Turkey
  {"ESB", 10800, 10800, 0},       // Ankara, Turkey
  {"SAW", 10800, 10800, 0},       // Pendik, Istanbul, Turkey
  {"AUH", 14400, 14400, 0},       // Abu Dhabi, United Arab Emirates
  {"DWC", 14400, 14400, 0},       // Dubai(Jebel Ali), United Arab Emirates
  {"DXB", 14400, 14400, 0},       // Dubai, United Arab Emirates
  {"SHJ", 14400, 14400, 0},       // Sharjah, United Arab Emirates
  {"TAS", 18000, 18000, 0},       // Tashkent, Uzbekistan
  {"DAD", 25200, 25200, 0},       // Da Nang, Vietnam
  {"HAN", 25200, 25200, 0},       // Hanoi (Soc Son), Vietnam
  {"SGN", 25200, 25200, 0},       // Ho Chi Minh City, Vietnam
  {"SAH", 10800, 10800, 0},       // Sanaa, Yemen

  // Australien & Ozeanien
  {"ADL", 34200, 37800, 3},       // Adelaide, Australia
  {"BNE", 36000, 36000, 0},       // Brisbane, Australia
  {"CNS", 36000, 36000, 0},       // Cairns, Australia
  {"DRW", 34200, 34200, 0},       // Darwin, Australia
  {"MEL", 36000, 39600, 3},       // Melbourne, Australia
  {"PER", 28800, 28800, 0},       // Perth, Australia
  {"SYD", 36000, 39600, 3},       // Sydney (Mascot), Australia
  {"NAN", 43200, 43200, 0},       // Nadi, Fiji
  {"PPT", -36000, -36000, 0},     // Papeete, French Polynesia
  {"GUM", 36000, 36000, 0},       // Hagåtña, Guam
  {"AKL", 43200, 46800, 4},       // Auckland, New Zealand
  {"CHC", 43200, 46800, 4},       // Christchurch, New Zealand
  {"WLG", 43200, 46800, 4},       // Wellington, New Zealand
  {"POM", 36000, 36000, 0},       // Port Moresby, Papua New Guinea
  {"HNL", -36000, -36000, 0},     // Honolulu, Oahu, United States
  {"OGG", -36000, -36000, 0},     // Kahului, United States

  // Nord- & Mittelamerika
  {"ANU", -14400, -14400, 0},     // Osbourn, Antigua and Barbuda
  {"AUA", -14400, -14400, 0},     // Oranjestad, Aruba
  {"NAS", -18000, -14400, 2},     // Nassau, Bahamas
  {"YEG", -25200, -21600, 2},     // Edmonton, Canada
  {"YHZ", -14400, -10800, 2},     // Halifax, Canada
  {"YOW", -18000, -14400, 2},     // Ottawa, Canada
  {"YUL", -18000, -14400, 2},     // Montréal, Canada
  {"YVR", -25200, -25200, 0},     // Vancouver, Canada
  {"YWG", -21600, -18000, 2},     // Winnipeg, Canada
  {"YYC", -25200, -21600, 2},     // Calgary, Canada
  {"YYZ", -18000, -14400, 2},     // Toronto, Canada
  {"SJO", -21600, -21600, 0},     // San José (Alajuela), Costa Rica
  {"CUR", -14400, -14400, 0},     // Willemstad, Curaçao
  {"PUJ", -14400, -14400, 0},     // Punta Cana, Dominican Republic
  {"SDQ", -14400, -14400, 0},     // Santo Domingo, Dominican Republic
  {"SAL", -21600, -21600, 0},     // San Salvador (San Luis Talpa), El Salvador
  {"PTP", -14400, -14400, 0},     // Pointe-à-Pitre, Guadeloupe
  {"GUA", -21600, -21600, 0},     // Guatemala City, Guatemala
  {"KIN", -18000, -18000, 0},     // Kingston, Jamaica
  {"MBJ", -18000, -18000, 0},     // Montego Bay, Jamaica
  {"CUN", -18000, -18000, 0},     // Cancún, Mexico
  {"GDL", -21600, -21600, 0},     // Guadalajara, Mexico
  {"MEX", -21600, -21600, 0},     // Mexico City, Mexico
  {"MTY", -21600, -21600, 0},     // Monterrey, Mexico
  {"PVR", -21600, -21600, 0},     // Puerto Vallarta, Mexico
  {"SJD", -25200, -25200, 0},     // San José del Cabo, Mexico
  {"TIJ", -28800, -25200, 2},     // Tijuana, Mexico
  {"PTY", -18000, -18000, 0},     // Tocumen, Panama
  {"SJU", -14400, -14400, 0},     // San Juan, Puerto Rico
  {"SXM", -14400, -14400, 0},     // Sint Maarten, Sint Maarten
  {"POS", -14400, -14400, 0},     // Port of Spain, Trinidad and Tobago
  {"PLS", -18000, -14400, 2},     // Providenciales, Turks and Caicos Islands
  {"STT", -14400, -14400, 0},     // Charlotte Amalie, U.S. Virgin Islands
  {"ABQ", -25200, -21600, 2},     // Albuquerque, United States
  {"ALB", -18000, -14400, 2},     // Albany, United States
  {"ANC", -32400, -28800, 2},     // Anchorage, United States
  {"ATL", -18000, -14400, 2},     // Atlanta, United States
  {"AUS", -21600, -18000, 2},     // Austin, United States
  {"BDL", -18000, -14400, 2},     // Hartford, United States
  {"BHM", -21600, -18000, 2},     // Birmingham, United States
  {"BNA", -21600, -18000, 2},     // Nashville, United States
  {"BOS", -18000, -14400, 2},     // Boston, United States
  {"BUF", -18000, -14400, 2},     // Buffalo, United States
  {"BWI", -18000, -14400, 2},     // Baltimore, United States
  {"CHS", -18000, -14400, 2},     // Charleston, United States
  {"CLE", -18000, -14400, 2},     // Cleveland, United States
  {"CLT", -18000, -14400, 2},     // Charlotte, United States
  {"CMH", -18000, -14400, 2},     // Columbus, United States
  {"CVG", -18000, -14400, 2},     // Cincinnati / Covington, United States
  {"DAL", -21600, -18000, 2},     // Dallas, United States
  {"DCA", -18000, -14400, 2},     // Washington, United States
  {"DEN", -25200, -21600, 2},     // Denver, United States
  {"DFW", -21600, -18000, 2},     // Dallas-Fort Worth, United States
  {"DTW", -18000, -14400, 2},     // Detroit, United States
  {"EWR", -18000, -14400, 2},     // Newark, United States
  {"FLL", -18000, -14400, 2},     // Fort Lauderdale, United States
  {"HOU", -21600, -18000, 2},     // Houston, United States
  {"IAD", -18000, -14400, 2},     // Dulles, United States
  {"IAH", -21600, -18000, 2},     // Houston, United States
  {"IND", -18000, -14400, 2},     // Indianapolis, United States
  {"JAX", -18000, -14400, 2},     // Jacksonville, United States
  {"JFK", -18000, -14400, 2},     // New York, United States
  {"LAS", -28800, -25200, 2},     // Las Vegas, United States
  {"LAX", -28800, -25200, 2},     // Los Angeles, United States
  {"LGA", -18000, -14400, 2},     // New York, United States
  {"MCI", -21600, -18000, 2},     // Kansas City, United States
  {"MCO", -18000, -14400, 2},     // Orlando, United States
  {"MDW", -21600, -18000, 2},     // Chicago, United States
  {"MEM", -21600, -18000, 2},     // Memphis, United States
  {"MIA", -18000, -14400, 2},     // Miami, United States
  {"MKE", -21600, -18000, 2},     // Milwaukee, United States
  {"MSP", -21600, -18000, 2},     // Minneapolis, United States
  {"MSY", -21600, -18000, 2},     // New Orleans, United States
  {"MYR", -18000, -14400, 2},     // Myrtle Beach, United States
  {"OAK", -28800, -25200, 2},     // Oakland, United States
  {"OKC", -21600, -18000, 2},     // Oklahoma City, United States
  {"OMA", -21600, -18000, 2},     // Omaha, United States
  {"ORD", -21600, -18000, 2},     // Chicago, United States
  {"ORF", -18000, -14400, 2},     // Norfolk, United States
  {"PDX", -28800, -25200, 2},     // Portland, United States
  {"PHL", -18000, -14400, 2},     // Philadelphia, United States
  {"PHX", -25200, -25200, 0},     // Phoenix, United States
  {"PIE", -18000, -14400, 2},     // Pinellas Park, United States
  {"PIT", -18000, -14400, 2},     // Pittsburgh, United States
  {"RDU", -18000, -14400, 2},     // Raleigh/Durham, United States
  {"RIC", -18000, -14400, 2},     // Richmond, United States
  {"ROC", -18000, -14400, 2},     // Rochester, United States
  {"RSW", -18000, -14400, 2},     // Fort Myers, United States
  {"SAN", -28800, -25200, 2},     // San Diego, United States
  {"SAT", -21600, -18000, 2},     // San Antonio, United States
  {"SDF", -18000, -14400, 2},     // Louisville, United States
  {"SEA", -28800, -25200, 2},     // Seattle, United States
  {"SFB", -18000, -14400, 2},     // Orlando, United States
  {"SFO", -28800, -25200, 2},     // San Francisco, United States
  {"SJC", -28800, -25200, 2},     // San Jose, United States
  {"SLC", -25200, -21600, 2},     // Salt Lake City, United States
  {"SMF", -28800, -25200, 2},     // Sacramento, United States
  {"SNA", -28800, -25200, 2},     // Santa Ana, United States
  {"STL", -21600, -18000, 2},     // St Louis, United States
  {"TPA", -18000, -14400, 2},     // Tampa, United States
  {"TUS", -25200, -25200, 0},     // Tucson, United States
  {"TYS", -18000, -14400, 2},     // Knoxville/Maryville, United States

  // Südamerika
  {"AEP", -10800, -10800, 0},     // Buenos Aires, Argentina
  {"EZE", -10800, -10800, 0},     // Buenos Aires (Ezeiza), Argentina
  {"BEL", -10800, -10800, 0},     // Belém, Brazil
  {"BSB", -10800, -10800, 0},     // Brasília, Brazil
  {"CGB", -14400, -14400, 0},     // Cuiabá, Brazil
  {"CGH", -10800, -10800, 0},     // São Paulo, Brazil
  {"CNF", -10800, -10800, 0},     // Belo Horizonte, Brazil
  {"CWB", -10800, -10800, 0},     // Curitiba, Brazil
  {"FOR", -10800, -10800, 0},     // Fortaleza, Brazil
  {"GIG", -10800, -10800, 0},     // Rio De Janeiro, Brazil
  {"GRU", -10800, -10800, 0},     // São Paulo, Brazil
  {"MAO", -14400, -14400, 0},     // Manaus, Brazil
  {"POA", -10800, -10800, 0},     // Porto Alegre, Brazil
  {"REC", -10800, -10800, 0},     // Recife, Brazil
  {"SDU", -10800, -10800, 0},     // Rio de Janeiro, Brazil
  {"SSA", -10800, -10800, 0},     // Salvador, Brazil
  {"VCP", -10800, -10800, 0},     // Campinas, Brazil
  {"SCL", -14400, -10800, 4},     // Santiago, Chile – ANGENÄHERT, ~24 Tage/Jahr falsch (America/Santiago)
  {"BOG", -18000, -18000, 0},     // Bogota, Colombia
  {"GYE", -18000, -18000, 0},     // Guayaquil, Ecuador
  {"UIO", -18000, -18000, 0},     // Quito, Ecuador
  {"LIM", -18000, -18000, 0},     // Lima, Peru
  {"CCS", -14400, -14400, 0},     // Maiquetía, Venezuela

  // Afrika
  {"ALG", 3600, 3600, 0},         // Algiers, Algeria
  {"ORN", 3600, 3600, 0},         // Es-Sénia, Algeria
  {"COO", 3600, 3600, 0},         // Cotonou, Benin
  {"OUA", 0, 0, 0},               // Ouagadougou, Burkina Faso
  {"DLA", 3600, 3600, 0},         // Douala, Cameroon
  {"ABJ", 0, 0, 0},               // Abidjan, Côte d'Ivoire
  {"CAI", 7200, 10800, 1},        // Cairo, Egypt – ANGENÄHERT, ~34 Tage/Jahr falsch (Africa/Cairo)
  {"ADD", 10800, 10800, 0},       // Addis Ababa, Ethiopia
  {"ACC", 0, 0, 0},               // Accra, Ghana
  {"NBO", 10800, 10800, 0},       // Nairobi, Kenya
  {"MRU", 14400, 14400, 0},       // Plaine Magnien, Mauritius
  {"CMN", 3600, 3600, 0},         // Casablanca, Morocco – ANGENÄHERT, ~42 Tage/Jahr falsch (Africa/Casablanca)
  {"ABV", 3600, 3600, 0},         // Abuja, Nigeria
  {"LOS", 3600, 3600, 0},         // Lagos, Nigeria
  {"KGL", 7200, 7200, 0},         // Kigali, Rwanda
  {"CPT", 7200, 7200, 0},         // Cape Town, South Africa
  {"JNB", 7200, 7200, 0},         // Johannesburg, South Africa
  {"ACE", 0, 3600, 1},            // San Bartolomé, Spain
  {"FUE", 0, 3600, 1},            // El Matorral, Spain
  {"LPA", 0, 3600, 1},            // Gran Canaria Island, Spain
  {"TFN", 0, 3600, 1},            // Tenerife, Spain
  {"TFS", 0, 3600, 1},            // Tenerife, Spain
  {"KRT", 7200, 7200, 0},         // Khartoum, Sudan
  {"DAR", 10800, 10800, 0},       // Dar es Salaam, Tanzania
  {"DJE", 3600, 3600, 0},         // Mellita, Tunisia
  {"TUN", 3600, 3600, 0},         // Tunis, Tunisia
  {"EBB", 10800, 10800, 0},       // Entebbe, Uganda
  {"LUN", 7200, 7200, 0},         // Lusaka, Zambia
};

const int AIRPORT_DATABASE_SIZE = sizeof(AIRPORT_DATABASE) / sizeof(AirportTimezone);

// ============================================================
// STÄDTEVERZEICHNIS für das Diktat "<Stadt> auf <Position>"
//
// Schlüssel sind normalisiert: Kleinbuchstaben, Akzente/Umlaute auf den
// Grundbuchstaben reduziert (ü→u, ã→a, é→e), Bindestriche als Leerzeichen,
// genau ein Leerzeichen zwischen Wörtern. Jeder Schlüssel kommt genau
// einmal vor (wird vom Host-Test geprüft) – es gibt also keine
// mehrdeutigen Namen. Der Code muss in AIRPORT_DATABASE stehen.
// Bei Städten mit mehreren Flughäfen steht hier der bevorzugte Code
// (z.B. Tokio → HND, New York → JFK); die übrigen bleiben per
// "TZ <Pos> <Code>" erreichbar.
// ============================================================
#define CITY_KEY_LEN 18
#if !defined(SMS_CITY_PARSER) || SMS_CITY_PARSER
struct CityAlias {
  char key[CITY_KEY_LEN];  // normalisierter Name, nullterminiert
  char code[4];            // bevorzugter IATA-Code
};

// 557 Namen, alphabetisch
const CityAlias CITY_ALIASES[] PROGMEM = {
  {"aberdeen", "ABZ"},
  {"abidjan", "ABJ"},
  {"abu dhabi", "AUH"},
  {"abuja", "ABV"},
  {"accra", "ACC"},
  {"ad dammam", "DMM"},
  {"addis ababa", "ADD"},
  {"addis abeba", "ADD"},
  {"adelaide", "ADL"},
  {"ahmedabad", "AMD"},
  {"albany", "ALB"},
  {"albuquerque", "ABQ"},
  {"algier", "ALG"},
  {"algiers", "ALG"},
  {"alicante", "ALC"},
  {"almaty", "ALA"},
  {"alpes maritimes", "NCE"},
  {"amman", "AMM"},
  {"amsterdam", "AMS"},
  {"anchorage", "ANC"},
  {"ankara", "ESB"},
  {"antalya", "AYT"},
  {"arbil", "EBL"},
  {"athen", "ATH"},
  {"athens", "ATH"},
  {"atlanta", "ATL"},
  {"attock", "ISB"},
  {"auckland", "AKL"},
  {"austin", "AUS"},
  {"badung", "DPS"},
  {"baku", "GYD"},
  {"bale", "BSL"},
  {"bali", "DPS"},
  {"balice", "KRK"},
  {"balikpapan", "BPN"},
  {"baltimore", "BWI"},
  {"bangalore", "BLR"},
  {"bangkok", "BKK"},
  {"baotou", "BAV"},
  {"barcelona", "BCN"},
  {"bari", "BRI"},
  {"basel", "BSL"},
  {"bastia", "BIA"},
  {"beauvais", "BVA"},
  {"beijing", "PEK"},
  {"belem", "BEL"},
  {"belfast", "BFS"},
  {"belgrad", "BEG"},
  {"belgrade", "BEG"},
  {"belo horizonte", "CNF"},
  {"bengaluru", "BLR"},
  {"bergamo", "BGY"},
  {"bergen", "BGO"},
  {"berlin", "BER"},
  {"bilbao", "BIO"},
  {"billund", "BLL"},
  {"birmingham", "BHX"},
  {"blagnac", "TLS"},
  {"bodrum", "BJV"},
  {"bogota", "BOG"},
  {"bologna", "BLQ"},
  {"bombay", "BOM"},
  {"bordeaux", "BOD"},
  {"boryspil", "KBP"},
  {"boston", "BOS"},
  {"bouches du rhone", "MRS"},
  {"brasilia", "BSB"},
  {"bremen", "BRE"},
  {"breslau", "WRO"},
  {"brisbane", "BNE"},
  {"bristol", "BRS"},
  {"bruessel", "BRU"},
  {"brussel", "BRU"},
  {"brussels", "BRU"},
  {"bucharest", "OTP"},
  {"budapest", "BUD"},
  {"buenos aires", "EZE"},
  {"buffalo", "BUF"},
  {"bukarest", "OTP"},
  {"busan", "PUS"},
  {"cagliari", "CAG"},
  {"cairns", "CNS"},
  {"cairo", "CAI"},
  {"calcutta", "CCU"},
  {"calgary", "YYC"},
  {"calicut", "CCJ"},
  {"campinas", "VCP"},
  {"cancun", "CUN"},
  {"cape town", "CPT"},
  {"caracas", "CCS"},
  {"cardiff", "CWL"},
  {"casablanca", "CMN"},
  {"caselle", "VRN"},
  {"caselle torinese", "TRN"},
  {"catania", "CTA"},
  {"cebu city", "CEB"},
  {"changchun", "CGQ"},
  {"changsha", "CSX"},
  {"charleroi", "CRL"},
  {"charleston", "CHS"},
  {"charlotte", "CLT"},
  {"charlotte amalie", "STT"},
  {"chengdu", "CTU"},
  {"chennai", "MAA"},
  {"chiang mai", "CNX"},
  {"chicago", "ORD"},
  {"chongqing", "CKG"},
  {"christchurch", "CHC"},
  {"cincinnati", "CVG"},
  {"cleveland", "CLE"},
  {"cologne", "CGN"},
  {"colombo", "CMB"},
  {"columbus", "CMH"},
  {"copenhagen", "CPH"},
  {"cork", "ORK"},
  {"cotonou", "COO"},
  {"covington", "CVG"},
  {"cuiaba", "CGB"},
  {"curitiba", "CWB"},
  {"da nang", "DAD"},
  {"dalaman", "DLM"},
  {"dalian", "DLC"},
  {"dallas", "DFW"},
  {"dallas fort worth", "DFW"},
  {"danzig", "GDN"},
  {"dar es salaam", "DAR"},
  {"darwin", "DRW"},
  {"delhi", "DEL"},
  {"denpasar", "DPS"},
  {"denver", "DEN"},
  {"detroit", "DTW"},
  {"dhaka", "DAC"},
  {"doha", "DOH"},
  {"dortmund", "DTM"},
  {"douala", "DLA"},
  {"dschidda", "JED"},
  {"dubai", "DXB"},
  {"dublin", "DUB"},
  {"dubrovnik", "DBV"},
  {"duesseldorf", "DUS"},
  {"dulles", "IAD"},
  {"durham", "RDU"},
  {"dushanbe", "DYU"},
  {"dusseldorf", "DUS"},
  {"edinburgh", "EDI"},
  {"edmonton", "YEG"},
  {"eindhoven", "EIN"},
  {"el matorral", "FUE"},
  {"entebbe", "EBB"},
  {"eriwan", "EVN"},
  {"es senia", "ORN"},
  {"essex", "STN"},
  {"faro", "FAO"},
  {"ferno", "MXP"},
  {"firenze", "FLR"},
  {"florence", "FLR"},
  {"florenz", "FLR"},
  {"fort lauderdale", "FLL"},
  {"fort myers", "RSW"},
  {"fort worth", "DFW"},
  {"fortaleza", "FOR"},
  {"frankfurt", "FRA"},
  {"frankfurt am main", "FRA"},
  {"fukuoka", "FUK"},
  {"funchal", "FNC"},
  {"fuzhou", "FOC"},
  {"gaziemir", "ADB"},
  {"gdansk", "GDN"},
  {"geneva", "GVA"},
  {"geneve", "GVA"},
  {"genf", "GVA"},
  {"girona", "GRO"},
  {"glasgow", "GLA"},
  {"goeteborg", "GOT"},
  {"goteborg", "GOT"},
  {"gotenburg", "GOT"},
  {"guadalajara", "GDL"},
  {"guangzhou", "CAN"},
  {"guatemala city", "GUA"},
  {"guayaquil", "GYE"},
  {"guilin", "KWL"},
  {"guiyang", "KWE"},
  {"guwahati", "GAU"},
  {"hagatna", "GUM"},
  {"haidong", "XNN"},
  {"haikou", "HAK"},
  {"halifax", "YHZ"},
  {"hamburg", "HAM"},
  {"hangzhou", "HGH"},
  {"hannover", "HAJ"},
  {"hanoi", "HAN"},
  {"harbin", "HRB"},
  {"hartford", "BDL"},
  {"hefei", "HFE"},
  {"helsinki", "HEL"},
  {"heraklion", "HER"},
  {"ho chi minh", "SGN"},
  {"ho chi minh city", "SGN"},
  {"hohhot", "HET"},
  {"hong kong", "HKG"},
  {"hongkong", "HKG"},
  {"honolulu", "HNL"},
  {"houston", "IAH"},
  {"hyderabad", "HYD"},
  {"ibiza", "IBZ"},
  {"indianapolis", "IND"},
  {"ingliston", "EDI"},
  {"irkutsk", "IKT"},
  {"islamabad", "ISB"},
  {"istanbul", "IST"},
  {"izmir", "ADB"},
  {"jacksonville", "JAX"},
  {"jakarta", "CGK"},
  {"jeddah", "JED"},
  {"jeju city", "CJU"},
  {"jieyang", "SWA"},
  {"jinan", "TNA"},
  {"johannesburg", "JNB"},
  {"kahului", "OGG"},
  {"kairo", "CAI"},
  {"kalkutta", "CCU"},
  {"kansas city", "MCI"},
  {"kaohsiung", "KHH"},
  {"kapstadt", "CPT"},
  {"karachi", "KHI"},
  {"kathmandu", "KTM"},
  {"kerkyra", "CFU"},
  {"khartoum", "KRT"},
  {"khujand", "LBD"},
  {"kiev", "KBP"},
  {"kiew", "KBP"},
  {"kigali", "KGL"},
  {"kingston", "KIN"},
  {"knoxville", "TYS"},
  {"kochi", "COK"},
  {"koeln", "CGN"},
  {"kolkata", "CCU"},
  {"koln", "CGN"},
  {"kopenhagen", "CPH"},
  {"korfu", "CFU"},
  {"kos", "KGS"},
  {"kos island", "KGS"},
  {"kota kinabalu", "BKI"},
  {"krakau", "KRK"},
  {"krasnodar", "KRR"},
  {"krasnoyarsk", "KJA"},
  {"kreta", "HER"},
  {"kuala lumpur", "KUL"},
  {"kunming", "KMG"},
  {"kuta", "DPS"},
  {"kuwait", "KWI"},
  {"kuwait city", "KWI"},
  {"kyiv", "KBP"},
  {"lagos", "LOS"},
  {"lahore", "LHE"},
  {"laibach", "LJU"},
  {"lanzhou", "LHW"},
  {"lapu lapu city", "CEB"},
  {"larnaca", "LCA"},
  {"las vegas", "LAS"},
  {"leeds", "LBA"},
  {"leicestershire", "EMA"},
  {"leipzig", "LEJ"},
  {"lesquin", "LIL"},
  {"lijiang", "LJG"},
  {"lille", "LIL"},
  {"lima", "LIM"},
  {"lisboa", "LIS"},
  {"lisbon", "LIS"},
  {"lissabon", "LIS"},
  {"liverpool", "LPL"},
  {"ljubljana", "LJU"},
  {"london", "LHR"},
  {"los angeles", "LAX"},
  {"louisville", "SDF"},
  {"lusaka", "LUN"},
  {"luton", "LTN"},
  {"luxembourg", "LUX"},
  {"luxemburg", "LUX"},
  {"lyon", "LYS"},
  {"madrid", "MAD"},
  {"mahon", "MAH"},
  {"mailand", "MXP"},
  {"maiquetia", "CCS"},
  {"makassar", "UPG"},
  {"malaga", "AGP"},
  {"male", "MLE"},
  {"mallorca", "PMI"},
  {"malta", "MLA"},
  {"manama", "BAH"},
  {"manaus", "MAO"},
  {"manchester", "MAN"},
  {"manila", "MNL"},
  {"marignane", "MRS"},
  {"marseille", "MRS"},
  {"maryville", "TYS"},
  {"mashhad", "MHD"},
  {"maskat", "MCT"},
  {"maui", "OGG"},
  {"medina", "MED"},
  {"melbourne", "MEL"},
  {"mellita", "DJE"},
  {"memphis", "MEM"},
  {"mexico", "MEX"},
  {"mexico city", "MEX"},
  {"mexiko", "MEX"},
  {"mexiko stadt", "MEX"},
  {"miami", "MIA"},
  {"milan", "MXP"},
  {"milano", "MXP"},
  {"milwaukee", "MKE"},
  {"minneapolis", "MSP"},
  {"minsk", "MSQ"},
  {"montego bay", "MBJ"},
  {"monterrey", "MTY"},
  {"montreal", "YUL"},
  {"moscow", "SVO"},
  {"moskau", "SVO"},
  {"muenchen", "MUC"},
  {"mulhouse", "BSL"},
  {"mumbai", "BOM"},
  {"munchen", "MUC"},
  {"munich", "MUC"},
  {"muscat", "MCT"},
  {"myrtle beach", "MYR"},
  {"nadi", "NAN"},
  {"nagoya", "NGO"},
  {"naha", "OKA"},
  {"nairobi", "NBO"},
  {"nanchang", "KHN"},
  {"nanjing", "NKG"},
  {"nanning", "NNG"},
  {"nantes", "NTE"},
  {"naples", "NAP"},
  {"napoli", "NAP"},
  {"narita", "NRT"},
  {"nashville", "BNA"},
  {"nassau", "NAS"},
  {"natori", "SDJ"},
  {"neapel", "NAP"},
  {"neu delhi", "DEL"},
  {"new delhi", "DEL"},
  {"new orleans", "MSY"},
  {"new york", "JFK"},
  {"new york city", "JFK"},
  {"newark", "EWR"},
  {"nice", "NCE"},
  {"ningbo", "NGB"},
  {"nizza", "NCE"},
  {"norfolk", "ORF"},
  {"nottingham", "EMA"},
  {"novosibirsk", "OVB"},
  {"nuernberg", "NUE"},
  {"nuremberg", "NUE"},
  {"nurnberg", "NUE"},
  {"nykoping", "NYO"},
  {"oahu", "HNL"},
  {"oakland", "OAK"},
  {"okinawa", "OKA"},
  {"oklahoma city", "OKC"},
  {"olbia", "OLB"},
  {"omaha", "OMA"},
  {"oranjestad", "AUA"},
  {"orio al serio", "BGY"},
  {"orlando", "MCO"},
  {"osaka", "KIX"},
  {"osbourn", "ANU"},
  {"osh", "OSS"},
  {"oslo", "OSL"},
  {"otopeni", "OTP"},
  {"ottawa", "YOW"},
  {"ouagadougou", "OUA"},
  {"palermo", "PMO"},
  {"palma", "PMI"},
  {"palma de mallorca", "PMI"},
  {"panama", "PTY"},
  {"panama city", "PTY"},
  {"panama stadt", "PTY"},
  {"papeete", "PPT"},
  {"paphos", "PFO"},
  {"paris", "CDG"},
  {"peking", "PEK"},
  {"penang", "PEN"},
  {"pendik", "SAW"},
  {"perth", "PER"},
  {"peshawar", "PEW"},
  {"philadelphia", "PHL"},
  {"phoenix", "PHX"},
  {"phuket", "HKT"},
  {"pinellas park", "PIE"},
  {"pisa", "PSA"},
  {"pittsburgh", "PIT"},
  {"plaine magnien", "MRU"},
  {"pointe a pitre", "PTP"},
  {"port moresby", "POM"},
  {"port of spain", "POS"},
  {"portland", "PDX"},
  {"porto", "OPO"},
  {"porto alegre", "POA"},
  {"prag", "PRG"},
  {"prague", "PRG"},
  {"providenciales", "PLS"},
  {"puerto vallarta", "PVR"},
  {"pune", "PNQ"},
  {"punta cana", "PUJ"},
  {"qingdao", "TAO"},
  {"quanzhou", "JJN"},
  {"quito", "UIO"},
  {"raleigh", "RDU"},
  {"recife", "REC"},
  {"reykjavik", "KEF"},
  {"rhodes", "RHO"},
  {"rhodos", "RHO"},
  {"rhone", "LYS"},
  {"riad", "RUH"},
  {"richmond", "RIC"},
  {"riga", "RIX"},
  {"rinas", "TIA"},
  {"rio", "GIG"},
  {"rio de janeiro", "GIG"},
  {"riyadh", "RUH"},
  {"rochester", "ROC"},
  {"rom", "FCO"},
  {"roma", "FCO"},
  {"rome", "FCO"},
  {"rotterdam", "RTM"},
  {"sacramento", "SMF"},
  {"saigon", "SGN"},
  {"saint petersburg", "LED"},
  {"salt lake city", "SLC"},
  {"salvador", "SSA"},
  {"salzburg", "SZG"},
  {"san antonio", "SAT"},
  {"san bartolome", "ACE"},
  {"san diego", "SAN"},
  {"san francisco", "SFO"},
  {"san jose del cabo", "SJD"},
  {"san juan", "SJU"},
  {"san paolo", "GRU"},
  {"san paulo", "GRU"},
  {"san salvador", "SAL"},
  {"sanaa", "SAH"},
  {"sandefjord", "TRF"},
  {"sankt petersburg", "LED"},
  {"santa ana", "SNA"},
  {"santiago", "SCL"},
  {"santiago de chile", "SCL"},
  {"santo domingo", "SDQ"},
  {"sanya", "SYX"},
  {"sao paolo", "GRU"},
  {"sao paulo", "GRU"},
  {"sapporo", "CTS"},
  {"schkeuditz", "LEJ"},
  {"seattle", "SEA"},
  {"seeb", "MCT"},
  {"segrate", "LIN"},
  {"sendai", "SDJ"},
  {"seoul", "ICN"},
  {"sepang", "KUL"},
  {"sevilla", "SVQ"},
  {"seville", "SVQ"},
  {"shanghai", "PVG"},
  {"shannan", "LXA"},
  {"sharjah", "SHJ"},
  {"shenyang", "SHE"},
  {"shenzhen", "SZX"},
  {"shijiazhuang", "SJW"},
  {"shiraz", "SYZ"},
  {"singapore", "SIN"},
  {"singapur", "SIN"},
  {"sint maarten", "SXM"},
  {"sofia", "SOF"},
  {"souda", "CHQ"},
  {"spata artemida", "ATH"},
  {"split", "SPU"},
  {"st louis", "STL"},
  {"st petersburg", "LED"},
  {"stavanger", "SVG"},
  {"stockholm", "ARN"},
  {"strasbourg", "SXB"},
  {"stuttgart", "STR"},
  {"surabaya", "SUB"},
  {"sydney", "SYD"},
  {"taichung", "RMQ"},
  {"taipeh", "TPE"},
  {"taipei", "TPE"},
  {"taiyuan", "TYN"},
  {"tallinn", "TLL"},
  {"tampa", "TPA"},
  {"taoyuan", "TPE"},
  {"taschkent", "TAS"},
  {"tashkent", "TAS"},
  {"tbilisi", "TBS"},
  {"teheran", "IKA"},
  {"tehran", "IKA"},
  {"tel aviv", "TLV"},
  {"tenerife", "TFS"},
  {"teneriffa", "TFS"},
  {"thessaloniki", "SKG"},
  {"tianjin", "TSN"},
  {"tiflis", "TBS"},
  {"tijuana", "TIJ"},
  {"tirana", "TIA"},
  {"tocumen", "PTY"},
  {"tokio", "HND"},
  {"tokoname", "NGO"},
  {"tokyo", "HND"},
  {"torino", "TRN"},
  {"toronto", "YYZ"},
  {"toulouse", "TLS"},
  {"treviso", "TSF"},
  {"trondheim", "TRD"},
  {"tucson", "TUS"},
  {"tunis", "TUN"},
  {"turin", "TRN"},
  {"tyne and wear", "NCL"},
  {"urumqi", "URC"},
  {"valencia", "VLC"},
  {"valletta", "MLA"},
  {"vancouver", "YVR"},
  {"vasco da gama", "GOI"},
  {"velika gorica", "ZAG"},
  {"venedig", "VCE"},
  {"venezia", "VCE"},
  {"venice", "VCE"},
  {"verona", "VRN"},
  {"vienna", "VIE"},
  {"vilnius", "VNO"},
  {"warsaw", "WAW"},
  {"warschau", "WAW"},
  {"washington", "IAD"},
  {"washington dc", "IAD"},
  {"weeze", "NRN"},
  {"wellington", "WLG"},
  {"wenzhou", "WNZ"},
  {"west midlands", "BHX"},
  {"west yorkshire", "LBA"},
  {"wien", "VIE"},
  {"willemstad", "CUR"},
  {"winnipeg", "YWG"},
  {"wroclaw", "WRO"},
  {"wuhan", "WUH"},
  {"wuxi", "WUX"},
  {"xiamen", "XMN"},
  {"yakutsk", "YKS"},
  {"yangon", "RGN"},
  {"yantai", "YNT"},
  {"yekaterinburg", "SVX"},
  {"yerevan", "EVN"},
  {"yinchuan", "INC"},
  {"zagreb", "ZAG"},
  {"zaventem", "BRU"},
  {"zgornji brnik", "LJU"},
  {"zhengzhou", "CGO"},
  {"zhuhai", "ZUH"},
  {"zuerich", "ZRH"},
  {"zurich", "ZRH"},
};

const int CITY_ALIASES_SIZE = sizeof(CITY_ALIASES) / sizeof(CityAlias);
#endif

#endif
