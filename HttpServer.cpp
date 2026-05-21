#include "HttpServer.h"
#include <event2/event.h>
#include <event2/http.h>
#include <event2/buffer.h>
#include <event2/http_struct.h>
#include <opencv2/opencv.hpp>

#include <json/json.h>
#include <json/value.h>
#include "Utils/Log.h"
#include "Utils/Common.h"
#include "Utils/Base64.h"
#pragma comment(lib, "ws2_32.lib")
#pragma comment(lib, "Iphlpapi.lib")   // ← 新增：IP Helper API

#define RECV_BUF_MAX_SZIE  1024*1024*1
char tempBuf[RECV_BUF_MAX_SZIE];

HttpServer::HttpServer() 
{
	WSADATA wdSockMsg;
	int s =WSAStartup(MAKEWORD(2, 2), &wdSockMsg);
	if (s != 0)
	{
		switch (s)
		{
		case WSASYSNOTREADY: printf("重启电脑，或者检查网络库");   break;
		case WSAVERNOTSUPPORTED: printf("请更新网络库");  break;
		case WSAEINPROGRESS: printf("请重新启动");  break;
		case WSAEPROCLIM:  printf("请关闭不必要的软件，以确保有足够的网络资源"); break;
		}
	}

	if (HIBYTE(wdSockMsg.wVersion) != 2 || LOBYTE(wdSockMsg.wVersion ) != 2)
	{
		LOGE("网络库版本错误");
		return;
	}
}

HttpServer::~HttpServer()
{
	LOGE("~HttpServer");
	WSACleanup();
}

void HttpServer::start(const char*ip,int port)
{
	struct event_config* evt_config = event_config_new();
	struct event_base* base = event_base_new_with_config(evt_config);
	struct evhttp* http = evhttp_new(base);
	evhttp_set_default_content_type(http, "text/html; charset=utf-8");
	evhttp_set_timeout(http, 30);

	evhttp_set_cb(http, "/", api_index, this);
	/*evhttp_set_cb(http, "/api/health", api_health, this);
	evhttp_set_cb(http, "/api/data", api_data, this);
	evhttp_set_cb(http, "/api/upload_image", api_upload_image, this);*/

	evhttp_bind_socket(http, ip, port);
	event_base_dispatch(base);

	event_base_free(base);
	evhttp_free(http);
	event_config_free(evt_config);
}

void api_index(struct evhttp_request* req, void* arg)
{
	Json::Value result_urls;
	result_urls["/api"] = "api";
	result_urls["/api/health"] = "check health";
	result_urls["/api/data"] = "data";
	result_urls["/api/upload_image"] = "upload_image";

	Json::Value result;
	result["result_urls"] = result_urls;

	struct evbuffer* buf = evbuffer_new();
	evbuffer_add_printf(buf, "%s", result.toStyledString().c_str());
	evhttp_send_reply(req, HTTP_OK, nullptr, buf);
	evbuffer_free(buf);
}

