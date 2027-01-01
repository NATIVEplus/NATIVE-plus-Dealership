// The showrooms the mod comes with, and the change of the list that came with it before 2.2.0. No game in here.
#pragma once
#include <sstream>
#include <string>
#include "files.h"

// Places: gta6-maps.net (GTA VI Landmarks Data, gtadb.org, CC BY 4.0), looked up on 29.12.2026. Fontana Motorsports is the user's own.
// The borders were drawn in the game by the user on 01.01.2027; Karin and Gallivanter stand in the middle of their buildings since then.
struct ShippedRoom {
    const char* was;  // its line before 2.2.0; "": it is new
    const char* circle;  // from 2.2.0 to 2.5.2; "": it was no dealership
    const char* now;     // since 2.5.3, with its border
};
static constexpr ShippedRoom SHIPPED[] = {
    {"Status Auto Imports | -583.5 | 1456.0 | 2.0 | 45", "Status Auto Imports | -550.0 | 1452.0 | 2.0 | 35",
     "Status Auto Imports | -550.0 | 1452.0 | 2.0 | 61 | -563.3 1422.5, -575.0 1434.2, -576.0 1438.2, -602.3 1465.2, -596.8 1470.2, -601.8 1475.5, -559.8 1510.2, -521.8 1473.1, -521.0 1464.5"},
    {"Marlin Motors | -1636.6 | -1745.4 | 4.4 | 45", "Marlin Motors | -1631.7 | -1750.6 | 4.4 | 35",
     "Marlin Motors | -1631.7 | -1750.6 | 4.4 | 72 | -1653.7 -1759.1, -1655.1 -1754.5, -1661.5 -1750.2, -1666.3 -1722.5, -1663.6 -1714.2, -1628.6 -1694.1, -1610.2 -1687.8, -1602.7 -1687.2, -1595.1 -1691.6, -1591.9 -1695.9, -1584.2 -1730.5, -1591.5 -1733.4, -1596.6 -1737.5, -1600.8 -1746.2, -1625.4 -1752.4, -1641.3 -1755.9, -1646.8 -1758.6, -1649.3 -1760.6"},
    {"\xC3\x9C" "bermacht | -1587.6 | -1875.1 | 4.0 | 45", "\xC3\x9C" "bermacht | -1625.0 | -1881.0 | 4.0 | 45",
     "\xC3\x9C" "bermacht | -1625.0 | -1881.0 | 4.0 | 80 | -1641.1 -1850.4, -1636.6 -1879.8, -1633.4 -1880.0, -1633.0 -1892.4, -1632.8 -1909.9, -1632.2 -1915.2, -1614.9 -1920.3, -1596.2 -1918.7, -1595.0 -1932.4, -1562.8 -1928.7, -1564.4 -1911.8, -1572.1 -1906.8, -1582.8 -1906.6, -1583.0 -1901.3, -1602.5 -1902.9, -1604.5 -1886.8, -1587.8 -1883.7, -1593.0 -1855.3, -1570.7 -1847.9, -1566.5 -1841.8, -1569.8 -1828.2, -1606.3 -1834.7, -1613.2 -1838.6, -1626.9 -1842.0, -1627.8 -1847.6"},
    {"Vapid | -1967.5 | -2320.5 | 4.0 | 45", "Vapid | -1987.5 | -2339.1 | 4.0 | 45",
     "Vapid | -1987.5 | -2339.1 | 4.0 | 65 | -1952.7 -2297.7, -1947.6 -2296.8, -1942.3 -2297.3, -1938.6 -2299.9, -1937.6 -2302.7, -1937.9 -2307.2, -1941.6 -2328.4, -1941.9 -2335.9, -1940.8 -2348.1, -1938.9 -2356.4, -1938.9 -2363.6, -1942.4 -2366.6, -1950.0 -2368.3, -1949.8 -2309.5"},
    {"Coil | -170.2 | 2118.5 | 0 | 45", "Coil | -170.0 | 2132.0 | 0 | 45",
     "Coil | -170.0 | 2132.0 | 0.0 | 16 | -157.0 2126.7, -157.6 2134.4, -159.6 2138.9, -163.2 2141.0, -181.3 2138.6, -180.1 2131.8, -178.8 2124.9, -171.7 2125.6"},
    {"VCA Motorsports | -1237.9 | 601.9 | 0 | 45", "", ""},
    {"Pfister Design | -440.1 | 1521.2 | 0 | 45", "", ""},
    {"Tim Vapid | -198.1 | 2235.5 | 0 | 45", "", ""},
    {"", "Sunrise Premium Autos | -1640.0 | -1799.0 | 0 | 30",
     "Sunrise Premium Autos | -1640.0 | -1799.0 | 0.0 | 64 | -1650.8 -1785.7, -1643.6 -1816.6, -1580.6 -1803.0, -1584.6 -1780.9, -1582.6 -1775.7, -1590.8 -1763.9, -1597.8 -1768.6, -1639.6 -1776.3"},
    {"", "Gallivanter | -1579.0 | -2320.0 | 0 | 45",
     "Gallivanter | -1587.0 | -2330.0 | 0.0 | 98 | -1615.8 -2406.2, -1592.5 -2410.5, -1587.2 -2365.7, -1599.4 -2364.4, -1599.1 -2294.8, -1575.5 -2295.3, -1574.9 -2341.1, -1566.8 -2336.6, -1552.8 -2287.0, -1546.6 -2242.7, -1561.8 -2243.3, -1568.7 -2279.9, -1562.8 -2281.0, -1563.6 -2284.5, -1571.9 -2283.4, -1614.6 -2293.2, -1615.0 -2319.1, -1614.1 -2339.3, -1613.2 -2371.1"},
    {"", "Karin | -1579.0 | -2182.0 | 0 | 45",
     "Karin | -1566.0 | -2165.0 | 0.0 | 107 | -1563.2 -2201.1, -1563.0 -2205.5, -1564.7 -2209.8, -1567.6 -2212.2, -1598.7 -2212.1, -1598.3 -2179.5, -1585.2 -2179.3, -1585.0 -2167.5, -1606.8 -2167.9, -1606.7 -2172.5, -1612.7 -2172.8, -1614.2 -2071.6, -1556.2 -2070.8, -1556.0 -2078.2, -1543.5 -2079.1, -1544.1 -2106.0, -1539.1 -2106.5, -1539.3 -2136.3, -1530.5 -2136.7, -1531.0 -2167.3, -1541.3 -2167.4, -1555.6 -2167.9"},
    {"", "Fontana Motorsports | -6325.1 | 280.1 | 6.9 | 45",
     "Fontana Motorsports | -6325.1 | 280.1 | 6.9 | 53 | -6352.4 255.3, -6293.2 241.3, -6291.9 317.5, -6309.4 322.1, -6308.0 328.0, -6315.5 330.1, -6324.3 330.8, -6338.2 327.5, -6343.8 322.1, -6346.8 316.7, -6348.7 309.8, -6350.2 303.7, -6352.1 295.4, -6356.2 275.5, -6357.1 272.3, -6358.1 267.5, -6351.3 265.4"},
};
// Written into the list once it was put right, so that what the user changes back by hand afterwards stays.
static constexpr const char* RENEWED = "# Список уже обновлён до 2.6.0, второй раз мод его не меняет.";
inline std::string shippedRooms() {
    std::string s = "# Автосалоны: название | x | y | z | радиус в метрах (зал вместе с площадкой). z = 0: любая высота.\n"
                    "# Дальше может стоять | x y, x y, x y: углы границы. Тогда круг не считается.\n"
                    "# Продаётся любая пустая стоящая машина внутри круга.\n"
                    "# Места взяты с карты gta6-maps.net (данные gtadb.org, CC BY 4.0).\n";
    for (const ShippedRoom& r : SHIPPED)
        if (*r.now) s += std::string(r.now) + "\n";
    return s + RENEWED + "\n";
}

