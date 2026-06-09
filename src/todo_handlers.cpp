#include "todo_handlers.hpp"

#include <cctype>

#include <userver/components/component_context.hpp>
#include <userver/formats/json.hpp>
#include <userver/formats/json/value_builder.hpp>
#include <userver/http/common_headers.hpp>
#include <userver/server/handlers/exceptions.hpp>
#include <userver/server/http/http_status.hpp>

namespace myservice {

namespace {

constexpr std::size_t kMaxContentLen = 280;

namespace json = userver::formats::json;
using userver::server::handlers::ClientError;
using userver::server::handlers::ExternalBody;

std::string Trim(std::string_view v) {
    std::size_t l = 0, r = v.size();
    while (l < r && std::isspace(static_cast<unsigned char>(v[l])))
        ++l;
    while (r > l && std::isspace(static_cast<unsigned char>(v[r - 1])))
        --r;
    return std::string(v.substr(l, r - l));
}

json::Value TodoJson(const TodoItem& item) {
    json::ValueBuilder b(json::Type::kObject);
    b["id"] = item.id;
    b["content"] = item.content;
    b["created_at"] = item.created_at;
    return b.ExtractValue();
}

std::string SerializeList(const std::vector<TodoItem>& items) {
    json::ValueBuilder root(json::Type::kObject);
    json::ValueBuilder arr(json::Type::kArray);
    for (const auto& item : items)
        arr.PushBack(TodoJson(item));
    root["items"] = arr.ExtractValue();
    root["count"] = static_cast<int>(items.size());
    return json::ToString(root.ExtractValue());
}

void SetJson(userver::server::http::HttpResponse& r) {
    r.SetHeader(userver::http::headers::kContentType,
                "application/json; charset=utf-8");
}

}  // namespace

TodoCollectionHandler::TodoCollectionHandler(
    const userver::components::ComponentConfig& config,
    const userver::components::ComponentContext& context)
    : userver::server::handlers::HttpHandlerBase(config, context),
      repo_(context.FindComponent<TodoRepository>()) {}

std::string TodoCollectionHandler::HandleRequest(
    userver::server::http::HttpRequest& request,
    userver::server::request::RequestContext&) const {
    SetJson(request.GetHttpResponse());

    if (request.GetMethod() == userver::server::http::HttpMethod::kGet)
        return SerializeList(repo_.ListTodos());

    const auto body = request.RequestBody();
    if (body.empty())
        throw ClientError(ExternalBody{"JSON body is required"});

    json::Value parsed;
    try {
        parsed = json::FromString(body);
    } catch (...) {
        throw ClientError(ExternalBody{"Invalid JSON body"});
    }

    std::string content;
    try {
        content = parsed["content"].As<std::string>();
    } catch (...) {
        throw ClientError(ExternalBody{"Missing 'content' field"});
    }

    content = Trim(content);
    if (content.empty())
        throw ClientError(ExternalBody{"Content must not be empty"});
    if (content.size() > kMaxContentLen)
        throw ClientError(ExternalBody{"Content is too long"});

    const auto created = repo_.CreateTodo(content);
    request.GetHttpResponse().SetStatus(
        userver::server::http::HttpStatus::kCreated);
    return json::ToString(TodoJson(created));
}

TodoItemHandler::TodoItemHandler(
    const userver::components::ComponentConfig& config,
    const userver::components::ComponentContext& context)
    : userver::server::handlers::HttpHandlerBase(config, context),
      repo_(context.FindComponent<TodoRepository>()) {}

std::string TodoItemHandler::HandleRequest(
    userver::server::http::HttpRequest& request,
    userver::server::request::RequestContext&) const {
    SetJson(request.GetHttpResponse());

    std::int64_t id = 0;
    try {
        id = std::stoll(request.GetPathArg("id"));
    } catch (...) {
        throw ClientError(ExternalBody{"Invalid id"});
    }

    if (id <= 0)
        throw ClientError(ExternalBody{"Invalid id"});

    if (!repo_.DeleteTodo(id)) {
        request.GetHttpResponse().SetStatus(
            userver::server::http::HttpStatus::kNotFound);
        return R"({"error":"not found"})";
    }
    return R"({"status":"deleted"})";
}

}  // namespace myservice
