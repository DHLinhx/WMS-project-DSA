#include "HttpServer.hpp"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
#endif

#include <cctype>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>

namespace {

constexpr std::size_t kMaxHeaderBytes = 64 * 1024;
constexpr std::size_t kMaxBodyBytes = 1024 * 1024;
constexpr int kSocketTimeoutMs = 5000;
constexpr std::uintptr_t kInvalidHandle = static_cast<std::uintptr_t>(-1);

#ifdef _WIN32
using NativeSocket = SOCKET;
void closeNativeSocket(NativeSocket s) {
  if (s != INVALID_SOCKET) {
    closesocket(s);
  }
}
void applySocketTimeouts(NativeSocket s, int timeoutMs) {
  DWORD tv = static_cast<DWORD>(timeoutMs);
  setsockopt(s, SOL_SOCKET, SO_RCVTIMEO,
             reinterpret_cast<const char *>(&tv), sizeof(tv));
  setsockopt(s, SOL_SOCKET, SO_SNDTIMEO,
             reinterpret_cast<const char *>(&tv), sizeof(tv));
}
NativeSocket toNative(std::uintptr_t h) {
  return (h == kInvalidHandle) ? INVALID_SOCKET : static_cast<NativeSocket>(h);
}
std::uintptr_t fromNative(NativeSocket s) {
  return (s == INVALID_SOCKET) ? kInvalidHandle : static_cast<std::uintptr_t>(s);
}
#else
using NativeSocket = int;
constexpr NativeSocket INVALID_SOCKET = -1;
void closeNativeSocket(NativeSocket s) {
  if (s >= 0) {
    close(s);
  }
}
void applySocketTimeouts(NativeSocket s, int timeoutMs) {
  timeval tv{};
  tv.tv_sec = timeoutMs / 1000;
  tv.tv_usec = (timeoutMs % 1000) * 1000;
  setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
  setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));
}
NativeSocket toNative(std::uintptr_t h) {
  return (h == kInvalidHandle) ? -1 : static_cast<NativeSocket>(h);
}
std::uintptr_t fromNative(NativeSocket s) {
  return (s < 0) ? kInvalidHandle : static_cast<std::uintptr_t>(s);
}
#endif

int hexVal(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}

std::string urlDecode(const std::string &src, bool plusAsSpace) {
  std::string out;
  out.reserve(src.size());
  for (std::size_t i = 0; i < src.size(); ++i) {
    char c = src[i];
    if (plusAsSpace && c == '+') {
      out += ' ';
    } else if (c == '%' && i + 2 < src.size()) {
      int hi = hexVal(src[i + 1]);
      int lo = hexVal(src[i + 2]);
      if (hi >= 0 && lo >= 0) {
        out += static_cast<char>((hi << 4) | lo);
        i += 2;
      } else {
        out += c;
      }
    } else {
      out += c;
    }
  }
  return out;
}

std::string toLowerAscii(std::string s) {
  for (std::size_t i = 0; i < s.size(); ++i) {
    s[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(s[i])));
  }
  return s;
}

std::string trimAscii(const std::string &s) {
  std::size_t start = 0;
  while (start < s.size() && (s[start] == ' ' || s[start] == '\t' || s[start] == '\r')) {
    ++start;
  }
  std::size_t end = s.size();
  while (end > start && (s[end - 1] == ' ' || s[end - 1] == '\t' || s[end - 1] == '\r')) {
    --end;
  }
  return s.substr(start, end - start);
}

std::string statusReason(int code) {
  switch (code) {
    case 200: return "OK";
    case 201: return "Created";
    case 204: return "No Content";
    case 400: return "Bad Request";
    case 403: return "Forbidden";
    case 404: return "Not Found";
    case 405: return "Method Not Allowed";
    case 408: return "Request Timeout";
    case 413: return "Payload Too Large";
    case 415: return "Unsupported Media Type";
    case 500: return "Internal Server Error";
    default:  return "OK";
  }
}

bool isReservedWindowsName(const std::string &segment) {
  if (segment.empty()) return false;
  std::size_t dot = segment.find('.');
  std::string stem = toLowerAscii(dot == std::string::npos ? segment : segment.substr(0, dot));
  while (!stem.empty() && (stem.back() == ' ' || stem.back() == '.')) {
    stem.pop_back();
  }
  if (stem == "con" || stem == "prn" || stem == "aux" || stem == "nul") {
    return true;
  }
  if (stem.size() == 4 &&
      (stem.compare(0, 3, "com") == 0 || stem.compare(0, 3, "lpt") == 0) &&
      stem[3] >= '1' && stem[3] <= '9') {
    return true;
  }
  return false;
}

