#pragma once
#include <curl/curl.h>
#include <string>
#include <vector>

struct HttpResponse {
    long status = 0;
    std::string body;
};

class HttpClient {
public:
    HttpClient();
    virtual ~HttpClient();
    HttpClient(const HttpClient&) = delete;
    HttpClient& operator=(const HttpClient&) = delete;

    void setCookies(const std::string& cookieHeader); // "a=1; b=2"
    virtual HttpResponse get(const std::string& url,
                     const std::vector<std::string>& headers = {});
    virtual HttpResponse post(const std::string& url, const std::string& formBody,
                      const std::vector<std::string>& headers = {});
    virtual std::string urlEncode(const std::string& s);

private:
    HttpResponse perform(const std::string& url,
                         const std::vector<std::string>& headers);
    CURL* curl_;
    std::string cookies_;
};