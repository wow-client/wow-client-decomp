#include "RealmConfig.h"
#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#endif
#include "GlueMgr.h"
#include "Types.h"
#include "WoW/Source/Client.h"
#include "Engine/Source/FrameScript/FrameScript.h"
#include "Engine/Source/ConsoleBase/ConsoleVar.h"
#include "WoW/Source/WowSvcs/WowSvcsClient/ClientServices.h"
#include "Engine/Source/Os/System.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>

static int32_t s_configWindowOpen = 0;
static int32_t s_realmPing = 0;
static char s_pingAddress[256] = "";

static int32_t ProbeRealmServer(const char* address) {
#ifdef _WIN32
    if (!address || !address[0]) {
        return -1;
    }

    char host[256];
    SStrCopy(host, address, sizeof(host));
    char* portText = nullptr;

    if (host[0] == '[') {
        char* closingBracket = std::strchr(host, ']');
        if (!closingBracket) {
            return -1;
        }
        *closingBracket = '\0';
        if (closingBracket[1] == ':') {
            portText = closingBracket + 2;
        }
        std::memmove(host, host + 1, std::strlen(host));
    } else {
        char* colon = std::strrchr(host, ':');
        if (colon && std::strchr(host, ':') == colon) {
            *colon = '\0';
            portText = colon + 1;
        }
    }

    const unsigned long port = portText && portText[0] ? std::strtoul(portText, nullptr, 10) : 3724;
    if (!host[0] || port == 0 || port > 65535) {
        return -1;
    }

    char service[8];
    // %u, nao %lu: com ordered printf ativo (Client.cpp) o vsnoprintf do Storm
    // rejeita o modificador 'l' isolado e devolveria uma string vazia aqui,
    // fazendo getaddrinfo resolver a porta 0 e o connect falhar (WSAEADDRNOTAVAIL).
    SStrPrintf(service, sizeof(service), "%u", static_cast<uint32_t>(port));
    addrinfo hints = {};
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_protocol = IPPROTO_TCP;

    WSADATA winsockData;
    if (WSAStartup(MAKEWORD(2, 2), &winsockData) != 0) {
        return -1;
    }

    addrinfo* addresses = nullptr;
    const int lookupResult = getaddrinfo(host, service, &hints, &addresses);
    if (lookupResult != 0 || !addresses) {
        WSACleanup();
        return -1;
    }

    int32_t result = -1;
    for (addrinfo* candidate = addresses; candidate; candidate = candidate->ai_next) {
        SOCKET socketHandle = socket(candidate->ai_family, candidate->ai_socktype, candidate->ai_protocol);
        if (socketHandle == INVALID_SOCKET) {
            continue;
        }

        u_long nonBlocking = 1;
        if (ioctlsocket(socketHandle, FIONBIO, &nonBlocking) == SOCKET_ERROR) {
            closesocket(socketHandle);
            continue;
        }

        const auto start = std::chrono::steady_clock::now();
        const int connectResult = connect(socketHandle, candidate->ai_addr, static_cast<int>(candidate->ai_addrlen));
        bool connected = connectResult == 0;
        if (connectResult == SOCKET_ERROR && WSAGetLastError() == WSAEWOULDBLOCK) {
            fd_set writable;
            FD_ZERO(&writable);
            FD_SET(socketHandle, &writable);
            timeval timeout = {};
            timeout.tv_sec = 2;
            const int selectResult = select(0, nullptr, &writable, nullptr, &timeout);
            if (selectResult > 0) {
                int socketError = 0;
                int socketErrorSize = sizeof(socketError);
                connected = getsockopt(socketHandle, SOL_SOCKET, SO_ERROR, reinterpret_cast<char*>(&socketError), &socketErrorSize) != SOCKET_ERROR && socketError == 0;
            }
        }

        if (connected) {
            const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start).count();
            result = static_cast<int32_t>(elapsed);
            closesocket(socketHandle);
            break;
        }

        closesocket(socketHandle);
    }

    freeaddrinfo(addresses);
    WSACleanup();
    return result;
#else
    static_cast<void>(address);
    return -1;
#endif
}

void CRealmConfig::Initialize() {
    LoadConfiguration();
}

void CRealmConfig::Shutdown() {
    s_configWindowOpen = 0;
}

