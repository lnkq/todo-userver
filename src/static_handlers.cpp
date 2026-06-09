#include "static_handlers.hpp"

#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <userver/components/component_config.hpp>
#include <userver/components/component_context.hpp>
#include <userver/http/common_headers.hpp>
#include <userver/server/handlers/exceptions.hpp>
#include <userver/yaml_config/merge_schemas.hpp>

namespace myservice {

namespace {

constexpr const char* kSchema = R"(
type: object
description: Serves static files.
additionalProperties: false
properties:
 static-root:
   type: string
   description: Absolute path to static assets
)";

std::string ReadFile(const std::filesystem::path& path) {
    std::ifstream f(path, std::ios::binary);
    if (!f)
        throw std::runtime_error("failed to open: " + path.string());
    std::ostringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

std::filesystem::path StaticRoot(
    const userver::components::ComponentConfig& cfg) {
    auto root = cfg["static-root"].As<std::string>("");
    if (root.empty())
        throw std::runtime_error("static-root is required");
    return root;
}

void SetNoStore(userver::server::http::HttpResponse& r) {
    r.SetHeader(userver::http::headers::kCacheControl, "no-store");
}

}  // namespace

IndexHandler::IndexHandler(const userver::components::ComponentConfig& config,
                           const userver::components::ComponentContext& context)
    : userver::server::handlers::HttpHandlerBase(config, context),
      html_(ReadFile(StaticRoot(config) / "index.html")) {}

std::string IndexHandler::HandleRequest(
    userver::server::http::HttpRequest& request,
    userver::server::request::RequestContext&) const {
    auto& r = request.GetHttpResponse();
    r.SetHeader(userver::http::headers::kContentType,
                "text/html; charset=utf-8");
    SetNoStore(r);
    return html_;
}

userver::yaml_config::Schema IndexHandler::GetStaticConfigSchema() {
    return userver::yaml_config::MergeSchemas<
        userver::server::handlers::HttpHandlerBase>(kSchema);
}

AssetsHandler::AssetsHandler(
    const userver::components::ComponentConfig& config,
    const userver::components::ComponentContext& context)
    : userver::server::handlers::HttpHandlerBase(config, context) {
    const auto root = StaticRoot(config);
    assets_["app.css"] = {ReadFile(root / "app.css"),
                          "text/css; charset=utf-8"};
    assets_["app.js"] = {ReadFile(root / "app.js"),
                         "application/javascript; charset=utf-8"};
}

std::string AssetsHandler::HandleRequest(
    userver::server::http::HttpRequest& request,
    userver::server::request::RequestContext&) const {
    const auto it = assets_.find(request.GetPathArg("file"));
    if (it == assets_.end())
        throw userver::server::handlers::ClientError(
            userver::server::handlers::ExternalBody{"Unknown asset"});
    auto& r = request.GetHttpResponse();
    r.SetHeader(userver::http::headers::kContentType, it->second.content_type);
    SetNoStore(r);
    return it->second.body;
}

userver::yaml_config::Schema AssetsHandler::GetStaticConfigSchema() {
    return userver::yaml_config::MergeSchemas<
        userver::server::handlers::HttpHandlerBase>(kSchema);
}

}  // namespace myservice