bool isPathInsideRoot(const std::filesystem::path &root,
                      const std::filesystem::path &candidate) {
  auto rIt = root.begin();
  auto cIt = candidate.begin();
  for (; rIt != root.end(); ++rIt, ++cIt) {
    if (cIt == candidate.end() || *rIt != *cIt) {
      return false;
    }
  }
  return true;
}

bool isAllowedLocalOrigin(const std::string &origin, int port) {
  if (origin.empty()) return true;
  std::string lower = toLowerAscii(origin);
  std::string p = std::to_string(port);
  return lower == ("http://localhost:" + p) ||
         lower == ("http://127.0.0.1:" + p);
}

std::string mimeTypeForPath(const std::string &path) {
  std::size_t dot = path.rfind('.');
  if (dot == std::string::npos) return "application/octet-stream";
  std::string ext = toLowerAscii(path.substr(dot));
  if (ext == ".html") return "text/html; charset=utf-8";
  if (ext == ".css") return "text/css; charset=utf-8";
  if (ext == ".js") return "application/javascript; charset=utf-8";
  if (ext == ".svg") return "image/svg+xml";
  if (ext == ".json") return "application/json; charset=utf-8";
  if (ext == ".csv") return "text/csv; charset=utf-8";
  if (ext == ".png") return "image/png";
  if (ext == ".ico") return "image/x-icon";
  return "application/octet-stream";
}

bool sendAll(NativeSocket sock, const std::string &payload) {
  std::size_t sentTotal = 0;
  while (sentTotal < payload.size()) {
    int n = send(sock, payload.data() + sentTotal,
                 static_cast<int>(payload.size() - sentTotal), 0);
    if (n <= 0) return false;
    sentTotal += static_cast<std::size_t>(n);
  }
  return true;
}

bool readHttpRequest(NativeSocket sock, std::string &rawOut, int &errorStatus) {
  errorStatus = 0;
  char buf[4096];
  std::size_t headerEnd = std::string::npos;
  std::size_t contentLength = 0;
  bool parsedHeaders = false;

  while (true) {
    int n = recv(sock, buf, sizeof(buf), 0);
    if (n <= 0) break;
    rawOut.append(buf, static_cast<std::size_t>(n));

    if (!parsedHeaders) {
      headerEnd = rawOut.find("\r\n\r\n");
      if (headerEnd != std::string::npos) {
        parsedHeaders = true;
        std::string headerBlock = rawOut.substr(0, headerEnd);
        std::istringstream hss(headerBlock);
        std::string line;
        std::getline(hss, line); // request line
        while (std::getline(hss, line)) {
          std::size_t colon = line.find(':');
          if (colon == std::string::npos) continue;
          std::string name = toLowerAscii(trimAscii(line.substr(0, colon)));
          if (name == "content-length") {
            std::string val = trimAscii(line.substr(colon + 1));
            try {
              long long len = std::stoll(val);
              if (len < 0) len = 0;
              contentLength = static_cast<std::size_t>(len);
            } catch (...) {
              contentLength = 0;
            }
          }
        }
        if (contentLength > kMaxBodyBytes) {
          errorStatus = 413;
          return false;
        }
      } else if (rawOut.size() > kMaxHeaderBytes) {
        errorStatus = 400;
        return false;
      }
    }

    if (parsedHeaders && rawOut.size() >= headerEnd + 4 + contentLength) {
      return true;
    }
  }
  return parsedHeaders && rawOut.size() >= headerEnd + 4 + contentLength;
}

std::string formatResponse(const HttpResponse &res) {
  std::ostringstream oss;
  oss << "HTTP/1.1 " << res.status << " " << statusReason(res.status) << "\r\n"
      << "X-Content-Type-Options: nosniff\r\n"
      << "Cache-Control: no-store\r\n"
      << "Connection: close\r\n";
  if (res.status != 204) {
    oss << "Content-Type: " << res.contentType << "\r\n";
  }
  oss << "Content-Length: " << res.body.size() << "\r\n\r\n"
      << res.body;
  return oss.str();
}

} // namespace

std::string HttpRequest::getQueryParam(const std::string &key) const {
  if (queryString.empty() || key.empty()) return "";
  std::size_t start = 0;
  while (start <= queryString.size()) {
    std::size_t amp = queryString.find('&', start);
    std::string pair = (amp == std::string::npos)
                           ? queryString.substr(start)
                           : queryString.substr(start, amp - start);
    std::size_t eq = pair.find('=');
    std::string k = (eq == std::string::npos) ? pair : pair.substr(0, eq);
    if (urlDecode(k, true) == key) {
      std::string v = (eq == std::string::npos) ? "" : pair.substr(eq + 1);
      return urlDecode(v, true);
    }
    if (amp == std::string::npos) break;
    start = amp + 1;
  }
  return "";
}

