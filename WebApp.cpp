#include "WebApp.h"
#include "httplib.h"
#include <algorithm>
#include <sstream>
#include <iomanip>
#include <locale>

using namespace std;

namespace {
    string encodeHtmlEntities(const string& raw) {
        string out;
        out.reserve(raw.size() * 4);

        size_t i = 0;
        while (i < raw.size()) {
            unsigned char c = static_cast<unsigned char>(raw[i]);

            if (c < 0x80) {
                switch (c) {
                case '&':  out += "&amp;"; break;
                case '<':  out += "&lt;"; break;
                case '>':  out += "&gt;"; break;
                case '"':  out += "&quot;"; break;
                case '\'': out += "&#39;"; break;
                default:   out.push_back(static_cast<char>(c)); break;
                }
                ++i;
            }
            else if ((c & 0xE0) == 0xC0 && i + 1 < raw.size() &&
                (static_cast<unsigned char>(raw[i + 1]) & 0xC0) == 0x80) {
                unsigned char c1 = static_cast<unsigned char>(raw[i + 1]);
                unsigned int cp = ((c & 0x1F) << 6) | (c1 & 0x3F);
                out += "&#" + to_string(cp) + ";";
                i += 2;
            }
            else if ((c & 0xF0) == 0xE0 && i + 2 < raw.size() &&
                (static_cast<unsigned char>(raw[i + 1]) & 0xC0) == 0x80 &&
                (static_cast<unsigned char>(raw[i + 2]) & 0xC0) == 0x80) {
                unsigned char c1 = static_cast<unsigned char>(raw[i + 1]);
                unsigned char c2 = static_cast<unsigned char>(raw[i + 2]);
                unsigned int cp = ((c & 0x0F) << 12) | ((c1 & 0x3F) << 6) | (c2 & 0x3F);
                out += "&#" + to_string(cp) + ";";
                i += 3;
            }
            else if ((c & 0xF8) == 0xF0 && i + 3 < raw.size() &&
                (static_cast<unsigned char>(raw[i + 1]) & 0xC0) == 0x80 &&
                (static_cast<unsigned char>(raw[i + 2]) & 0xC0) == 0x80 &&
                (static_cast<unsigned char>(raw[i + 3]) & 0xC0) == 0x80) {
                unsigned char c1 = static_cast<unsigned char>(raw[i + 1]);
                unsigned char c2 = static_cast<unsigned char>(raw[i + 2]);
                unsigned char c3 = static_cast<unsigned char>(raw[i + 3]);
                unsigned int cp = ((c & 0x07) << 18) | ((c1 & 0x3F) << 12) |
                    ((c2 & 0x3F) << 6) | (c3 & 0x3F);
                out += "&#" + to_string(cp) + ";";
                i += 4;
            }
            else {
                unsigned int cp = 0;
                if (c >= 0xC0 && c <= 0xFF) {
                    cp = 0x0410 + (c - 0xC0);
                }
                else if (c == 0xA8) {
                    cp = 0x0401;
                }
                else if (c == 0xB8) {
                    cp = 0x0451;
                }
                else {
                    cp = c;
                }
                out += "&#" + to_string(cp) + ";";
                ++i;
            }
        }
        return out;
    }

    string deptToHtml(const string& dbPath) {
        if (dbPath == GIRLS_DB) {
            return "&#1054;&#1090;&#1076;&#1077;&#1083; &#1080;&#1075;&#1088;&#1091;&#1096;&#1077;&#1082; &#1076;&#1083;&#1103; &#1076;&#1077;&#1074;&#1086;&#1095;&#1077;&#1082;";
        }
        if (dbPath == BOYS_DB) {
            return "&#1054;&#1090;&#1076;&#1077;&#1083; &#1080;&#1075;&#1088;&#1091;&#1096;&#1077;&#1082; &#1076;&#1083;&#1103; &#1084;&#1072;&#1083;&#1100;&#1095;&#1080;&#1082;&#1086;&#1074;";
        }
        if (dbPath == COMMON_DB) {
            return "&#1054;&#1073;&#1097;&#1080;&#1081; &#1086;&#1090;&#1076;&#1077;&#1083; &#1080;&#1075;&#1088;&#1091;&#1096;&#1077;&#1082;";
        }
        return encodeHtmlEntities(dbPath);
    }

    string buildDashboardUrl(const string& msg, const string& searchType, const string& query, int ageFilter, int editIndex = -1) {
        ostringstream url;
        url << "/dashboard?";
        bool hasParam = false;
        auto addSep = [&]() { if (hasParam) url << "&"; hasParam = true; };

        if (!msg.empty()) { addSep(); url << "msg=" << msg; }
        if (!searchType.empty() && searchType != "name") { addSep(); url << "searchType=" << searchType; }
        if (!query.empty()) { addSep(); url << "query=" << query; }
        if (ageFilter >= 0) { addSep(); url << "age=" << ageFilter; }
        if (editIndex >= 0) { addSep(); url << "edit=" << editIndex; }

        string res = url.str();
        if (res.back() == '?') res.pop_back();
        return res;
    }

