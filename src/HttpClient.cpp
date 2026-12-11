#include "HttpClient.hpp"
#include <stdexcept>

static size_t writeCb(char* ptr, size_t size, size_t nmemb, void* userdata) {
    auto* out = static_cast<std::string*>(userdata);
    out->append(ptr, size * nmemb);
    return size * nmemb;
}
 

HttpClient::HttpClient() {
    curl_ = curl_easy_init();
    if (!curl_) throw std::runtime_error("curl init failed");
}
HttpClient::~HttpClient() { curl_easy_cleanup(curl_); }

void HttpClient::setCookies(const std::string& c) { cookies_ = c; }

std::string HttpClient::urlEncode(const std::string& s) {
    char* e = curl_easy_escape(curl_, s.c_str(), (int)s.size());
    std::string r = e; curl_free(e); return r;
}

HttpResponse HttpClient::perform(const std::string& url,
                                 const std::vector<std::string>& headers) {
    HttpResponse resp;
    curl_slist* list = nullptr;
    for (auto& h : headers) list = curl_slist_append(list, h.c_str());

    curl_easy_setopt(curl_, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl_, CURLOPT_HTTPHEADER, list);
    curl_easy_setopt(curl_, CURLOPT_COOKIE, cookies_.c_str());
    curl_easy_setopt(curl_, CURLOPT_USERAGENT,
        "Mozilla/5.0 (X11; Linux x86_64) AppleWebKit/537.36 Chrome/120 Safari/537.36");
    curl_easy_setopt(curl_, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl_, CURLOPT_TIMEOUT, 20L);
    curl_easy_setopt(curl_, CURLOPT_WRITEFUNCTION, writeCb);
    curl_easy_setopt(curl_, CURLOPT_WRITEDATA, &resp.body);
    curl_easy_setopt(curl_, CURLOPT_COOKIEFILE, "");   
curl_easy_setopt(curl_, CURLOPT_MAXREDIRS, 5L);    

    CURLcode rc = curl_easy_perform(curl_);
    curl_slist_free_all(list);
    if (rc != CURLE_OK)
        throw std::runtime_error(std::string("curl: ") + curl_easy_strerror(rc));
    curl_easy_getinfo(curl_, CURLINFO_RESPONSE_CODE, &resp.status);
    return resp;
}

HttpResponse HttpClient::get(const std::string& url,
                             const std::vector<std::string>& h) {
    curl_easy_setopt(curl_, CURLOPT_HTTPGET, 1L);
    return perform(url, h);
}

HttpResponse HttpClient::post(const std::string& url, const std::string& body,
                              const std::vector<std::string>& h) {
    curl_easy_setopt(curl_, CURLOPT_POST, 1L);
    curl_easy_setopt(curl_, CURLOPT_POSTFIELDS, body.c_str());
    curl_easy_setopt(curl_, CURLOPT_POSTFIELDSIZE, (long)body.size());
    return perform(url, h);
}   