// The user's list: the lines we shipped get their right places and borders, those that were no dealerships go, the ones new in 2.2.0
// are added to a list from before it. A line the user has changed stays as it is, but for the marks of Karin and Gallivanter: where
// those still stand at our old place, they go to the middle of the building. All this once: then RENEWED stands in the list.
inline std::string renewRooms(const std::string& text) {
    for (std::istringstream in(text); in;) {
        std::string l;
        if (std::getline(in, l) && trim(l) == RENEWED) return text;
    }
    std::string out;
    bool old = false;
    std::istringstream in(text);
    for (std::string l; std::getline(in, l);) {
        const std::string is = trim(l);
        const ShippedRoom* known = nullptr;
        for (const ShippedRoom& r : SHIPPED) {
            if (*r.was && is == r.was) old = true;
            if ((*r.was && is == r.was) || (*r.circle && is == r.circle)) known = &r;
        }
        if (known) {
            if (*known->now) out += std::string(known->now) + "\n";
            continue;
        }
        if (is == "# Эти три менее надёжны") continue;
        const std::vector<Showroom> mine = readShowrooms(l);
        bool moved = false;
        if (mine.size() == 1 && !mine[0].corners.empty())
            for (const ShippedRoom& r : SHIPPED) {
                if (!*r.now) continue;
                const Showroom was = readShowrooms(r.circle).at(0), now = readShowrooms(r.now).at(0);
                if (mine[0].name != now.name || flat(mine[0].at, was.at) > 0.2f || flat(was.at, now.at) < 0.2f) continue;
                Showroom m = mine[0];
                m.at.x = now.at.x;
                m.at.y = now.at.y;
                m.radius = reachOf(m);
                out += showroomLine(m) + "\n";
                moved = true;
            }
        if (!moved) out += l + "\n";
    }
    if (!old) return out + RENEWED + "\n";  // what is missing from a newer list was removed by the user
    const std::vector<Showroom> have = readShowrooms(out);
    for (const ShippedRoom& r : SHIPPED) {
        if (*r.was) continue;
        const Showroom fresh = readShowrooms(r.now).at(0), circle = readShowrooms(r.circle).at(0);
        bool there = false;  // the user may have added it already, under any name
        for (const Showroom& h : have) there = there || h.name == fresh.name || flat(h.at, circle.at) < 25;
        if (!there) out += std::string(r.now) + "\n";
    }
    return out + RENEWED + "\n";
}