    string toyStyles() {
        return
            "<style>"
            ":root{"
            "--bg:#e4ecf7;"
            "--card:#ffffff;"
            "--ink:#231f38;"
            "--muted:#5f5a78;"
            "--coral:#ff5e62;"
            "--coral-dark:#e0464b;"
            "--sun:#ffb703;"
            "--sun-deep:#e59d00;"
            "--sky:#2b7fff;"
            "--sky-deep:#1963d8;"
            "--mint:#14b8a6;"
            "--mint-deep:#0d9488;"
            "--pink:#ff5c93;"
            "--pink-deep:#df3f77;"
            "--line:#dce4f0;"
            "--soft:#f7f9fc;"
            "--top-bg:linear-gradient(120deg,#eef4ff 0%,#f7f9fc 60%,#fff6e0 100%);"
            "--top-border:#cbd8ec;"
            "--th-bg:linear-gradient(180deg,#eef4ff,#dde8fa);"
            "}"
            "body.theme-girls{"
            "background:linear-gradient(135deg,#dfd3f5 0%,#ece4fa 50%,#e2dcf7 100%);"
            "--top-bg:linear-gradient(120deg,#f5e9ff 0%,#fde8f3 100%);"
            "--top-border:#dfb8e8;"
            "--th-bg:linear-gradient(180deg,#f8ecff,#eed8fa);"
            "}"
            "body.theme-boys{"
            "background:linear-gradient(135deg,#c9dffb 0%,#dcebfa 50%,#d2e6ff 100%);"
            "--top-bg:linear-gradient(120deg,#e3f0ff 0%,#eef7ff 100%);"
            "--top-border:#9ec5f8;"
            "--th-bg:linear-gradient(180deg,#e4f1ff,#cce3ff);"
            "}"
            "body.theme-common{"
            "background:linear-gradient(135deg,#c7ece5 0%,#ddf4ef 50%,#d0efe9 100%);"
            "--top-bg:linear-gradient(120deg,#dffaf4 0%,#ecfdf9 100%);"
            "--top-border:#96dfd1;"
            "--th-bg:linear-gradient(180deg,#e0f8f3,#c6f1e8);"
            "}"
            "body.theme-default{"
            "background:linear-gradient(135deg,#d8e2f0 0%,#e7edf6 50%,#dce6f4 100%);"
            "}"
            "*{box-sizing:border-box;}"
            "a{text-decoration:none;}"
            "body{font-family:'Segoe UI',Trebuchet MS,Arial,sans-serif;"
            "background:linear-gradient(135deg,#d8e2f0 0%,#e7edf6 50%,#dce6f4 100%);"
            "margin:0;padding:26px;color:var(--ink);min-height:100vh;}"
            ".login-body{display:flex;justify-content:center;align-items:center;padding:18px;"
            "background:linear-gradient(135deg,#cfe0f5 0%,#e3edf8 50%,#d2eee8 100%);}"
            ".login-card{background:var(--card);padding:34px 30px;border-radius:26px;"
            "box-shadow:0 20px 48px rgba(24,35,64,0.16);width:385px;border:2px solid var(--line);position:relative;}"
            ".toy-badge{display:inline-block;background:#eef4ff;color:var(--sky-deep);"
            "font-weight:800;font-size:12px;padding:6px 13px;border-radius:999px;border:1px solid #c5dafc;margin-bottom:12px;}"
            ".login-card h2{margin:0 0 6px;font-size:26px;font-weight:900;color:var(--ink);}"
            ".login-sub{margin:0 0 18px;font-size:13px;color:var(--muted);line-height:1.45;}"
            ".login-card input{width:100%;padding:12px 14px;margin:7px 0;border-radius:13px;"
            "border:2px solid var(--line);font-size:14px;background:#fafcff;transition:border-color 0.15s,box-shadow 0.15s;}"
            ".login-card input:focus{outline:none;border-color:var(--sky);box-shadow:0 0 0 3px rgba(43,127,255,0.16);}"
            ".btn{padding:9px 15px;border-radius:12px;border:none;font-weight:800;font-size:13px;"
            "cursor:pointer;background:linear-gradient(180deg,var(--sky),var(--sky-deep));color:#fff;"
            "box-shadow:0 3px 0 rgba(25,99,216,0.28);transition:transform 0.12s ease,filter 0.12s ease;}"
            ".btn:hover{transform:translateY(-1px);filter:brightness(1.04);}"
            ".btn:active{transform:translateY(1px);}"
            ".login-card .btn{width:100%;padding:13px;margin-top:10px;font-size:15px;"
            "background:linear-gradient(180deg,var(--sky),var(--sky-deep));"
            "box-shadow:0 4px 0 rgba(25,99,216,0.3);}"
            ".btn-sun{background:linear-gradient(180deg,#ffc837,var(--sun));color:#231f38;box-shadow:0 3px 0 rgba(229,157,0,0.32);}"
            ".btn-mint{background:linear-gradient(180deg,#2dd4bf,var(--mint));color:#fff;box-shadow:0 3px 0 rgba(13,148,136,0.3);}"
            ".btn-pink{background:linear-gradient(180deg,#ff7aa8,var(--pink));color:#fff;box-shadow:0 3px 0 rgba(223,63,119,0.3);}"
            ".btn-sky{background:linear-gradient(180deg,#4b96ff,var(--sky));color:#fff;box-shadow:0 3px 0 rgba(25,99,216,0.3);}"
            ".btn-ghost{background:#e9edf7;color:var(--ink);box-shadow:0 3px 0 rgba(95,90,120,0.16);}"
            ".btn-danger{background:linear-gradient(180deg,#ff5c77,#e63956);color:#fff;box-shadow:0 3px 0 rgba(190,30,60,0.28);}"
            ".err{background:#ffe5ec;border:2px solid #ff9ebb;color:#b5173b;"
            "padding:10px 13px;border-radius:13px;font-size:13px;font-weight:700;margin-bottom:12px;}"
            ".wrap{max-width:1180px;margin:0 auto;background:var(--card);padding:26px 28px;"
            "border-radius:28px;box-shadow:0 20px 50px rgba(24,35,64,0.14);border:2px solid rgba(255,255,255,0.85);}"
            ".top{display:flex;justify-content:space-between;align-items:center;flex-wrap:wrap;gap:14px;"
            "padding:18px 20px;margin-bottom:20px;border-radius:22px;"
            "background:var(--top-bg);border:2px solid var(--top-border);}"
            ".brand-title{font-size:24px;font-weight:900;color:var(--ink);margin:0 0 8px;letter-spacing:-0.3px;}"
            ".meta-row{display:flex;align-items:center;flex-wrap:wrap;gap:8px;font-size:13px;color:var(--muted);}"
            ".pill{display:inline-block;padding:5px 12px;border-radius:999px;font-weight:800;font-size:12px;"
            "background:#fff;color:var(--ink);border:2px solid var(--top-border);}"
            ".user-box{display:flex;align-items:center;gap:10px;font-size:13px;"
            "background:rgba(255,255,255,0.85);padding:8px 12px;border-radius:16px;border:1px solid var(--line);}"
            ".msg{padding:12px 16px;background:linear-gradient(90deg,#d1fae5,#e6fcf5);"
            "border:2px solid #6ee7b7;color:#065f46;border-radius:15px;margin-bottom:18px;font-weight:800;font-size:13px;}"
            ".panel{background:var(--soft);padding:16px 18px;border-radius:20px;"
            "margin-bottom:18px;border:2px solid var(--line);}"
            ".panel-edit{background:#eef6ff;border-color:#7ab6ff;box-shadow:0 8px 22px rgba(43,127,255,0.12);}"
            ".panel-title{display:block;font-weight:900;font-size:15px;color:var(--ink);margin-bottom:11px;}"
            ".dept-row{display:flex;flex-wrap:wrap;align-items:center;gap:10px;}"
            ".inline-form{display:inline-flex;flex-wrap:wrap;align-items:center;gap:8px;}"
            "input,select{padding:9px 12px;border-radius:12px;border:2px solid #d4deec;"
            "background:#fff;color:var(--ink);font-size:13px;font-weight:600;transition:border-color 0.15s,box-shadow 0.15s;}"
            "input::placeholder{color:#949ab0;font-weight:500;}"
            "input:focus,select:focus{outline:none;border-color:var(--sky);box-shadow:0 0 0 3px rgba(43,127,255,0.14);}"
            "table{width:100%;border-collapse:separate;border-spacing:0;margin-top:12px;"
            "border:2px solid var(--line);border-radius:18px;overflow:hidden;background:#fff;}"
            "th{background:var(--th-bg);color:var(--ink);font-weight:900;font-size:13px;"
            "padding:11px 13px;text-align:left;border-bottom:2px solid var(--line);}"
            "td{padding:11px 13px;border-bottom:1px solid #edf1f7;font-size:13px;vertical-align:middle;}"
            "tr:last-child td{border-bottom:none;}"
            "tr:nth-child(even) td{background:#fafcff;}"
            "tr:hover td{background:#f0f6ff;}"
            ".age-tag{display:inline-block;background:#e0f2fe;color:#075985;"
            "font-weight:800;padding:4px 10px;border-radius:999px;font-size:12px;border:1px solid #bae6fd;}"
            ".price-tag{display:inline-block;background:#dcfce7;color:#15803d;"
            "font-weight:900;padding:4px 10px;border-radius:999px;font-size:12px;border:1px solid #bbf7d0;}"
            ".empty-note{padding:16px 18px;background:#f8fafd;border:2px dashed #c8d5e8;"
            "border-radius:16px;color:var(--muted);font-size:14px;font-weight:600;}"
            "</style>";
    }
}

