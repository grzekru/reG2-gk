#pragma once
#include <initializer_list>

namespace PortMissionHints
{
// The briefing number identifies the objective even in a translated GXT.
// A death or wreck check in a job can be a failure condition, so never
// infer an attack from that check alone.
constexpr int markedCar = -2;
struct Hint
{
    const wchar_t* action = nullptr;
    int model = -1;
    const wchar_t* detail = nullptr;
    bool horn = false;
};

inline Hint Lookup(int brief)
{
    switch (brief)
    {
        // Downtown
        case 1131: case 1722: return {L"STEAL", 4};
        case 1132: return {L"PICK UP Z-MEN", 4, L"DRIVE TO THE MEETING POINT"};
        case 1135: return {L"SOUND THE HORN", 4, L"WAIT FOR THE Z-MEN", true};
        case 1146: return {L"GET BACK IN THE VAN", 4};
        case 1137: case 1147: return {L"DRIVE TO BANK", 4};
        case 1138: return {L"TAKE BRIEFCASE"};
        case 1139: return {L"DELIVER CASH", 4};
        case 1140: return {L"MEET ROLLO"};
        case 1142: return {L"GIVE COP PACKAGE"};
        case 1145: case 1661: case 1662: return {L"GO TO SAFEHOUSE"};
        case 1161: return {L"GET THE SHIPMENT"};
        case 1162: case 1165: case 1167: case 1169: return {L"TOUCH DEALER ON FOOT"};
        case 1191: case 1199: return {L"TAIL UNSEEN"};
        case 1195: return {L"MEET REFRIED NOODLE"};
        case 1197: case 1198: return {L"KILL THE TRAITOR"};
        case 1221: case 1222: return {L"STEAL", 29, L"AVOID THE LOONY GUARDS"};
        case 1224: return {L"EARN 5000 DOLLARS"};
        case 1225: case 1226: return {L"FIT A BOMB", 29};
        case 1227: case 1228: return {L"BOMB LOONY GARAGE", 29};
        case 1241: case 1246: return {L"PICK UP Z-MEN", 68, L"DRIVE TO NW ZARELLI"};
        case 1247: return {L"SOUND THE HORN", 68, L"LET THE Z-MEN BOARD", true};
        case 1249: return {L"ATTACK LOONY GARAGE"};
        case 1251: return {L"FIND LEFTY", -1, L"LOOK BY THE CASINO"};
        case 1255: case 1256: return {L"PUNCH LEFTY", -1, L"KEEP HIM ALIVE UNTIL HE TALKS"};
        case 1258: return {L"STEAL A YUTE CAR", 18, L"GO TO THE SOUTH DOCKS"};
        case 1261: case 1266: return {L"TAKE BOSS TO HQ", 18, L"KEEP THE YUTE CAR INTACT"};
        case 1267: return {L"STAY IN THE CAR", 18, L"WAIT FOR THE BOSS TO GET OUT"};
        case 1262: return {L"FIND YUTE BOSS"};
        case 1264: return {L"SOUND THE HORN", 18, L"PICK UP THE YUTE BOSS", true};
        case 1283: case 1287: return {L"SOUND THE HORN", -1, L"CALL THE LOONIES FROM THE CAR", true};
        case 1638: case 1648: return {L"SOUND THE HORN", -1, L"CALL ZITZAKI OUTSIDE THE HOSPITAL", true};
        case 1690: case 1691: case 1693: case 1698: return {L"SOUND THE HORN", 12, L"PICK UP SHADY AT THE STATION", true};
        case 1270: case 1273: return {L"GO TO CRUSHER", 18};
        case 1271: case 1272: case 1277: return {L"PICK UP YUTE BOSS", 18};
        case 1274: case 1697: case 1754: case 1760: case 1766: return {L"GET OUT"};
        case 1281: return {L"DRIVE TO UNIVERSITY"};
        case 1285: case 1286: return {L"KILL THE LOONIES"};
        case 1289: return {L"STEAL", 27};
        case 1291: return {L"EARN MORE CASH", 27};
        case 1293: return {L"FIT A BOMB", 27};
        case 1298: case 1299: return {L"DRIVE TO ASYLUM", 27};
        case 1302: return {L"ARM THE BOMB", 27};
        case 1311: return {L"MEET DODO"};
        case 1314: return {L"GET GUN AND BOMBS"};
        case 1316: case 1319: return {L"PICK UP LANCE"};
        case 1318: return {L"EARN 1000 DOLLARS"};
        case 1320: case 1323: return {L"TAKE LANCE TO THE COMPOUND"};
        case 1322: return {L"DROP OFF LANCE", -1, L"LEAVE HIM THE CAR"};
        case 1324: return {L"GO TO COP COMPOUND"};
        case 1325: return {L"GET OUT AND WAIT"};
        case 1328: return {L"SHOOT THE SECOND GUARD", -1, L"SPARE THE COP OUTSIDE"};
        case 1329: return {L"AVOID THE GUARD"};
        case 1331: return {L"BURN DOOR LOCKS"};
        case 1332: return {L"STEAL", 28};
        case 1333: case 1334: case 1335: return {L"DRIVE TO ASYLUM", 28};
        case 1341: case 1343: return {L"STEAL", 52};
        case 1342: return {L"DELIVER TO JOHNNY ZOO", 52, L"PARK IN HIS GARAGE"};
        case 1371: return {L"GET", 34, L"PICK UP GAMA REI AT HOSPITAL"};
        case 1372: case 1373: case 1374: return {L"PICK UP GAMA REI", 34};
        case 1377: case 1378: case 1379: case 1380: return {L"DELIVER GAMA REI", 34};
        case 1401: case 1409: return {L"DESTROY", 54, L"PROTECT THE PARKED CARS"};
        case 1432: case 1435: return {L"STEAL", 70, L"RUN OVER THREE YAKUZA"};
        case 1434: case 1437: case 1438: case 1439: case 1440: case 1441: return {L"RUN OVER YAKUZA", 70};
        case 1442: case 1443: return {L"STEAL", 37, L"RUN OVER THREE Z-LIEUTENANTS"};
        case 1444: case 1445: case 1446: case 1447: case 1448: case 1449: return {L"RUN OVER ZAIBATSU", 37};
        case 1463: return {L"MEET COSMO"};
        case 1464: case 1466: return {L"KILL THE HITMEN"};
        case 1500: case 1531: case 1772: return {L"GET EXPLOSIVES"};
        case 1501: case 1502: return {L"KILL THE GUARD"};
        case 1505: return {L"PLANT EXPLOSIVES"};
        case 1507: case 1536: case 1779: return {L"GET CLEAR"};
        case 1533: return {L"PLANT BOMB ON FOOT"};
        case 1538: return {L"DESTROY TRUCK", -2};
        case 1631: return {L"TAKE MARKED CAR", markedCar, L"GO TO CITY UNIVERSITY"};
        case 1650: return {L"TAKE THE CAR AND WEAPONS", markedCar};
        case 1636: case 1641: return {L"PICK UP ZITZAKI", -1, L"DRIVE TO DISTRICT HOSPITAL"};
        case 1639: case 1642: return {L"DELIVER ZITZAKI", -1, L"DRIVE TO THE NEW J-LAB"};
        case 1651: case 1659: return {L"DRIVE TO CITY BANK", 18, L"SHOOT BOTH BANK GUARDS"};
        case 1665: return {L"SHOOT BOTH BANK GUARDS", -1, L"HIROSHI WILL COME OUT"};
        case 1654: case 1675: return {L"PICK UP HIROSHI", 18, L"WAIT FOR HIM TO GET IN"};
        case 1658: case 1664: return {L"GET BACK IN THE CAR", 18};
        case 1655: case 1666: case 1668: return {L"RESPRAY THE CAR", 18, L"LOSE YOUR WANTED LEVEL"};
        case 1681: return {L"STEAL", 12, L"GO TO ZARELLI COP STATION"};
        case 1685: case 1686: case 1688: return {L"PICK UP SHADY", 12, L"DRIVE TO AVALON STATION"};
        case 1694: case 1695: case 1696: return {L"GO TO CRUSHER", 12};
        case 1701: return {L"DESTROY MARKED CAR", markedCar, L"TAKE OUT BOTH YAKUZA CARS"};
        case 1703: return {L"DESTROY THE LAST CAR", markedCar};
        case 1715: case 1721: return {L"WAIT FOR GUARD", 4};
        case 1723: case 1725: case 1726: case 1727: case 1728: return {L"LOSE THE YAKUZA", 4};
        case 1741: case 1761: return {L"GET THE MARKED TAXI", 56};
        case 1748: case 1750: case 1751: case 1756: case 1758: case 1762: case 1763: return {L"KILL TAXI DRIVERS"};
        case 1749: case 1753: case 1759: case 1765: return {L"CRUSH THE TAXI", 56};
        case 1757: case 1764: return {L"GET BACK IN", 56};
        case 1767: return {L"STEAL NEXT TAXI", 56};
        case 1775: case 1777: return {L"KILL THE DJ"};
        case 1778: return {L"BOMB THE GENERATOR"};
        case 1800: case 1801: case 1805: case 1806: case 1807: case 1808: case 1809: case 1810:
            return {L"KILL GANG BOSSES"};

        // Residential
        case 2001: case 2012: case 2015: case 2551: case 2557: case 2642: return {L"TAKE MARKED", 41};
        case 2003: case 2004: case 2017: case 2553: case 2554: return {L"PARK AT MARKER", 41};
        case 2005: case 2016: case 2019: case 2555: case 2558: return {L"ARM THE BOMB", 41};
        case 2006: case 2018: case 2556: return {L"GET CLEAR"};
        case 2007: return {L"GET BACK IN", 41};
        case 2014: return {L"BOMB BARRICADE", 41};
        case 2022: case 2024: return {L"STEAL", 70};
        case 2023: case 2026: case 2027: return {L"RUN OVER SCIENTISTS", 70};
        case 2028: case 2031: return {L"STEAL", 48, L"DRIVE TO ZAIBATSU VILLAGE"};
        case 2030: case 2033: return {L"RUN OVER ZAIBATSU", 48};
        case 2051: case 2060: case 2061: return {L"KILL THE HITMEN"};
        case 2101: return {L"STEAL", 35};
        case 2104: case 2106: case 2108: return {L"GO TO CRANE", 35};
        case 2105: return {L"EARN 5000 DOLLARS"};
        case 2107: return {L"GO TO BOMB SHOP", 35};
        case 2111: case 2119: case 2127: case 2657: case 2660: case 2667: return {L"HITCH TRAILER", 63};
        case 2112: case 2116: case 2117: case 2125: case 2126: case 2658: case 2661: return {L"TRAILER TO CRANE", 63};
        case 2114: case 2123: case 2656: return {L"GET", 63};
        case 2115: case 2124: case 2128: return {L"GET BACK IN", 63};
        case 2118: return {L"DELIVER", 35};
        case 2151: case 2152: return {L"STEAL", 54, L"BREAK INTO THE ARMY BASE"};
        case 2153: case 2154: return {L"DELIVER", 54, L"HEAD TO MOBILE RV"};
        case 2160: case 2161: case 2162: return {L"DESTROY METEORS", 48};
        case 2163: return {L"GO TO THE VILLAGE"};
        case 2165: case 2166: return {L"DESTROY Z-TYPES", 70};
        case 2211: case 2212: case 2213: return {L"MEET LIQUOR MAN"};
        case 2214: case 2229: return {L"GET ARRESTED"};
        case 2216: return {L"MEET CONTACT ON FOOT"};
        case 2217: return {L"GET UNIFORM AND GUN"};
        case 2218: return {L"SHOOT TO START A RIOT", -1, L"THEN KILL ALL PRISON GUARDS"};
        case 2219: return {L"KILL ALL PRISON GUARDS"};
        case 2220: return {L"USE KEYCARD"};
        case 2224: return {L"JUMP GAP BY CAR"};
        case 2225: return {L"CHANGE CLOTHES"};
        case 2272: return {L"STEAL", 51, L"KEEP THE TAXI INTACT"};
        case 2276: return {L"PICK UP FIRST Z-MAN", 51, L"DRIVE TO THE CLOCK TOWER"};
        case 2277: return {L"GET BACK IN THE TAXI", 51};
        case 2279: case 2280: return {L"PICK UP SECOND Z-MAN", 51};
        case 2282: return {L"PICK UP THIRD Z-MAN", 51};
        case 2284: return {L"PICK UP LAST Z-MAN", 51};
        case 2278: return {L"SOUND THE HORN", -1, L"WAIT FOR PASSENGERS TO BOARD", true};
        case 2406: return {L"SOUND THE HORN", -1, L"CALL GRANPA FROM THE PICKUP", true};
        case 2286: return {L"GO TO DOCK CRANE", 51};
        case 2300: return {L"TAKE FACTORY BUS", 11};
        case 2301: return {L"PICK UP REDNECKS", 11, L"DRIVE TO COBBS STORE"};
        case 2303: return {L"GET BACK ON THE BUS", 11};
        case 2304: case 2305: return {L"PICK UP REDNECKS", 11, L"DRIVE TO THE OL' BANJO"};
        case 2307: return {L"PICK UP Z-MEN", 11, L"DRIVE TO ZAIBATSU VILLAGE"};
        case 2309: return {L"PICK UP LAST Z-GROUP", 11};
        case 2311: return {L"DRIVE TO SRS LAB", 11};
        case 2312: return {L"GET OUT"};
        case 2351: case 2353: case 2354: case 2356: case 2357: case 2364: return {L"KILL ZAIBATSU"};
        case 2391: return {L"MEET GRANPA"};
        case 2392: return {L"MEET DIRK"};
        case 2394: case 2395: case 2399: return {L"KILL THREE LOONIES"};
        case 2401: return {L"PICK UP GRANPA", 41};
        case 2404: return {L"DELIVER GRANPA", 41};
        case 2415: case 2416: return {L"PROTECT GENERATORS"};
        case 2417: case 2418: case 2419: return {L"KILL REDNECKS"};
        case 2471: case 2486: return {L"TAKE RC TAXI", 51};
        case 2472: return {L"RACE FIVE LAPS", 51};
        case 2487: return {L"PICK UP TRAITORS", 51};
        case 2488: return {L"DESTROY TAXI", 51};
        case 2490: return {L"KILL TRAITOR", 51};
        case 2511: case 2516: return {L"GO TO WATER PLANT"};
        case 2512: return {L"DESTROY TURBINES"};
        case 2514: case 2872: case 2873: case 2962: return {L"DESTROY GENERATOR"};
        case 2515: case 2970: return {L"ESCAPE"};
        case 2591: case 2592: return {L"FIND SECURITY VAN", 68};
        case 2593: case 2595: case 2598: return {L"STEAL", 12};
        case 2594: case 2596: return {L"STOP SECURITY VAN", 68};
        case 2599: case 2600: return {L"DELIVER VAN", 68};
        case 2601: case 2603: case 2604: return {L"GET", 17};
        case 2602: return {L"DELIVER", 17, L"DRIVE TO THE VILLAGE"};
        case 2608: case 2609: case 2610: case 2611: case 2612: case 2613: return {L"BURN REDNECKS", 17};
        case 2641: return {L"FIND MARKED CAR", markedCar};
        case 2643: case 2644: return {L"DELIVER", 41, L"PARK IN THE VILLAGE GARAGE"};
        case 2646: return {L"STEAL MARKED", 48};
        case 2649: case 2650: return {L"DELIVER", 48, L"PARK IN THE VILLAGE GARAGE"};
        case 2651: case 2652: return {L"STEAL RED LIMO", 32};
        case 2654: case 2655: return {L"DELIVER LIMO", 32};
        case 2850: case 2870: return {L"DESTROY GENERATORS"};
        case 2856: return {L"USE ROOF RAMPS"};
        case 2871: return {L"GET BLAST SUIT"};
        case 2881: return {L"STEAL", 52};
        case 2882: return {L"DELIVER", 52, L"PARK IN THE Z-GARAGE"};
        case 2883: return {L"GET", 52};
        case 2884: return {L"STEAL", 84};
        case 2885: return {L"DELIVER", 84, L"PARK IN THE Z-GARAGE"};
        case 2886: return {L"GET", 84};
        case 2940: return {L"GO TO THE MALL"};
        case 2944: case 2945: return {L"KILL SRS ON FOOT"};
        case 2960: return {L"GO TO VIDEO STORE"};
        case 2969: return {L"TAKE TRAILER", 63};

        // Industrial
        case 3120: case 3126: case 3127: case 3128: case 3600: case 3601: case 3602: case 3603: case 3604: case 3605: case 3606: case 3607:
            return {L"KILL ASSASSINS"};
        case 3122: case 3123: case 3129: case 3130: return {L"KILL RUSSIANS"};
        case 3148: case 3351: return {L"MEET KRISHNA"};
        case 3160: return {L"GO TO BUILDING SITE"};
        case 3162: case 3185: return {L"TOUCH LEO ON FOOT"};
        case 3166: case 3181: case 3186: return {L"TAKE LEO TO GATE"};
        case 3170: return {L"KILL THE MANAGER"};
        case 3171: return {L"DESTROY TRUCK", 7};
        case 3187: case 3188: case 3941: case 3944: return {L"DESTROY GENERATOR"};
        case 3243: case 3244: case 3247: case 3254: return {L"PICK UP WORKERS", 7};
        case 3245: return {L"SOUND THE HORN", 7, L"CALL WORKERS TO THE TRUCK", true};
        case 3526: return {L"SOUND THE HORN", -1, L"GET THE Z-DEALER'S ATTENTION", true};
        case 3248: case 3250: return {L"DELIVER WORKERS", 7};
        case 3252: case 3920: return {L"STEAL MARKED", 7};
        case 3280: return {L"FREE THE KRISHNA"};
        case 3285: case 3309: case 3310: case 3784: case 3962: case 3963: case 3964: case 3965:
            return {L"DESTROY GENERATORS"};
        case 3286: case 3287: return {L"FOLLOW AND PROTECT"};
        case 3289: case 3294: case 3295: return {L"ESCORT LIMO", 32};
        case 3290: case 3292: case 3293: return {L"KILL Z-GUARDS"};
        case 3320: case 3322: return {L"GO TO POWER PLANT"};
        case 3321: case 3339: case 3340: case 3341: case 3342: return {L"PLANT BOMBS"};
        case 3343: case 3344: return {L"GET TO HIGH GROUND"};
        case 3360: case 3382: return {L"RESCUE KRISHNA"};
        case 3361: case 3362: case 3372: case 3640: case 3641: case 3648: case 3649: case 3650:
            return {L"DESTROY", 54};
        case 3363: case 3371: return {L"MEET THE KRISHNA"};
        case 3367: case 3368: case 3369: return {L"USE ARMORED TRUCK", 21};
        case 3373: case 3376: case 3379: return {L"WAIT FOR KRISHNA", 86};
        case 3374: case 3375: return {L"GET", 86};
        case 3377: case 3378: return {L"TAKE THEM TO TEMPLE", 86};
        case 3400: case 3424: return {L"GET", 11, L"COLLECT PEOPLE AT BUS STOPS"};
        case 3401: case 3402: return {L"PICK UP PASSENGERS", 11};
        case 3403: return {L"DRIVE TO MEAT PLANT", 11};
        case 3404: case 3407: case 3413: return {L"CLIMB THE CAGE"};
        case 3415: case 3416: case 3417: return {L"DRIVE TO DINER", 23};
        case 3421: case 3422: return {L"GO TO MEAT PLANT", 11};
        case 3423: return {L"STEAL ANOTHER", 11};
        case 3440: case 3446: return {L"DRIVE TO TEMPLE"};
        case 3441: case 3442: return {L"GET A BIGGER CAR"};
        case 3443: return {L"REGROUP AT CAR"};
        case 3444: case 3445: case 3449: case 3457: return {L"KILL KRISHNA ON FOOT"};
        case 3453: return {L"MEET IVAN"};
        case 3462: case 3463: case 3472: case 3473: return {L"PICK UP INFORMANT", 12};
        case 3464: case 3465: case 3468: return {L"TAKE HIM TO DOCKS", 12};
        case 3466: case 3469: case 3926: case 3930: return {L"STAND BACK"};
        case 3467: case 3535: case 3990: case 3991: return {L"GET OUT"};
        case 3480: case 3483: case 3995: return {L"STEAL", 12};
        case 3482: case 3484: case 3485: case 3486: case 3487: case 3489: return {L"CRUSH", 12};
        case 3520: return {L"STEAL", 70, L"TAKE THE PARKED Z-TYPE"};
        case 3524: case 3525: case 3528: case 3530: case 3532: return {L"PICK UP DEALERS", 70};
        case 3534: case 3538: return {L"GO TO CRANE", 70};
        case 3560: return {L"DESTROY TWO COP CARS", 12, L"FINISH WITHIN FIVE MINUTES"};
        case 3561: return {L"DESTROY ONE MORE COP CAR", 12};
        case 3565: return {L"DESTROY", 52};
        case 3566: return {L"DESTROY ONE MORE VAN", 52};
        case 3569: return {L"DESTROY TWO AGENT CARS", 84};
        case 3570: return {L"DESTROY LAST AGENT CAR", 84};
        case 3610: case 3612: return {L"USE CAR BOMB ON BUS", 86};
        case 3680: case 3681: case 3685: case 3686: case 3687: case 3688: case 3689: case 3690:
            return {L"KILL GANG BOSSES"};
        case 3760: return {L"MEET ZIGGY"};
        case 3767: case 3800: case 3885: case 3929: case 3932: case 3933: return {L"STEAL", 10};
        case 3769: case 3772: case 3773: return {L"MEET NEXT DEALER"};
        case 3770: return {L"KILL THE TARGET"};
        case 3776: case 3777: case 3934: return {L"STEAL TRUCK", 7};
        case 3779: case 3780: case 3940: case 3942: case 3943: return {L"DELIVER TRUCK", 7};
        case 3801: case 3802: case 3803: case 3804: case 3806: case 3814: return {L"RUN OVER KRISHNA", 10};
        case 3805: case 3807: case 3810: return {L"STEAL", 86};
        case 3808: case 3809: case 3811: case 3813: case 3816: return {L"RUN OVER KOVSKI", 86};
        case 3880: case 3908: case 3909: return {L"STEAL MARKED", 31};
        case 3882: case 3883: return {L"DELIVER", 31};
        case 3888: case 3889: return {L"DELIVER", 10};
        case 3890: case 3891: return {L"STEAL MARKED CAR", markedCar};
        case 3893: case 3894: return {L"DRIVE TO SAFEHOUSE", markedCar};
        case 3895: case 3899: return {L"HITCH TRAILER", 63};
        case 3896: case 3907: return {L"GET", 63};
        case 3897: case 3900: case 3912: return {L"TRAILER TO CRANE", 63};
        case 3922: return {L"TRY BACK DOOR"};
        case 3923: return {L"PICK UP SATCHMO"};
        case 3925: case 3952: case 3953: return {L"GO TO LOCK"};
        case 3931: return {L"DRIVE TO DOOR", 10};
        case 3960: case 3975: return {L"FREE THE KOVSKI"};
        case 3977: case 3979: case 3980: case 3981: case 3982: case 3983: case 3984: case 3985:
            return {L"PROTECT THE KOVSKI"};
        case 3986: case 3987: case 3988: return {L"TAKE MEN TO VANKA"};
        case 3996: case 3997: return {L"USE THE SIREN", 12};
        case 4000: return {L"STEAL", 52};
        case 4001: return {L"DELIVER", 52};
        case 4002: return {L"GET", 52};
        case 4003: return {L"STEAL", 84};
        case 4004: return {L"DELIVER", 84};
        case 4005: return {L"GET", 84};
        case 4006: case 4008: case 4040: case 4041: return {L"STEAL", 54};
        case 4007: case 4042: case 4043: return {L"DELIVER", 54};
        case 4060: return {L"GET SPECIAL PACKAGE"};
        case 4065: return {L"TOUCH BILOVSKI"};
        case 4071: case 4073: case 4074: case 4076: return {L"GET", 23};
        case 4072: return {L"WAIT FOR LOADING", 23};
        case 4075: return {L"MEET Z-OPERATIVE", 23};
        case 4079: case 4083: case 4085: case 4086: case 4087: return {L"SERVE HOT DOGS", 23};
        case 4088: return {L"MEET ROOF CONTACT"};
        case 4092: case 4093: case 4101: case 4102: return {L"LURE THE RUSSIANS", 32};
        case 4097: return {L"LEAD THEM TO KRISHNA", 32};
        case 4099: return {L"STOP THE LIMO", 32};
        case 4100: return {L"DETONATE LIMO", 32};

        // Additional messages
        case 6000: case 6003: case 6004: case 6005: case 6006: case 6007: case 6008: return {L"KILL GANG BOSSES"};
        case 7001: return {L"MEET THE LOONIES"};
        case 7003: return {L"PICK UP GAMA REI", 34};
        case 7004: return {L"CRUSH THE TAXI", 56};
        case 7005: return {L"TAKE LANCE TO COPS"};
        case 7006: return {L"GET OUT AND WAIT"};
        case 7007: return {L"PICK UP SHADY", 12};
        case 7008: return {L"GO TO CRUSHER", 12};
        case 7009: return {L"WAIT FOR GUARD", 4};
        case 7010: return {L"PICK UP Z-MEN", 68};
        case 7011: return {L"GET IN AND SOUND THE HORN", -1, nullptr, true};
        case 7013: return {L"TAKE BOSS TO HQ", 18};
        case 7014: return {L"GO TO CRUSHER", 18};
        case 7015: return {L"PICK UP Z-MEN", 4};

        default: return {};
    }
}

struct State
{
    int base = 0;
    unsigned title = 0;
    int hornTicks = 0;
    Hint current;