void CRealmConfig::InstallOptionsUI() {
    static const char* uiScript = R"lua(
if not OptionsSelectFrame or not CreateFrame then
    return;
end

if not WaystoneRealmConfigOptionsButton then
    local options = OptionsSelectFrame;
    local button = CreateFrame("Button", "WaystoneRealmConfigOptionsButton", options, "GlueButtonTemplateBlue");
    button:SetWidth(220);
    button:SetHeight(28);
    button:SetPoint("CENTER", options, "CENTER", 0, -62);
    button:SetFrameLevel(options:GetFrameLevel() + 10);
    button:SetText("Realm Settings");
    button:SetScript("OnClick", function()
        RealmConfigOpenWindow();
        OptionsSelectFrame:Hide();
        WaystoneRealmConfigOverlay:Show();
        WaystoneRealmConfigFrame:Show();
    end);
end

if not WaystoneRealmConfigFrame then
    local overlay = CreateFrame("Frame", "WaystoneRealmConfigOverlay", GlueParent);
    overlay:SetAllPoints(GlueParent);
    overlay:SetFrameStrata("DIALOG");
    overlay:SetFrameLevel(OptionsSelectFrame:GetFrameLevel() + 20);
    overlay:EnableMouse(true);
    local shade = overlay:CreateTexture(nil, "BACKGROUND");
    shade:SetAllPoints(overlay);
    shade:SetTexture("Interface\\Buttons\\WHITE8X8");
    shade:SetVertexColor(0, 0, 0, 0.65);
    overlay:Hide();

    local panel = CreateFrame("Frame", "WaystoneRealmConfigFrame", overlay);
    panel:SetWidth(512);
    panel:SetHeight(256);
    panel:SetPoint("CENTER", overlay, "CENTER", 0, 0);
    panel:SetFrameStrata("DIALOG");
    panel:SetFrameLevel(overlay:GetFrameLevel() + 1);
    panel:SetToplevel(true);
    panel:EnableMouse(true);
    panel:EnableKeyboard(true);
    panel:SetBackdrop({
        bgFile = "Interface\\DialogFrame\\UI-DialogBox-Background",
        edgeFile = "Interface\\DialogFrame\\UI-DialogBox-Border",
        tile = true,
        tileSize = 32,
        edgeSize = 32,
        insets = { left = 11, right = 12, top = 12, bottom = 11 }
    });
    panel:SetBackdropColor(0, 0, 0, 1);

    local header = panel:CreateTexture(nil, "ARTWORK");
    header:SetTexture("Interface\\DialogFrame\\UI-DialogBox-Header");
    header:SetWidth(300);
    header:SetHeight(68);
    header:SetPoint("TOP", panel, "TOP", 0, 12);

    local title = panel:CreateFontString(nil, "OVERLAY", "GlueFontNormal");
    title:SetPoint("TOP", panel, "TOP", 0, -26);
    title:SetText("Realm Settings");

    local addressLabel = panel:CreateFontString(nil, "OVERLAY", "GlueFontNormal");
    addressLabel:SetPoint("TOPLEFT", panel, "TOPLEFT", 48, -72);
    addressLabel:SetText("Realm List Server");

    local address = CreateFrame("EditBox", "WaystoneRealmConfigAddress", panel);
    address:SetWidth(416);
    address:SetHeight(32);
    address:SetPoint("TOPLEFT", addressLabel, "BOTTOMLEFT", 0, -12);
    address:SetAutoFocus(false);
    address:SetFontObject("GlueEditBoxFont");
    address:SetTextInsets(12, 5, 2, 5);
    address:SetBackdrop({
        bgFile = "Interface\\Tooltips\\UI-Tooltip-Background",
        edgeFile = "Interface\\Glues\\Common\\Glue-Tooltip-Border",
        tile = true,
        tileSize = 16,
        edgeSize = 16,
        insets = { left = 10, right = 5, top = 4, bottom = 9 }
    });
    address:SetBackdropColor(0, 0, 0, 0.9);
    address:SetText(RealmConfigGetRealmListServer() or "");

    local status = panel:CreateFontString(nil, "OVERLAY", "GlueFontNormal");
    status:SetPoint("TOPLEFT", address, "BOTTOMLEFT", 0, -12);
    status:SetText("");

    local function closeRealmConfig()
        RealmConfigCloseWindow();
        panel:Hide();
        overlay:Hide();
        OptionsSelectFrame:Show();
    end

    local close;
    local check = CreateFrame("Button", "WaystoneRealmConfigCheckButton", panel, "GlueButtonTemplateBlue");
    check:SetWidth(160);
    check:SetHeight(45);
    check:SetPoint("BOTTOMLEFT", panel, "BOTTOMLEFT", 20, 16);
    check:SetText("Test Connection");
    check:SetScript("OnClick", function()
        local server = address:GetText() or "";
        RealmConfigPingRealmServer(server);
        local ping = RealmConfigGetRealmPing();
        if ping >= 0 then
            status:SetText("Connection successful: " .. ping .. " ms");
        else
            status:SetText("Connection failed. Check the address and port.");
        end
    end);

    local save = CreateFrame("Button", "WaystoneRealmConfigSaveButton", panel, "GlueButtonTemplateBlue");
    save:SetWidth(120);
    save:SetHeight(45);
    save:SetPoint("BOTTOM", panel, "BOTTOM", 0, 16);
    save:SetText("Save");
    local function saveRealmAddress()
        if RealmConfigSave(address:GetText() or "") == 1 then
            RealmConfigSetRealmListServer(address:GetText() or "");
            status:SetText("Realm address saved.");
            close:SetText("Close");
        else
            status:SetText("Could not save the realm address.");
        end
        address:ClearFocus();
    end
    save:SetScript("OnClick", saveRealmAddress);

    close = CreateFrame("Button", "WaystoneRealmConfigCloseButton", panel, "GlueButtonTemplateBlue");
    close:SetWidth(120);
    close:SetHeight(45);
    close:SetPoint("BOTTOMRIGHT", panel, "BOTTOMRIGHT", -20, 16);
    close:SetText("Cancel");
    close:SetScript("OnClick", function()
        closeRealmConfig();
    end);

    address:SetScript("OnEnterPressed", function(self)
        saveRealmAddress();
    end);
    address:SetScript("OnEscapePressed", function(self)
        closeRealmConfig();
        self:ClearFocus();
    end);
    panel:SetScript("OnKeyDown", function(_, key)
        if key == "ESCAPE" then
            closeRealmConfig();
        end
    end);
    panel:SetScript("OnShow", function()
        address:SetText(RealmConfigGetRealmListServer() or "");
        status:SetText("");
        close:SetText("Cancel");
    end);
    panel:Hide();
end
)lua";

    FrameScript_Execute(uiScript, "RealmConfigOptionsUI.lua", nullptr);
}

