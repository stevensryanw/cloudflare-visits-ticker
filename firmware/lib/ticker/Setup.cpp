#include "Setup.h"
#include <ArduinoJson.h>
#include <algorithm>
#include <cctype>
#include <cstring>
#include "Format.h"

namespace {

constexpr size_t MAX_CHOICE = 3500;  // the board stores up to 4000 bytes in one text

std::string trimmed(const std::string& s) {
  const size_t from = s.find_first_not_of(" \t\r\n");
  return from == std::string::npos ? "" : s.substr(from, s.find_last_not_of(" \t\r\n") - from + 1);
}

// Printable ASCII without spaces: safe inside a web request.
bool plain(const std::string& s) {
  return std::all_of(s.begin(), s.end(), [](unsigned char c) { return c > 32 && c < 127; });
}

template <size_t N>
void copy(char (&to)[N], const std::string& from) {
  memset(to, 0, N);
  memcpy(to, from.data(), std::min(from.size(), N - 1));
}

std::string hex(const uint8_t* bytes, size_t count, const char* digits) {
  std::string out;
  for (size_t i = 0; i < count; i++) (out += digits[bytes[i] >> 4]) += digits[bytes[i] & 15];
  return out;
}

std::string encoded(const std::string& name) {
  std::string out;
  for (const char& c : name) {
    const auto byte = static_cast<uint8_t>(c);
    if (byte < 128 && (isalnum(byte) || strchr("-._", byte)) && byte) out += c;
    else out += "%" + hex(&byte, 1, "0123456789ABCDEF");
  }
  return out;
}

std::string page(const char* title, const std::string& problem, const std::string& body) {
  std::string out = R"(<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Ticker setup</title><style>:root{color-scheme:light dark}body{font:17px/1.45 system-ui;max-width:28rem;margin:auto;padding:20px}
label{display:block;margin:18px 0 6px;font-weight:600}h2{font-size:1.1rem;margin:28px 0 6px}p{margin:6px 0 12px}
input,select,button,.go{font:inherit;width:100%;box-sizing:border-box;padding:12px;border-radius:10px;border:1px solid #888}
button,.go{display:block;margin-top:16px;background:#0b62d6;color:#fff;border:0;font-weight:600;text-align:center;text-decoration:none}
.quiet{background:none;color:inherit;border:1px solid #888}small{display:block;margin-top:6px;opacity:.75}
.bad{border-left:4px solid #d33;padding-left:12px}summary{margin-top:24px;padding:8px 0}
.site{display:flex;gap:12px;align-items:center;margin:0;padding:12px 0;border-bottom:1px solid #8885;font-weight:400}
.site input{width:22px;height:22px;flex:none}.site b{flex:1;font-weight:400;overflow-wrap:anywhere}.site small{margin:0}</style><h1>)";
  out += std::string(title) + "</h1>";
  if (!problem.empty()) out += "<p class=bad role=alert>" + escapeHtml(problem) + "</p>";
  return out + body + "</html>";
}

std::string codeField(const std::string& code) { return "<input type=\"hidden\" name=\"c\" value=\"" + escapeHtml(code) + "\">"; }

}  // namespace

const char* applyWifi(const std::string& ssid, const std::string& password, const Settings& saved, Settings& out) {
  std::string used = password;
  if (ssid.empty()) return "Choose your Wi-Fi network.";
  if (ssid.size() >= sizeof out.ssid) return "That network name is too long.";
  if (used.empty() && ssid == saved.ssid) used = saved.password;
  if (!used.empty() && (used.size() < 8 || used.size() >= sizeof out.password)) return "A Wi-Fi password has 8 to 64 characters.";
  Settings next = saved;
  copy(next.ssid, ssid);
  copy(next.password, used);
  out = next;
  return nullptr;
}

Settings wifiDraft(const std::string& ssid, const std::string& password, const Settings& before) {
  Settings out = before;
  if (!ssid.empty() && ssid.size() < sizeof out.ssid) {
    if (ssid != before.ssid) copy(out.password, "");
    copy(out.ssid, ssid);
  }
  if (!password.empty()) copy(out.password, "");  // it may be the mistake
  return out;
}

const char* applyWorker(const std::string& url, const std::string& typedKey, const std::string& ownKey, const Settings& saved,
                        Settings& out) {
  std::string host = trimmed(url);
  std::transform(host.begin(), host.end(), host.begin(), [](unsigned char c) { return tolower(c); });
  if (host.empty()) return "Paste your Worker's address.";
  if (host.rfind("https://", 0) == 0) host = host.substr(8);
  while (!host.empty() && host.back() == '/') host.pop_back();
  const bool valid = host.find('.') != std::string::npos &&
                     std::all_of(host.begin(), host.end(), [](unsigned char c) { return isalnum(c) || c == '.' || c == '-'; });
  if (!valid) return "That isn't a Worker address. It looks like https://visits-ticker.your-name.workers.dev";
  const std::string address = "https://" + host;
  if (address.size() >= sizeof out.url) return "That Worker address is too long.";

  std::string key = trimmed(typedKey);
  if (key.empty()) key = address == saved.url && saved.key[0] ? saved.key : ownKey;
  if (key.empty() || key.size() >= sizeof out.key || !plain(key)) return "That device key isn't valid.";
  Settings next = saved;
  copy(next.url, address);
  copy(next.key, key);
  out = next;
  return nullptr;
}

const char* applySites(const std::vector<std::string>& names, std::string& out) {
  if (names.empty()) return "Choose at least one website.";
  std::string list;
  for (const std::string& name : names) list += (list.empty() ? "" : ",") + encoded(name);
  if (list.size() > MAX_CHOICE) return "That's more websites than the ticker can remember. Choose fewer.";
  out = list;
  return nullptr;
}

const char* applyZone(const std::string& zone, std::string& out) {
  const bool valid = !zone.empty() && zone.size() <= 64 &&
                     std::all_of(zone.begin(), zone.end(), [](unsigned char c) { return c < 128 && (isalnum(c) || strchr("/_+-", c)); });
  if (!valid) return "Choose your time zone.";
  out = zone;
  return nullptr;
}

bool isChosen(const std::string& chosen, const SiteChoice& site) {
  if (chosen.empty()) return site.v24 > 0;
  return ("," + chosen + ",").find("," + encoded(site.name) + ",") != std::string::npos;
}

std::string stillChosen(const std::string& chosen, const std::vector<SiteChoice>& sites) {
  if (chosen.empty()) return "";
  return std::any_of(sites.begin(), sites.end(), [&](const SiteChoice& site) { return isChosen(chosen, site); }) ? chosen : "";
}

std::string workerReason(const std::string& json) {
  JsonDocument doc;
  if (deserializeJson(doc, json)) return "";
  return doc["error"] | "";
}

bool parseSites(const char* json, std::vector<SiteChoice>& out) {
  JsonDocument doc;
  if (deserializeJson(doc, json) || !doc["sites"].is<JsonArrayConst>()) return false;
  std::vector<SiteChoice> next;
  for (JsonObjectConst site : doc["sites"].as<JsonArrayConst>()) {
    const char* name = site["name"];
    if (!name || !site["v24"].is<uint32_t>()) return false;
    next.push_back({name, site["v24"].as<uint32_t>()});
  }
  out.swap(next);
  return true;
}

std::string escapeHtml(const std::string& text) {
  std::string out;
  for (char c : text) {
    switch (c) {
      case '&': out += "&amp;"; break;
      case '<': out += "&lt;"; break;
      case '>': out += "&gt;"; break;
      case '"': out += "&quot;"; break;
      case '\'': out += "&#39;"; break;
      default: out += c;
    }
  }
  return out;
}

std::string setupPassword(const uint8_t (&random)[10]) {
  static const char LETTERS[] = "abcdefghijkmnpqrstuvwxyz23456789";  // 32, without look-alikes
  std::string out;
  for (uint8_t r : random) out += LETTERS[r % 32];
  return out;
}

std::string proofMessage(const std::string& url, const std::string& nonce) {
  return "visits-ticker:" + url.substr(strlen("https://")) + ":" + nonce;
}

std::string newKey(const uint8_t (&random)[32]) { return hex(random, sizeof random, "0123456789abcdef"); }

std::string wifiPage(const Settings& draft, const std::vector<std::string>& networks, const std::string& problem) {
  std::vector<std::string> names = networks;
  if (draft.hasWifi() && std::find(names.begin(), names.end(), draft.ssid) == names.end()) names.push_back(draft.ssid);
  std::string body = R"(<form method="post" action="/save"><label for="s">Wi-Fi network</label><select id="s" name="ssid">)";
  for (const std::string& name : names) {
    const std::string safe = escapeHtml(name);
    body += "<option value=\"" + safe + "\"" + (name == draft.ssid ? " selected" : "") + ">" + safe + "</option>";
  }
  body += R"(<option value="">Another network</option></select>
<small>Only 2.4 GHz networks work. <a href="/?scan=1">Search again</a></small>
<label for="o">Or type its name</label><input id="o" name="other" maxlength="32" autocapitalize="off" autocorrect="off">
<label for="p">Wi-Fi password</label><input id="p" name="password" type="password" maxlength="64">)";
  if (draft.password[0]) body += "<small>Leave blank to keep the saved password.</small>";
  return page("Wi-Fi setup", problem, body + "<button>Save and connect</button></form>");
}

std::string codePage(bool wrong) {
  return page("Ticker setup", wrong ? "That code didn't match." : "",
              R"(<form action="/"><label for="c">Code shown on the display</label><input id="c" name="c" autocapitalize="off" autocorrect="off" autocomplete="off">
<button>Continue</button></form>)");
}

std::string guidePage(const Guide& g) {
  const std::string code = codeField(g.code);
  const bool connected = g.saved.hasWorker();
  std::string body;
  if (connected) {
    body += "<p>Connected to " + escapeHtml(g.saved.url) + "</p><form action=\"/sites\">" + code +
            "<button>Choose websites</button></form><details" + (g.problem.empty() ? "" : " open") +
            "><summary>Set up a different Worker</summary>";
  } else {
    body += "<p>A small program in your own Cloudflare account, called a Worker, collects your visit numbers.</p>";
  }
  body += R"(<h2>1. Create a read-only token</h2><p>The permissions are filled in for you. Continue, create the token, then copy it. It is shown only once.</p>
<a class="go" target="_blank" rel="noreferrer" href="https://dash.cloudflare.com/profile/api-tokens?permissionGroupKeys=%5B%7B%22key%22%3A%22zone%22%2C%22type%22%3A%22read%22%7D%2C%7B%22key%22%3A%22analytics%22%2C%22type%22%3A%22read%22%7D%5D&amp;accountId=%2A&amp;zoneId=all&amp;name=visits-ticker">Create token</a>
<h2>2. Copy this device key</h2><p>It lets only this display read your numbers.</p>
<input id="k" readonly aria-label="Device key" value=")" + escapeHtml(g.ownKey) + R"("><button type="button" class="quiet" onclick="var k=document.getElementById('k');k.select();k.setSelectionRange(0,99);this.textContent=document.execCommand('copy')?'Copied':'Press and hold the key to copy it'">Copy key</button>
<h2>3. Create the Worker</h2>)";
  if (g.deployUrl.empty())
    body += "<p>The one-tap button isn't available yet. Follow the README to create the Worker.</p>";
  else
    body += "<p>Cloudflare keeps your own copy of the Worker's code in a free GitHub or GitLab account, so connect one when asked. Tick Create private Git repository, then paste the token and the key.</p><a class=\"go\" target=\"_blank\" rel=\"noreferrer\" href=\"" +
            escapeHtml(g.deployUrl) + "\">Deploy to Cloudflare</a>";
  body += R"(<h2>4. Connect the display</h2><form method="post" action="/connect">)" + code +
          R"(<label for="u">Worker address</label><input id="u" name="url" inputmode="url" autocapitalize="off" autocorrect="off" placeholder="https://visits-ticker.your-name.workers.dev" value=")" +
          escapeHtml(g.typedUrl) +
          R"("><details><summary>My Worker already has another key</summary><label for="t">Its device key</label><input id="t" name="key" type="password" autocomplete="off"></details>
<button>Connect</button></form>)";
  if (connected) body += "</details>";
  body += "<form method=\"post\" action=\"/wifi\">" + code + "<button class=\"quiet\">Change Wi-Fi</button></form>";
  return page("Cloudflare setup", g.problem, body);
}

std::string sitesPage(const std::string& code, const std::vector<SiteChoice>& sites, const std::string& chosen,
                      const std::string& zone, const std::string& problem) {
  if (sites.empty())
    return page("Choose websites", "No active websites found. Check that the token covers all your zones.", "");
  std::string body = "<p>Only these are shown, and added up in All sites. Domains you add later stay off until you tick them here.</p>"
                     "<form method=\"post\" action=\"/sites\">" + codeField(code);
  for (const SiteChoice& site : sites) {
    char visits[16];
    formatCount(site.v24, visits, sizeof visits);
    const std::string safe = escapeHtml(site.name);
    body += "<label class=\"site\"><input type=\"checkbox\" name=\"site\" value=\"" + safe + "\"" + (isChosen(chosen, site) ? " checked" : "") +
            "><b>" + safe + "</b><small>" + visits + "</small></label>";
  }
  body += "<small>Visits in the last 24 hours, which can include bots.</small><label for=\"z\">Time zone</label><select id=\"z\" name=\"zone\"";
  if (!zone.empty()) body += " data-saved";
  body += "><option selected>" + escapeHtml(zone.empty() ? "UTC" : zone) + "</option></select>";
  // The browser knows every time zone, and its own is the best first guess.
  body += R"(<small>For the day names and night dimming.</small><script>(function(){var z=document.getElementById('z'),
s='saved' in z.dataset?z.value:Intl.DateTimeFormat().resolvedOptions().timeZone||'UTC',l=Intl.supportedValuesOf?Intl.supportedValuesOf('timeZone'):[];
['UTC',s].forEach(function(n){if(l.indexOf(n)<0)l.unshift(n)});z.textContent='';
l.forEach(function(n){z.add(new Option(n.replace(/_/g,' '),n,n===s,n===s))})})()</script>)";
  return page("Choose websites", problem, body + "<button>Save</button></form>");
}

std::string notePage(const std::string& title, const std::string& text) {
  return page(escapeHtml(title).c_str(), "", "<p>" + escapeHtml(text) + "</p>");
}