    // Script checks run on different ticks. Match only a recently
    // tested entity to the current HUD arrow. Never dereference a saved
    // pointer, since the script can delete its target between updates.
    struct Check
    {
        const void* target = nullptr;
        Hint hint;
        int ticks = 0;
    };
    Check car, person, required;

    void Tick()
    {
        if (hornTicks > 0)
            --hornTicks;
        for (Check* check : {&car, &person, &required})
            if (check->ticks > 0)
                --check->ticks;
    }

    bool Contains(int cmd) const { return base && cmd >= base && cmd < base + 1536; }

    void Brief(int cmd, int id)
    {
        if (!Contains(cmd))
            return;
        hornTicks = 0;
        current = Lookup(id);
        car = person = required = {};
    }

    // A job can poll the horn without issuing a new briefing.
    void CheckHorn(int cmd, bool sounded)
    {
        if (!Contains(cmd))
            return;
        hornTicks = sounded ? 0 : 12;
        if (sounded && current.horn)
            current = {};
    }

    Hint Resolve(const void* pedTarget, const void* carTarget) const
    {
        if (hornTicks && !current.horn)
            return {L"SOUND THE HORN", current.model, nullptr, true};
        if (current.action)
            return current;
        if (pedTarget && person.ticks && person.target == pedTarget)
            return person.hint;
        if (carTarget && car.ticks && car.target == carTarget)
            return car.hint;
        if (required.ticks)
            return required.hint;
        if (pedTarget)
            return {L"MARKED PERSON"};
        if (carTarget)
            return {L"MARKED VEHICLE", markedCar};
        return {};
    }
};

inline State& Job()
{
    static State state;
    return state;
}
}