void CRealmConfig::OpenRealmConfigWindow() {
    s_configWindowOpen = 1;
    FrameScript_SignalEvent(GLUE_EVENT_OPEN_REALM_CONFIG, nullptr);
}

void CRealmConfig::CloseRealmConfigWindow() {
    s_configWindowOpen = 0;
    // Trigger close event
}

void CRealmConfig::SetRealmListServer(const char* address) {
    if (!ClientServices::s_realmListVar) {
        return;
    }
    ClientServices::s_realmListVar->Set(address ? address : "", true, false, false, false);
}

void CRealmConfig::SetBattleNetServer(const char* address) {
    if (!ClientServices::s_realmListBNVar) {
        return;
    }
    ClientServices::s_realmListBNVar->Set(address ? address : "", true, false, false, true);
}

void CRealmConfig::SetPortal(const char* portal) {
    if (ClientServices::s_portalVar) {
        ClientServices::s_portalVar->Set(portal ? portal : "", true, false, false, true);
    }
}

const char* CRealmConfig::GetRealmListServer() {
    if (!ClientServices::s_realmListVar) {
        return "";
    }
    return ClientServices::s_realmListVar->m_stringValue.m_str;
}

const char* CRealmConfig::GetBattleNetServer() {
    if (!ClientServices::s_realmListBNVar) {
        return "";
    }
    return ClientServices::s_realmListBNVar->m_stringValue.m_str;
}

const char* CRealmConfig::GetPortal() {
    if (!ClientServices::s_portalVar) {
        return "";
    }
    return ClientServices::s_portalVar->m_stringValue.m_str;
}

void CRealmConfig::PingRealmServer(const char* address) {
    if (!address) {
        address = GetRealmListServer();
    }
    SStrCopy(s_pingAddress, address ? address : "", sizeof(s_pingAddress));
    s_realmPing = ProbeRealmServer(s_pingAddress);
}

int32_t CRealmConfig::GetRealmPing() {
    return s_realmPing;
}

int32_t CRealmConfig::SaveConfiguration(const char* address) {
    CVar* realmListVar = ClientServices::s_realmListVar;
    
    if (!address && realmListVar) {
        address = realmListVar->m_stringValue.m_str;
    }
    if (!address || std::strlen(address) >= 256 || std::strpbrk(address, "\"\r\n")) {
        return 0;
    }

    char path[260];
    if (s_localeCode[0]) {
        SStrPrintf(path, sizeof(path), "data\\%s\\realmlist.wtf", s_localeCode);
    } else {
        SStrCopy(path, "realmlist.wtf", sizeof(path));
    }

    FILE* file = fopen(path, "w");
    if (!file) {
        return 0;
    }

    const int written = fprintf(file, "SET realmList \"%s\"\n", address);
    const int closeResult = fclose(file);
    return written > 0 && closeResult == 0;
}

void CRealmConfig::LoadConfiguration() {
    // Configuration is loaded via CVar::Load() in ClientServices::InitLoginServerCVars
    // This function can be used to reload or reset to defaults
}

int32_t CRealmConfig::IsConfigWindowOpen() {
    return s_configWindowOpen;
}