WebApplication::WebApplication(UserManager& users, ToyDatabaseManager& db)
    : userManager(users), dbManager(db), currentLogin(""), currentRole(ROLE_USER), authenticated(false) {
}

string WebApplication::renderLoginPage(const string& message) const {
    ostringstream html;
    html << "<!DOCTYPE html><html lang='ru'><head><meta charset='UTF-8'>"
        << "<title>&#1040;&#1074;&#1090;&#1086;&#1088;&#1080;&#1079;&#1072;&#1094;&#1080;&#1103; &mdash; &#1052;&#1072;&#1075;&#1072;&#1079;&#1080;&#1085; &#1080;&#1075;&#1088;&#1091;&#1096;&#1077;&#1082;</title>"
        << toyStyles()
        << "</head><body class='login-body'><div class='login-card'>"
        << "<div class='toy-badge'>&#1059;&#1095;&#1077;&#1090; &#1072;&#1089;&#1089;&#1086;&#1088;&#1090;&#1080;&#1084;&#1077;&#1085;&#1090;&#1072;</div>"
        << "<h2>&#1052;&#1080;&#1088; &#1080;&#1075;&#1088;&#1091;&#1096;&#1077;&#1082;</h2>"
        << "<p class='login-sub'>&#1042;&#1093;&#1086;&#1076; &#1074; &#1087;&#1072;&#1085;&#1077;&#1083;&#1100; &#1091;&#1087;&#1088;&#1072;&#1074;&#1083;&#1077;&#1085;&#1080;&#1103; &#1086;&#1090;&#1076;&#1077;&#1083;&#1072;&#1084;&#1080;</p>";
    if (!message.empty()) {
        html << "<div class='err'>" << encodeHtmlEntities(message) << "</div>";
    }
    html << "<form method='POST' action='/login'>"
        << "<input type='text' name='login' placeholder='&#1051;&#1086;&#1075;&#1080;&#1085;' required>"
        << "<input type='password' name='password' placeholder='&#1055;&#1072;&#1088;&#1086;&#1083;&#1100;' required>"
        << "<button type='submit' class='btn'>&#1042;&#1086;&#1081;&#1090;&#1080; &#1074; &#1089;&#1080;&#1089;&#1090;&#1077;&#1084;&#1091;</button>"
        << "</form></div></body></html>";
    return html.str();
}