HttpServer::HttpServer(int port, const std::string &webRoot)
    : port_(port),
      webRoot_(webRoot),
      running_(false),
      listenHandle_(kInvalidHandle) {
  while (!webRoot_.empty() && (webRoot_.back() == '/' || webRoot_.back() == '\\')) {
    webRoot_.pop_back();
  }
}

HttpServer::~HttpServer() {
  stop();
}

void HttpServer::setApiHandler(ApiHandler handler) {
  apiHandler_ = std::move(handler);
}

HttpResponse HttpServer::serveStatic(const std::string &requestPath) const {
  std::string decoded = urlDecode(requestPath, false);
  if (decoded.empty() || decoded[0] != '/') {
    return {400, "application/json; charset=utf-8", "{\"error\":\"Duong dan khong hop le\"}"};
  }
  if (decoded.find('\0') != std::string::npos ||
      decoded.find('\\') != std::string::npos ||
      decoded.find("..") != std::string::npos) {
    return {400, "application/json; charset=utf-8", "{\"error\":\"Tu choi truy cap duong dan ngoai webRoot\"}"};
  }

  std::string rel = (decoded == "/") ? "/index.html" : decoded;
  std::string relNoLead = rel.substr(1);
  if (relNoLead.empty() || relNoLead.find(':') != std::string::npos) {
    return {400, "application/json; charset=utf-8", "{\"error\":\"Duong dan khong hop le\"}"};
  }

  std::filesystem::path relPath(relNoLead);
  for (const auto &part : relPath) {
    if (isReservedWindowsName(part.string())) {
      return {404, "application/json; charset=utf-8", "{\"error\":\"Khong tim thay tai nguyen\"}"};
    }
  }

  std::error_code ec;
  std::filesystem::path rootCanon = std::filesystem::weakly_canonical(std::filesystem::path(webRoot_), ec);
  if (ec) {
    return {500, "application/json; charset=utf-8", "{\"error\":\"Loi cau hinh webRoot\"}"};
  }
  std::filesystem::path targetCanon = std::filesystem::weakly_canonical(rootCanon / relPath, ec);
  if (ec || !isPathInsideRoot(rootCanon, targetCanon)) {
    return {400, "application/json; charset=utf-8", "{\"error\":\"Tu choi truy cap duong dan ngoai webRoot\"}"};
  }
  if (!std::filesystem::is_regular_file(targetCanon, ec) || ec) {
    return {404, "application/json; charset=utf-8", "{\"error\":\"Khong tim thay tai nguyen\"}"};
  }

  std::ifstream file(targetCanon, std::ios::binary);
  if (!file.is_open()) {
    return {404, "application/json; charset=utf-8", "{\"error\":\"Khong tim thay tai nguyen\"}"};
  }

  std::ostringstream ss;
  ss << file.rdbuf();
  return {200, mimeTypeForPath(rel), ss.str()};
}

bool HttpServer::start() {
#ifdef _WIN32
  WSADATA wsaData;
  if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
    std::cerr << "WSAStartup failed\n";
    return false;
  }
