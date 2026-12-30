#pragma once
#include <winhttp.h>
#include <string>
#include <cstdint>
#include <chrono>
#include <cctype>

#pragma comment(lib, "winhttp.lib")

struct AuthResult {
    bool        valid     = false;
    int         days_left = 0;
    std::string message;
    std::string plan;
    std::string key;
};

class Auth {
public:
    // troque pelo subdominio do seu Cloudflare Worker
    std::wstring host = L"SEU-SUBDOMINIO.workers.dev";
    INTERNET_PORT port = INTERNET_DEFAULT_HTTPS_PORT;
    std::wstring path = L"/validate?key=";

    AuthResult validate(const std::string& key) {
        AuthResult r;
        r.key = key;

        std::wstring wkey(key.begin(), key.end());
        std::wstring fullpath = path + wkey;

        HINTERNET hSession = WinHttpOpen(L"BrnMenu/1.0",
            WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
            WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
        if (!hSession) { r.message = "net: session fail"; return r; }

        HINTERNET hConnect = WinHttpConnect(hSession, host.c_str(), port, 0);
        if (!hConnect) { r.message = "net: connect fail"; WinHttpCloseHandle(hSession); return r; }

        HINTERNET hRequest = WinHttpOpenRequest(hConnect, L"GET",
            fullpath.c_str(), nullptr, WINHTTP_NO_REFERER,
            WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE);
        if (!hRequest) { r.message = "net: request fail"; goto cleanup; }

        if (!WinHttpSendRequest(hRequest, WINHTTP_NO_ADDITIONAL_HEADERS, 0,
            WINHTTP_NO_REQUEST_DATA, 0, 0, 0)) {
            r.message = "net: send fail"; goto cleanup;
        }
        if (!WinHttpReceiveResponse(hRequest, nullptr)) {
            r.message = "net: recv fail"; goto cleanup;
        }

        {
            DWORD size = 0;
            std::string body;
            do {
                size = 0;
                WinHttpQueryDataAvailable(hRequest, &size);
                if (size == 0) break;
                std::string chunk(size, '\0');
                DWORD read = 0;
                WinHttpReadData(hRequest, chunk.data(), size, &read);
                body.append(chunk.data(), read);
            } while (size > 0);

            r.valid     = body.find("\"valid\":true") != std::string::npos;
            r.days_left = extract_int(body, "days_left");
            r.plan      = extract_str(body, "plan");
            r.message   = r.valid ? "authenticated" : "invalid or expired key";
        }

    cleanup:
        WinHttpCloseHandle(hRequest);
        WinHttpCloseHandle(hConnect);
        WinHttpCloseHandle(hSession);
        return r;
    }

private:
    static std::string extract_str(const std::string& s, const std::string& k) {
        auto pos = s.find("\"" + k + "\"");
        if (pos == std::string::npos) return "";
        pos = s.find(':', pos);
        pos = s.find('"', pos);
        auto end = s.find('"', pos + 1);
        return (pos == std::string::npos || end == std::string::npos)
            ? "" : s.substr(pos + 1, end - pos - 1);
    }
    static int extract_int(const std::string& s, const std::string& k) {
        auto pos = s.find("\"" + k + "\"");
        if (pos == std::string::npos) return 0;
        pos = s.find(':', pos);
        if (pos == std::string::npos) return 0;
        pos++;
        while (pos < s.size() && !isdigit((unsigned char)s[pos])) pos++;
        return atoi(s.c_str() + pos);
    }
};