string WebApplication::renderDashboard(const string& message, const string& searchType, const string& query, int ageFilter, int editIndex) const {
    bool isAdmin = (currentRole == ROLE_ADMIN);
    ostringstream html;
    html << "<!DOCTYPE html><html lang='ru'><head><meta charset='UTF-8'>"
        << "<title>&#1040;&#1089;&#1089;&#1086;&#1088;&#1090;&#1080;&#1084;&#1077;&#1085;&#1090; &#1076;&#1077;&#1090;&#1089;&#1082;&#1080;&#1093; &#1080;&#1075;&#1088;&#1091;&#1096;&#1077;&#1082;</title>"
        << toyStyles()
        << "</head><body class='";
    if (dbManager.isDbOpened()) {
        string cur = dbManager.getCurrentDbPath();
        if (cur == GIRLS_DB) html << "theme-girls";
        else if (cur == BOYS_DB) html << "theme-boys";
        else if (cur == COMMON_DB) html << "theme-common";
        else html << "theme-default";
    }
    else {
        html << "theme-default";
    }
    html << "'><div class='wrap'>";

    string deptLabel = dbManager.isDbOpened()
        ? deptToHtml(dbManager.getCurrentDbPath())
        : "&#1085;&#1077; &#1074;&#1099;&#1073;&#1088;&#1072;&#1085;";

    html << "<div class='top'><div>"
        << "<h1 class='brand-title'>&#1040;&#1089;&#1089;&#1086;&#1088;&#1090;&#1080;&#1084;&#1077;&#1085;&#1090; &#1076;&#1077;&#1090;&#1089;&#1082;&#1080;&#1093; &#1080;&#1075;&#1088;&#1091;&#1096;&#1077;&#1082;</h1>"
        << "<div class='meta-row'><span>&#1058;&#1077;&#1082;&#1091;&#1097;&#1080;&#1081; &#1086;&#1090;&#1076;&#1077;&#1083;:</span>"
        << "<span class='pill'>" << deptLabel << "</span></div></div>"
        << "<div class='user-box'><span>&#1042;&#1099; &#1074;&#1086;&#1096;&#1083;&#1080; &#1082;&#1072;&#1082;: <b>"
        << encodeHtmlEntities(currentLogin) << "</b></span>"
        << "<a href='/logout'><button type='button' class='btn btn-danger'>&#1042;&#1099;&#1081;&#1090;&#1080;</button></a></div></div>";

    if (!message.empty()) {
        html << "<div class='msg'>" << encodeHtmlEntities(message) << "</div>";
    }

    html << "<div class='panel'><span class='panel-title'>&#1054;&#1090;&#1076;&#1077;&#1083;&#1099; &#1084;&#1072;&#1075;&#1072;&#1079;&#1080;&#1085;&#1072;</span>"
        << "<div class='dept-row'>"
        << "<a href='/db/open?path=girls_toys.dat'><button type='button' class='btn btn-pink'>&#1044;&#1083;&#1103; &#1076;&#1077;&#1074;&#1086;&#1095;&#1077;&#1082;</button></a>"
        << "<a href='/db/open?path=boys_toys.dat'><button type='button' class='btn btn-sky'>&#1044;&#1083;&#1103; &#1084;&#1072;&#1083;&#1100;&#1095;&#1080;&#1082;&#1086;&#1074;</button></a>"
        << "<a href='/db/open?path=common_toys.dat'><button type='button' class='btn btn-mint'>&#1054;&#1073;&#1097;&#1080;&#1081; &#1086;&#1090;&#1076;&#1077;&#1083;</button></a>";

    if (isAdmin) {
        html << "<form method='POST' action='/db/action' class='inline-form'>"
            << "<input type='text' name='path' placeholder='&#1060;&#1072;&#1081;&#1083; &#1041;&#1044; (&#1085;&#1072;&#1087;&#1088;&#1080;&#1084;&#1077;&#1088;, baby_toys.dat)' required>"
            << "<button type='submit' name='op' value='create' class='btn btn-sun'>&#1057;&#1086;&#1079;&#1076;&#1072;&#1090;&#1100;</button>"
            << "<button type='submit' name='op' value='open' class='btn'>&#1054;&#1090;&#1082;&#1088;&#1099;&#1090;&#1100;</button>"
            << "<button type='submit' name='op' value='delete' class='btn btn-danger'>&#1059;&#1076;&#1072;&#1083;&#1080;&#1090;&#1100;</button>"
            << "</form>";
    }
    html << "</div></div>";

    html << "<div class='panel'><span class='panel-title'>&#1055;&#1086;&#1076;&#1073;&#1086;&#1088; &#1080; &#1089;&#1086;&#1088;&#1090;&#1080;&#1088;&#1086;&#1074;&#1082;&#1072; &#1080;&#1075;&#1088;&#1091;&#1096;&#1077;&#1082;</span>"
        << "<div class='dept-row'>"
        << "<form method='GET' action='/dashboard' class='inline-form'>"
        << "<select name='searchType'>"
        << "<option value='name'" << (searchType == "name" ? " selected" : "") << ">&#1055;&#1086; &#1085;&#1072;&#1079;&#1074;&#1072;&#1085;&#1080;&#1102;</option>"
        << "<option value='manufacturer'" << (searchType == "manufacturer" ? " selected" : "") << ">&#1055;&#1086; &#1080;&#1079;&#1075;&#1086;&#1090;&#1086;&#1074;&#1080;&#1090;&#1077;&#1083;&#1102;</option>"
        << "<option value='age'" << (searchType == "age" ? " selected" : "") << ">&#1055;&#1086; &#1084;&#1080;&#1085;. &#1074;&#1086;&#1079;&#1088;&#1072;&#1089;&#1090;&#1091;</option>"
        << "</select>"
        << "<input type='text' name='query' value='" << encodeHtmlEntities(query) << "' placeholder='&#1053;&#1072;&#1087;&#1088;&#1080;&#1084;&#1077;&#1088;, &#1082;&#1086;&#1085;&#1089;&#1090;&#1088;&#1091;&#1082;&#1090;&#1086;&#1088;'>"
        << "<span>&#1042;&#1086;&#1079;&#1088;&#1072;&#1089;&#1090; x:</span>"
        << "<input type='number' name='age' min='0' max='100' style='width:82px;' value='"
        << (ageFilter >= 0 ? to_string(ageFilter) : "") << "'>"
        << "<button type='submit' class='btn'>&#1053;&#1072;&#1081;&#1090;&#1080;</button>"
        << "<a href='/dashboard'><button type='button' class='btn btn-ghost'>&#1057;&#1073;&#1088;&#1086;&#1089;</button></a>"
        << "</form>";

    html << "<form method='POST' action='/toys/sort' class='inline-form'>"
        << "<select name='mode'>"
        << "<option value='1'>&#1057;&#1086;&#1088;&#1090;&#1080;&#1088;&#1086;&#1074;&#1082;&#1072;: &#1087;&#1086; &#1085;&#1072;&#1079;&#1074;&#1072;&#1085;&#1080;&#1102;</option>"
        << "<option value='2'>&#1057;&#1086;&#1088;&#1090;&#1080;&#1088;&#1086;&#1074;&#1082;&#1072;: &#1087;&#1086; &#1094;&#1077;&#1085;&#1077;</option>"
        << "<option value='3'>&#1057;&#1086;&#1088;&#1090;&#1080;&#1088;&#1086;&#1074;&#1082;&#1072;: &#1087;&#1086; &#1082;&#1086;&#1083;&#1080;&#1095;&#1077;&#1089;&#1090;&#1074;&#1091;</option>"
        << "<option value='4'>&#1057;&#1086;&#1088;&#1090;&#1080;&#1088;&#1086;&#1074;&#1082;&#1072;: &#1087;&#1086; &#1074;&#1086;&#1079;&#1088;&#1072;&#1089;&#1090;&#1091;</option>"
        << "</select><button type='submit' class='btn btn-sun'>&#1055;&#1088;&#1080;&#1084;&#1077;&#1085;&#1080;&#1090;&#1100;</button></form></div></div>";

    if (isAdmin) {
        html << "<div class='panel'><span class='panel-title'>&#1053;&#1086;&#1074;&#1072;&#1103; &#1080;&#1075;&#1088;&#1091;&#1096;&#1082;&#1072; &#1074; &#1072;&#1089;&#1089;&#1086;&#1088;&#1090;&#1080;&#1084;&#1077;&#1085;&#1090;</span>"
            << "<form method='POST' action='/toys/add' class='inline-form'>"
            << "<input type='text' name='name' placeholder='&#1053;&#1072;&#1079;&#1074;&#1072;&#1085;&#1080;&#1077; &#1080;&#1075;&#1088;&#1091;&#1096;&#1082;&#1080;' required>"
            << "<input type='number' step='0.01' min='0' name='price' placeholder='&#1062;&#1077;&#1085;&#1072;' style='width:105px;' required>"
            << "<input type='text' name='manufacturer' placeholder='&#1048;&#1079;&#1075;&#1086;&#1090;&#1086;&#1074;&#1080;&#1090;&#1077;&#1083;&#1100;' required>"
            << "<input type='number' min='0' name='quantity' placeholder='&#1064;&#1090;.' style='width:85px;' required>"
            << "<input type='number' min='0' max='100' name='minAge' placeholder='&#1042;&#1086;&#1079;&#1088;&#1072;&#1089;&#1090;' style='width:95px;' required>"
            << "<button type='submit' class='btn btn-mint'>&#1044;&#1086;&#1073;&#1072;&#1074;&#1080;&#1090;&#1100;</button>"
            << "</form></div>";
    }

    if (!dbManager.isDbOpened()) {
        html << "<div class='empty-note'>&#1041;&#1072;&#1079;&#1072; &#1076;&#1072;&#1085;&#1085;&#1099;&#1093; &#1085;&#1077; &#1086;&#1090;&#1082;&#1088;&#1099;&#1090;&#1072;. &#1042;&#1099;&#1073;&#1077;&#1088;&#1080;&#1090;&#1077; &#1086;&#1090;&#1076;&#1077;&#1083; &#1085;&#1072;&#1076; &#1090;&#1072;&#1073;&#1083;&#1080;&#1094;&#1077;&#1081;.</div>";
    }
    else {
        const auto& allToys = dbManager.getToys();

        if (isAdmin && editIndex >= 0 && static_cast<size_t>(editIndex) < allToys.size()) {
            const Toy& target = allToys[static_cast<size_t>(editIndex)];
            ostringstream editPrice;
            editPrice.imbue(locale::classic());
            editPrice << fixed << setprecision(2) << target.getPrice();

            html << "<div class='panel panel-edit'><span class='panel-title'>&#1056;&#1077;&#1076;&#1072;&#1082;&#1090;&#1080;&#1088;&#1086;&#1074;&#1072;&#1085;&#1080;&#1077; &#1087;&#1086;&#1079;&#1080;&#1094;&#1080;&#1080; &#8470;" << (editIndex + 1) << "</span>"
                << "<form method='POST' action='/toys/edit' class='inline-form'>"
                << "<input type='hidden' name='index' value='" << editIndex << "'>"
                << "<input type='hidden' name='searchType' value='" << encodeHtmlEntities(searchType) << "'>"
                << "<input type='hidden' name='query' value='" << encodeHtmlEntities(query) << "'>"
                << "<input type='hidden' name='age' value='" << (ageFilter >= 0 ? to_string(ageFilter) : "") << "'>"
                << "<input type='text' name='name' value='" << encodeHtmlEntities(target.getName()) << "' placeholder='&#1053;&#1072;&#1079;&#1074;&#1072;&#1085;&#1080;&#1077;' required>"
                << "<input type='number' step='0.01' min='0' name='price' value='" << editPrice.str() << "' placeholder='&#1062;&#1077;&#1085;&#1072;' style='width:105px;' required>"
                << "<input type='text' name='manufacturer' value='" << encodeHtmlEntities(target.getManufacturer()) << "' placeholder='&#1048;&#1079;&#1075;&#1086;&#1090;&#1086;&#1074;&#1080;&#1090;&#1077;&#1083;&#1100;' required>"
                << "<input type='number' min='0' name='quantity' value='" << target.getQuantity() << "' placeholder='&#1064;&#1090;.' style='width:85px;' required>"
                << "<input type='number' min='0' max='100' name='minAge' value='" << target.getMinAge() << "' placeholder='&#1042;&#1086;&#1079;&#1088;&#1072;&#1089;&#1090;' style='width:95px;' required>"
                << "<button type='submit' class='btn btn-mint'>&#1057;&#1086;&#1093;&#1088;&#1072;&#1085;&#1080;&#1090;&#1100;</button>"
                << "<a href='" << encodeHtmlEntities(buildDashboardUrl("", searchType, query, ageFilter, -1)) << "'>"
                << "<button type='button' class='btn btn-ghost'>&#1054;&#1090;&#1084;&#1077;&#1085;&#1072;</button></a>"
                << "</form></div>";
        }

        vector<Toy> list = dbManager.filterToys(searchType, query, ageFilter);
        if (list.empty()) {
            html << "<div class='empty-note'>&#1055;&#1086;&#1076;&#1093;&#1086;&#1076;&#1103;&#1097;&#1080;&#1077; &#1080;&#1075;&#1088;&#1091;&#1096;&#1082;&#1080; &#1085;&#1077; &#1085;&#1072;&#1081;&#1076;&#1077;&#1085;&#1099;.</div>";
        }
        else {
            html << "<table><tr><th>&#8470;</th><th>&#1048;&#1075;&#1088;&#1091;&#1096;&#1082;&#1072;</th><th>"
                << "&#1062;&#1077;&#1085;&#1072;</th><th>&#1048;&#1079;&#1075;&#1086;&#1090;&#1086;&#1074;&#1080;&#1090;&#1077;&#1083;&#1100;</th><th>"
                << "&#1053;&#1072;&#1083;&#1080;&#1095;&#1080;&#1077;</th><th>&#1042;&#1086;&#1079;&#1088;&#1072;&#1089;&#1090;</th>";
            if (isAdmin) html << "<th>&#1044;&#1077;&#1081;&#1089;&#1090;&#1074;&#1080;&#1103;</th>";
            html << "</tr>";

            for (size_t i = 0; i < list.size(); ++i) {
                size_t realIdx = i;
                for (size_t j = 0; j < allToys.size(); ++j) {
                    if (allToys[j].serialize() == list[i].serialize()) {
                        realIdx = j;
                        break;
                    }
                }
                ostringstream pStr;
                pStr.imbue(locale::classic());
                pStr << fixed << setprecision(2) << list[i].getPrice();

                html << "<tr><td>" << (i + 1) << "</td>"
                    << "<td><b>" << encodeHtmlEntities(list[i].getName()) << "</b></td>"
                    << "<td><span class='price-tag'>" << pStr.str() << "</span></td>"
                    << "<td>" << encodeHtmlEntities(list[i].getManufacturer()) << "</td>"
                    << "<td>" << list[i].getQuantity() << " &#1096;&#1090;.</td>"
                    << "<td><span class='age-tag'>" << list[i].getMinAge() << "+</span></td>";

                if (isAdmin) {
                    string editUrl = buildDashboardUrl("", searchType, query, ageFilter, static_cast<int>(realIdx));
                    html << "<td><div class='inline-form'>"
                        << "<a href='" << encodeHtmlEntities(editUrl) << "'><button type='button' class='btn btn-sun'>&#1056;&#1077;&#1076;.</button></a>"
                        << "<form method='POST' action='/toys/delete' class='inline-form'>"
                        << "<input type='hidden' name='index' value='" << realIdx << "'>"
                        << "<button type='submit' class='btn btn-danger'>&#1059;&#1076;&#1072;&#1083;&#1080;&#1090;&#1100;</button></form></div></td>";
                }
                html << "</tr>";
            }
            html << "</table>";
        }
    }

    if (isAdmin) {
        html << "<div class='panel' style='margin-top:24px;'><span class='panel-title'>&#1059;&#1095;&#1077;&#1090;&#1085;&#1099;&#1077; &#1079;&#1072;&#1087;&#1080;&#1089;&#1080; &#1089;&#1086;&#1090;&#1088;&#1091;&#1076;&#1085;&#1080;&#1082;&#1086;&#1074; &#1080; &#1087;&#1086;&#1083;&#1100;&#1079;&#1086;&#1074;&#1072;&#1090;&#1077;&#1083;&#1077;&#1081;</span>"
            << "<form method='POST' action='/users/add' class='inline-form'>"
            << "<input type='text' name='login' placeholder='&#1051;&#1086;&#1075;&#1080;&#1085;' required>"
            << "<input type='password' name='password' placeholder='&#1055;&#1072;&#1088;&#1086;&#1083;&#1100;' required>"
            << "<select name='role'><option value='0'>&#1055;&#1086;&#1083;&#1100;&#1079;&#1086;&#1074;&#1072;&#1090;&#1077;&#1083;&#1100;"
            << "</option><option value='1'>&#1040;&#1076;&#1084;&#1080;&#1085;&#1080;&#1089;&#1090;&#1088;&#1072;&#1090;&#1086;&#1088;</option></select>"
            << "<button type='submit' class='btn btn-mint'>&#1044;&#1086;&#1073;&#1072;&#1074;&#1080;&#1090;&#1100; &#1087;&#1086;&#1083;&#1100;&#1079;&#1086;&#1074;&#1072;&#1090;&#1077;&#1083;&#1103;</button></form>"
            << "<table><tr><th>&#8470;</th><th>&#1051;&#1086;&#1075;&#1080;&#1085;</th><th>"
            << "&#1056;&#1086;&#1083;&#1100;</th><th>&#1061;&#1077;&#1096; &#1087;&#1072;&#1088;&#1086;&#1083;&#1103;</th><th>"
            << "&#1044;&#1077;&#1081;&#1089;&#1090;&#1074;&#1080;&#1077;</th></tr>";

        const auto& users = userManager.getAllUsers();
        for (size_t i = 0; i < users.size(); ++i) {
            html << "<tr><td>" << (i + 1) << "</td>"
                << "<td><b>" << encodeHtmlEntities(users[i].getLogin()) << "</b></td>"
                << "<td><span class='pill'>" << (users[i].getRole() == ROLE_ADMIN
                    ? "&#1040;&#1076;&#1084;&#1080;&#1085;&#1080;&#1089;&#1090;&#1088;&#1072;&#1090;&#1086;&#1088;"
                    : "&#1055;&#1086;&#1083;&#1100;&#1079;&#1086;&#1074;&#1072;&#1090;&#1077;&#1083;&#1100;") << "</span></td>"
                << "<td>" << encodeHtmlEntities(users[i].getPasswordHash()) << "</td><td>";
            if (users[i].getLogin() != currentLogin) {
                html << "<form method='POST' action='/users/delete' class='inline-form'>"
                    << "<input type='hidden' name='index' value='" << i << "'>"
                    << "<button type='submit' class='btn btn-danger'>&#1059;&#1076;&#1072;&#1083;&#1080;&#1090;&#1100;</button></form>";
            }
            html << "</td></tr>";
        }
        html << "</table></div>";
    }

    html << "</div></body></html>";
    return html.str();
}

