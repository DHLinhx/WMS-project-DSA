#ifndef HTTP_SERVER_HPP
#define HTTP_SERVER_HPP

#include <atomic>
#include <cstdint>
#include <functional>
#include <string>

struct HttpRequest {
  std::string method;
  std::string path;
  std::string queryString;
  std::string contentType;
  std::string origin;
  std::string body;

  std::string getQueryParam(const std::string &key) const;
};

struct HttpResponse {
  int status = 200;
  std::string contentType = "application/json; charset=utf-8";
  std::string body;
};

class HttpServer {
public:
  using ApiHandler = std::function<HttpResponse(const HttpRequest &)>;

  HttpServer(int port, const std::string &webRoot);
  ~HttpServer();

  HttpServer(const HttpServer &) = delete;
  HttpServer &operator=(const HttpServer &) = delete;

  void setApiHandler(ApiHandler handler);
  bool start();
  void stop();

private:
  int port_;
  std::string webRoot_;
  ApiHandler apiHandler_;
  std::atomic<bool> running_;
  std::uintptr_t listenHandle_;

  HttpResponse serveStatic(const std::string &requestPath) const;
};

#endif