#endif

  NativeSocket listenSock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
  if (listenSock == INVALID_SOCKET) {
#ifdef _WIN32
    WSACleanup();
#endif
    std::cerr << "socket() failed\n";
    return false;
  }

  int opt = 1;
  setsockopt(listenSock, SOL_SOCKET, SO_REUSEADDR,
             reinterpret_cast<const char *>(&opt), sizeof(opt));

  sockaddr_in addr{};
  addr.sin_family = AF_INET;
  addr.sin_port = htons(static_cast<unsigned short>(port_));
  addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

  if (bind(listenSock, reinterpret_cast<sockaddr *>(&addr), sizeof(addr)) != 0) {
    std::cerr << "bind() failed on 127.0.0.1:" << port_ << "\n";
    closeNativeSocket(listenSock);
#ifdef _WIN32
    WSACleanup();
#endif
    return false;
  }

  if (listen(listenSock, 32) != 0) {
    std::cerr << "listen() failed\n";
    closeNativeSocket(listenSock);
#ifdef _WIN32
    WSACleanup();
#endif
    return false;
  }

  listenHandle_ = fromNative(listenSock);
  running_ = true;

  while (running_) {
    NativeSocket clientSock = accept(listenSock, nullptr, nullptr);
    if (clientSock == INVALID_SOCKET) {
      if (!running_) break;
      continue;
    }
    applySocketTimeouts(clientSock, kSocketTimeoutMs);

    std::string raw;
    int readErr = 0;
    bool ok = readHttpRequest(clientSock, raw, readErr);
    HttpResponse res;

    if (!ok) {
      int status = (readErr != 0) ? readErr : (raw.empty() ? 408 : 400);
      res = {status, "application/json; charset=utf-8", "{\"error\":\"Yeu cau HTTP khong hop le hoac het thoi gian cho\"}"};
    } else {
      std::size_t headerEnd = raw.find("\r\n\r\n");
      std::size_t lineEnd = raw.find("\r\n");
      std::string reqLine = raw.substr(0, lineEnd);
      std::istringstream rlss(reqLine);
      HttpRequest req;
      std::string target;
      rlss >> req.method >> target;

      if (headerEnd != std::string::npos && lineEnd != std::string::npos && headerEnd > lineEnd + 2) {
        std::istringstream hss(raw.substr(lineEnd + 2, headerEnd - (lineEnd + 2)));
        std::string hline;
        while (std::getline(hss, hline)) {
          std::size_t colon = hline.find(':');
          if (colon == std::string::npos) continue;
          std::string hname = toLowerAscii(trimAscii(hline.substr(0, colon)));
          std::string hval = trimAscii(hline.substr(colon + 1));
          if (hname == "content-type") {
            req.contentType = hval;
          } else if (hname == "origin") {
            req.origin = hval;
          }
        }
      }

      std::size_t qPos = target.find('?');
      if (qPos == std::string::npos) {
        req.path = target;
      } else {
        req.path = target.substr(0, qPos);
        req.queryString = target.substr(qPos + 1);
      }

      if (headerEnd != std::string::npos && raw.size() > headerEnd + 4) {
        req.body = raw.substr(headerEnd + 4);
      }

      if (req.method == "OPTIONS") {
        res = {204, "text/plain; charset=utf-8", ""};
      } else if (req.path == "/api" || req.path.rfind("/api/", 0) == 0) {
        if (!isAllowedLocalOrigin(req.origin, port_)) {
          res = {403, "application/json; charset=utf-8", "{\"error\":\"Tu choi Origin khong hop le\"}"};
        } else if (req.method == "POST" &&
                   toLowerAscii(req.contentType).rfind("application/json", 0) != 0) {
          res = {415, "application/json; charset=utf-8", "{\"error\":\"POST /api/* bat buoc Content-Type: application/json\"}"};
        } else if (apiHandler_) {
          res = apiHandler_(req);
        } else {
          res = {500, "application/json; charset=utf-8", "{\"error\":\"API handler chua duoc cau hinh\"}"};
        }
      } else if (req.method == "GET") {
        res = serveStatic(req.path);
      } else {
        res = {405, "application/json; charset=utf-8", "{\"error\":\"Method khong duoc ho tro\"}"};
      }
    }

    sendAll(clientSock, formatResponse(res));
    closeNativeSocket(clientSock);
  }

  stop();
#ifdef _WIN32
  WSACleanup();
#endif
  return true;
}

void HttpServer::stop() {
  running_ = false;
  NativeSocket s = toNative(listenHandle_);
  if (s != INVALID_SOCKET) {
    listenHandle_ = kInvalidHandle;
    closeNativeSocket(s);
  }
}

#ifdef WEB_SERVER_MAIN
#include "Routes.hpp"

int main(int argc, char *argv[]) {
  int port = 8080;
  std::string dataDir = "persistence/data";
  std::string webRoot = "presentation/web";
  std::string benchmarkCsv = "build/benchmark_results.csv";

  if (argc > 1) {
    try {
      port = std::stoi(argv[1]);
    } catch (...) {
      port = 8080;
    }
  }
  if (argc > 2) dataDir = argv[2];
  if (argc > 3) webRoot = argv[3];
  if (argc > 4) benchmarkCsv = argv[4];

  Routes routes(dataDir, benchmarkCsv);
  routes.load();

  HttpServer server(port, webRoot);
  server.setApiHandler([&routes](const HttpRequest &req) {
    return routes.handle(req);
  });

  std::cout << "WMS DSA Web Server running at http://localhost:" << port << std::endl;
  std::cout << "  dataDir     = " << dataDir << std::endl;
  std::cout << "  webRoot     = " << webRoot << std::endl;
  std::cout << "  benchmark   = " << benchmarkCsv << std::endl;
  std::cout.flush();

  if (!server.start()) {
    return 1;
  }
  return 0;
}
#endif