void WebApplication::run(int port) {
    httplib::Server svr;

    svr.Get("/", [this](const httplib::Request&, httplib::Response& res) {
        lock_guard<mutex> lock(stateMutex);
        if (authenticated) {
            res.set_redirect("/dashboard");
        }
        else {
            res.set_content(renderLoginPage(), "text/html; charset=utf-8");
        }
        });

    svr.Post("/login", [this](const httplib::Request& req, httplib::Response& res) {
        lock_guard<mutex> lock(stateMutex);
        string login = req.get_param_value("login");
        string pass = req.get_param_value("password");
        const User* u = userManager.authenticate(login, pass);
        if (!u) {
            res.set_content(renderLoginPage("Неверный логин или пароль."), "text/html; charset=utf-8");
            return;
        }
        authenticated = true;
        currentLogin = u->getLogin();
        currentRole = u->getRole();
        if (!dbManager.isDbOpened()) {
            dbManager.openDatabase(COMMON_DB);
        }
        res.set_redirect("/dashboard");
        });

    svr.Get("/logout", [this](const httplib::Request&, httplib::Response& res) {
        lock_guard<mutex> lock(stateMutex);
        authenticated = false;
        currentLogin.clear();
        res.set_redirect("/");
        });

    svr.Get("/dashboard", [this](const httplib::Request& req, httplib::Response& res) {
        lock_guard<mutex> lock(stateMutex);
        if (!authenticated) {
            res.set_redirect("/");
            return;
        }
        string msg = req.has_param("msg") ? req.get_param_value("msg") : "";
        string sType = req.has_param("searchType") ? req.get_param_value("searchType") : "name";
        string query = req.has_param("query") ? req.get_param_value("query") : "";
        int age = -1;
        if (req.has_param("age") && !req.get_param_value("age").empty()) {
            try { age = stoi(req.get_param_value("age")); }
            catch (...) { age = -1; }
        }
        int editIdx = -1;
        if (req.has_param("edit") && !req.get_param_value("edit").empty()) {
            try { editIdx = stoi(req.get_param_value("edit")); }
            catch (...) { editIdx = -1; }
        }
        res.set_content(renderDashboard(msg, sType, query, age, editIdx), "text/html; charset=utf-8");
        });

    svr.Get("/db/open", [this](const httplib::Request& req, httplib::Response& res) {
        lock_guard<mutex> lock(stateMutex);
        if (!authenticated) { res.set_redirect("/"); return; }
        string path = req.get_param_value("path");
        bool ok = dbManager.openDatabase(path);
        res.set_redirect(ok ? "/dashboard?msg=OK" : "/dashboard?msg=Error");
        });

    svr.Post("/db/action", [this](const httplib::Request& req, httplib::Response& res) {
        lock_guard<mutex> lock(stateMutex);
        if (!authenticated || currentRole != ROLE_ADMIN) { res.set_redirect("/"); return; }
        string path = req.get_param_value("path");
        string op = req.get_param_value("op");
        bool ok = false;
        if (op == "create") ok = dbManager.createDatabase(path);
        else if (op == "open") ok = dbManager.openDatabase(path);
        else if (op == "delete") ok = dbManager.deleteDatabase(path);
        res.set_redirect(ok ? "/dashboard?msg=OK" : "/dashboard?msg=Error");
        });

    svr.Post("/toys/add", [this](const httplib::Request& req, httplib::Response& res) {
        lock_guard<mutex> lock(stateMutex);
        if (!authenticated || currentRole != ROLE_ADMIN) { res.set_redirect("/"); return; }
        try {
            string name = req.get_param_value("name");
            string priceStr = req.get_param_value("price");
            replace(priceStr.begin(), priceStr.end(), ',', '.');
            stringstream ps(priceStr);
            ps.imbue(locale::classic());
            double price = 0.0;
            if (!(ps >> price) || price < 0.0) {
                res.set_redirect("/dashboard?msg=Error");
                return;
            }
            string m = req.get_param_value("manufacturer");
            int q = stoi(req.get_param_value("quantity"));
            int a = stoi(req.get_param_value("minAge"));
            if (name.empty() || m.empty() || q < 0 || a < 0) {
                res.set_redirect("/dashboard?msg=Error");
                return;
            }
            bool ok = dbManager.addToy(Toy(name, price, m, q, a));
            res.set_redirect(ok ? "/dashboard?msg=OK" : "/dashboard?msg=Error");
        }
        catch (...) {
            res.set_redirect("/dashboard?msg=Error");
        }
        });

    svr.Post("/toys/edit", [this](const httplib::Request& req, httplib::Response& res) {
        lock_guard<mutex> lock(stateMutex);
        if (!authenticated || currentRole != ROLE_ADMIN) { res.set_redirect("/"); return; }

        string sType = req.has_param("searchType") ? req.get_param_value("searchType") : "name";
        string query = req.has_param("query") ? req.get_param_value("query") : "";
        int age = -1;
        if (req.has_param("age") && !req.get_param_value("age").empty()) {
            try { age = stoi(req.get_param_value("age")); }
            catch (...) { age = -1; }
        }

        try {
            size_t idx = static_cast<size_t>(stoul(req.get_param_value("index")));
            string name = req.get_param_value("name");
            string priceStr = req.get_param_value("price");
            replace(priceStr.begin(), priceStr.end(), ',', '.');
            stringstream ps(priceStr);
            ps.imbue(locale::classic());
            double price = 0.0;
            if (!(ps >> price) || price < 0.0) {
                res.set_redirect(buildDashboardUrl("Error", sType, query, age, -1));
                return;
            }
            string m = req.get_param_value("manufacturer");
            int q = stoi(req.get_param_value("quantity"));
            int a = stoi(req.get_param_value("minAge"));
            if (name.empty() || m.empty() || q < 0 || a < 0) {
                res.set_redirect(buildDashboardUrl("Error", sType, query, age, -1));
                return;
            }

            bool ok = dbManager.editToy(idx, Toy(name, price, m, q, a));
            res.set_redirect(buildDashboardUrl(ok ? "OK" : "Error", sType, query, age, -1));
        }
        catch (...) {
            res.set_redirect(buildDashboardUrl("Error", sType, query, age, -1));
        }
        });

    svr.Post("/toys/delete", [this](const httplib::Request& req, httplib::Response& res) {
        lock_guard<mutex> lock(stateMutex);
        if (!authenticated || currentRole != ROLE_ADMIN) { res.set_redirect("/"); return; }
        try {
            size_t idx = static_cast<size_t>(stoul(req.get_param_value("index")));
            bool ok = dbManager.deleteToy(idx);
            res.set_redirect(ok ? "/dashboard?msg=OK" : "/dashboard?msg=Error");
        }
        catch (...) {
            res.set_redirect("/dashboard?msg=Error");
        }
        });

    svr.Post("/toys/sort", [this](const httplib::Request& req, httplib::Response& res) {
        lock_guard<mutex> lock(stateMutex);
        if (!authenticated) { res.set_redirect("/"); return; }
        try {
            int mode = stoi(req.get_param_value("mode"));
            dbManager.sortToys(mode);
            res.set_redirect("/dashboard?msg=OK");
        }
        catch (...) {
            res.set_redirect("/dashboard");
        }
        });

    svr.Post("/users/add", [this](const httplib::Request& req, httplib::Response& res) {
        lock_guard<mutex> lock(stateMutex);
        if (!authenticated || currentRole != ROLE_ADMIN) { res.set_redirect("/"); return; }
        string err;
        int role = stoi(req.get_param_value("role"));
        bool ok = userManager.addUser(req.get_param_value("login"), req.get_param_value("password"), role, err);
        res.set_redirect(ok ? "/dashboard?msg=OK" : "/dashboard?msg=Error");
        });

    svr.Post("/users/delete", [this](const httplib::Request& req, httplib::Response& res) {
        lock_guard<mutex> lock(stateMutex);
        if (!authenticated || currentRole != ROLE_ADMIN) { res.set_redirect("/"); return; }
        string err;
        size_t idx = static_cast<size_t>(stoul(req.get_param_value("index")));
        bool ok = userManager.deleteUser(idx, currentLogin, err);
        res.set_redirect(ok ? "/dashboard?msg=OK" : "/dashboard?msg=Error");
        });

    svr.listen("0.0.0.0", port);
}